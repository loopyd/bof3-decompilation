"""Propose line edits for source shapes supported by normalized MIPS differences."""

import re
from collections import Counter
from typing import TypedDict

from harness.common.lexicon import mask_c_text


class LineEdit(TypedDict):
    start: int
    end: int
    replacement: str


class Variant(TypedDict):
    name: str
    edits: list[LineEdit]


_IDENT = r"[A-Za-z_]\w*"
_NUMBER = r"(?:0[xX][\da-fA-F]+|0|[1-9]\d*)"


def _variant(name: str, first: int, last: int, replacement: str) -> Variant:
    return {
        "name": f"{name}-{first + 1}",
        "edits": [{"start": first + 1, "end": last + 1, "replacement": replacement}],
    }


def _stores(lines, original, current):
    def offsets(code):
        return [
            int(m[1])
            for ins in code
            if (m := re.fullmatch(r"sb \w+,(-?\d+)\(\w+\)", ins))
        ]

    target, actual = offsets(original), offsets(current)
    if (
        target == actual
        or sorted(target) != sorted(actual)
        or len(set(target)) != len(target)
    ):
        return
    store = re.compile(rf"\s*({_IDENT})\[({_NUMBER})\]\s*=\s*{_NUMBER};")
    rows = [
        (i, m[1], int(m[2], 0))
        for i, line in enumerate(lines)
        if (m := store.fullmatch(line))
    ]
    if [row[2] for row in rows] != actual or len({row[1] for row in rows}) != 1:
        return
    start, end = rows[0][0], rows[-1][0]
    if end - start + 1 != len(rows):
        changed = [i for i, (a, b) in enumerate(zip(actual, target)) if a != b]
        if len(changed) != 2 or changed[1] != changed[0] + 1:
            return
        i, j = changed
        lo, hi = rows[i][0], rows[j][0]
        if hi != lo + 1 or not lines[lo - 1].strip().endswith((";", "{", "}")):
            return
        if not re.fullmatch(
            rf"void\s+{_IDENT}\s*\(\s*u8\s*\*\s*{rows[i][1]}\s*\)\s*\{{",
            lines[0].strip(),
        ):
            return
        if not all(
            len([op for op in code if re.fullmatch(r"sb \w+,-?\d+\(a0\)", op)])
            == len(actual)
            for code in (original, current)
        ):
            return
        yield _variant("adjacent-byte-order", lo, hi, lines[hi] + "\n" + lines[lo])
    else:
        by_offset = {offset: lines[i] for i, _, offset in rows}
        yield _variant(
            "store-order", start, end, "\n".join(by_offset[n] for n in target)
        )


def _reloads(lines, original, current):
    def memory(code, op):
        return Counter(
            match[1]
            for ins in code
            if (match := re.fullmatch(rf"{op} \w+,(-?\d+)\((?!sp\))\w+\)", ins))
        )

    loads = memory(original, "lw")
    extra = loads - memory(current, "lw")
    if not extra:
        return
    if extra & memory(original, "sw"):
        store = re.compile(
            rf"\s*({_IDENT}(?:\[{_IDENT}\])?(?:\.|->){_IDENT})\s*=\s*({_IDENT}(?:\s*\+\s*{_IDENT})?);"
        )
        for i, line in enumerate(lines[:-1]):
            m = store.fullmatch(line)
            if m and re.fullmatch(
                rf"\s*{_IDENT}\s*=\s*{re.escape(m[2])};", lines[i + 1]
            ):
                replacement = lines[i + 1].split("=", 1)[0] + "= " + m[1] + ";"
                yield _variant("field-reload", i + 1, i + 1, replacement)
    if not any(loads[key] > 1 for key in extra):
        return
    init = re.compile(rf"\s*({_IDENT})\s*=\s*(\(({_IDENT})\s*\*\)\s*{_IDENT});")
    for i, line in enumerate(lines):
        m = init.fullmatch(line)
        if not m:
            continue
        for j in range(i + 1, len(lines)):
            if re.search(rf"\b{m[1]}\s*=(?!=)", lines[j]):
                break
            copy = re.fullmatch(rf"(\s*({_IDENT})\s*=\s*){m[1]};", lines[j])
            if copy and any(
                re.fullmatch(rf"\s*{m[3]}\s*\*\s*{copy[2]};", decl)
                for decl in lines[:i]
            ):
                yield _variant("pointer-reload", j, j, copy[1] + m[2] + ";")


def _word_index(lines, original, current):
    if len(original) != len(current):
        return
    changes = [(a, b) for a, b in zip(original, current) if a != b]
    if len(changes) != 1:
        return
    target, actual = changes[0]
    load = re.fullmatch(r"(lh|lb|lhu|lbu) \w+,(\d+)\(\w+\)", actual)
    if not load or target != "lw" + actual[len(load[1]) :]:
        return
    narrow = {"lh": "s16", "lb": "s8", "lhu": "u16", "lbu": "u8"}[load[1]]
    assignment = re.compile(
        rf"\s*({_IDENT}) = \*\(([su]32)\s*\*\)\(({_IDENT}) \+ ({_NUMBER})\);"
    )
    for i, line in enumerate(lines):
        m = assignment.fullmatch(line)
        if not m or int(m[4], 0) != int(load[2]):
            continue
        index, word, base, _ = m.groups()
        if not any(re.fullmatch(rf"\s*u8\s*\*\s*{base};", s) for s in lines[:i]):
            continue
        if len(re.findall(rf"\b{index}\b", "\n".join(lines))) != 3 or not any(
            re.search(rf"\+ {index} \* {_NUMBER}\b", s) for s in lines[i + 1 :]
        ):
            continue
        for n, decl in enumerate(lines[:i]):
            if re.fullmatch(rf"\s*{narrow}\s+{index};", decl):
                yield _variant("word-index", n, n, decl.replace(narrow, word, 1))


def _increment_order(lines, original, current):
    def loads(code):
        return [op.split()[0] for op in code if op.startswith(("lhu ", "lbu "))]

    if loads(original) != ["lbu", "lhu"] or loads(current) != ["lhu", "lbu"]:
        return
    for code in (original, current):
        counters = [m[1] for op in code if (m := re.fullmatch(r"addiu (\w+),\1,1", op))]
        if len(set(counters)) != 2 or len(counters) != 2:
            return
        for load, store in [("lbu", "sb"), ("lhu", "sh")]:
            reads = [op for op in code if op.startswith(load + " ")]
            match = re.fullmatch(rf"{load} (\w+),(-?\d+)\(\w+\)", reads[0])
            if not match:
                return
            reg, operand = match.groups()
            if reg not in counters or not any(
                op.startswith(f"{store} {reg}," + operand.split("(")[0] + "(")
                for op in code
            ):
                return
    for i in range(3, len(lines) - 3):
        first = re.fullmatch(rf" +({_IDENT})\+\+;", lines[i])
        second = re.fullmatch(rf" +({_IDENT})\+\+;", lines[i + 1])
        if not first or not second or first[1] == second[1]:
            continue
        half, byte = first[1], second[1]
        if not all(
            any(re.fullmatch(rf" +{ty} +{name};", s) for s in lines[: i - 3])
            for ty, name in [("u16", half), ("u8", byte)]
        ):
            continue
        if not re.fullmatch(
            rf" +{half} = ({_IDENT});\n +{byte} = {half};\n +{half} = \*({_IDENT});\n +{half}\+\+;\n +{byte}\+\+;\n +\1 = {byte};\n +\*\2 = {half};",
            "\n".join(lines[i - 3 : i + 4]),
        ):
            continue
        yield _variant("increment-order", i, i + 1, lines[i + 1] + "\n" + lines[i])


def _zero_fields(lines, original, current):
    store = re.compile(r"sb zero,(-?\d+)\(at\)")

    def offsets(code):
        return [int(m[1]) for ins in code if (m := store.fullmatch(ins))]

    target, actual = offsets(original), offsets(current)
    if (
        len(target) < 2
        or target == actual
        or sorted(target) != sorted(actual)
        or len(set(actual)) != len(actual)
    ):
        return
    if [store.sub("sb", s) for s in original] != [store.sub("sb", s) for s in current]:
        return
    writes = [
        re.fullmatch(
            rf" +({_IDENT}\[{_IDENT}\])\.{_IDENT}_([\da-fA-F]{{2}}) = 0;", line
        )
        for line in lines[1:-1]
    ]
    if (
        len(writes) != len(actual)
        or not all(writes)
        or len({w[1] for w in writes}) != 1
    ):
        return
    if len({off - int(w[2], 16) for off, w in zip(actual, writes)}) != 1:
        return
    by_offset = dict(zip(actual, lines[1:-1]))
    yield _variant(
        "zero-field-order", 1, len(writes), "\n".join(by_offset[off] for off in target)
    )


def _masked_counter(lines, original, current):
    if len(original) != len(current) + 1:
        return
    for i, ins in enumerate(original[:-2]):
        mask = re.fullmatch(rf"andi (\w+),(\w+),({_NUMBER})", ins)
        if not mask or not i:
            continue
        out, counter, bits = mask.groups()
        maximum = int(bits, 0)
        kind = {0xFF: "u8", 0xFFFF: "u16"}.get(maximum)
        test = re.fullmatch(rf"sltiu {out},{out},(\d+)", original[i + 1])
        if not kind or not test or not 0 < int(test[1]) <= maximum:
            continue
        if original[i - 1] != f"addiu {counter},{counter},1" or not original[
            i + 2
        ].startswith(f"bnez {out},"):
            continue
        if (
            current
            == original[:i] + [f"sltiu {out},{counter},{test[1]}"] + original[i + 2 :]
        ):
            for n, decl in enumerate(lines):
                m = re.fullmatch(rf" +u32 +({_IDENT});", decl)
                if not m:
                    continue
                idx = m[1]
                body = "\n".join(lines[n + 1 :])
                loop = rf"\s*{idx} = 0[uU]?;\s*while \({idx} < ({_NUMBER})[uU]?\) \{{\s*{_IDENT}\({idx}\);\s*{idx} \+= 1[uU]?;\s*\}}\s*\}}"
                match = re.fullmatch(loop, body)
                if (
                    match
                    and int(match[1], 0) == int(test[1])
                    and original[i - 2] == f"andi a0,{counter},{bits}"
                    and i >= 3
                    and original[i - 3].startswith("jal ")
                ):
                    yield _variant("masked-counter", n, n, decl.replace("u32", kind, 1))
            continue
        if (
            current
            != original[:i] + [f"slti {out},{counter},{test[1]}"] + original[i + 2 :]
        ):
            continue
        for n, decl in enumerate(lines):
            m = re.fullmatch(rf"\s*s32\s+({_IDENT});", decl)
            if not m or len(re.findall(rf"\b{m[1]}\b", "\n".join(lines))) != 4:
                continue
            index = m[1]
            loop = rf"\s*for \({index} = 0; {index} < ({_NUMBER}); {index}\+\+\) \{{"
            if any(
                (bound := re.fullmatch(loop, row)) and int(bound[1], 0) == int(test[1])
                for row in lines[n + 1 :]
            ):
                yield _variant("masked-counter", n, n, decl.replace("s32", kind, 1))


def _guard_order(lines, original, current):
    def guards(code, branches):
        instructions = iter(
            ins for ins in code if not ins.startswith(("nop", "addiu sp,sp,", "sw ra,"))
        )
        comparisons = []
        for op in branches:
            upper = re.fullmatch(rf"lui (\w+),({_NUMBER})", next(instructions, ""))
            if not upper:
                return None
            load = re.fullmatch(
                rf"lbu (\w+),(-?\d+)\({upper[1]}\)", next(instructions, "")
            )
            if not load:
                return None
            operands, value = load[1], 0
            if not op.endswith("z"):
                literal = re.fullmatch(rf"li (\w+),({_NUMBER})", next(instructions, ""))
                if not literal or literal[1] == load[1]:
                    return None
                operands += "," + literal[1]
                value = int(literal[2], 0)
            if not next(instructions, "").startswith(f"{op} {operands},"):
                return None
            comparisons.append(((upper[2], load[2]), value))
        return comparisons

    target = guards(original, ("bnez", "beq"))
    if not target or target[0][0] == target[1][0] or not target[1][1]:
        return
    if guards(current, ("bne", "beqz")) != target[::-1]:
        return
    condition = rf"(\s*)if \(({_IDENT} != ({_NUMBER})) \|\| ({_IDENT} != 0)\) \{{"
    for i, line in enumerate(lines[1:], 1):
        if not line.strip():
            continue
        m = re.fullmatch(condition, line)
        if m and int(m[3], 0) == target[1][1]:
            yield _variant("guard-order", i, i, f"{m[1]}if ({m[4]} || {m[2]}) {{")
        return


def _branches(lines, original, current):
    def first_branch(code):
        return next(
            (ins.split()[0] for ins in code if ins.startswith(("beqz ", "bnez "))), None
        )

    if {first_branch(original), first_branch(current)} != {"beqz", "bnez"}:
        return
    for i, line in enumerate(lines):
        condition = re.fullmatch(
            rf"(\s*)if \({_IDENT}(?:->{_IDENT})? (==|!=) 0\) \{{", line
        )
        if not condition:
            continue
        indent, op = condition.groups()
        try:
            middle = lines.index(indent + "} else {", i + 1)
            end = lines.index(indent + "}", i + 1)
        except ValueError:
            continue
        if end < middle or any(
            row.strip() and not row.startswith(indent + " ")
            for row in lines[i + 1 : end]
            if row != lines[middle]
        ):
            continue
        inverted = line.replace(op, "!=" if op == "==" else "==")
        body = [
            inverted,
            *lines[middle + 1 : end],
            lines[middle],
            *lines[i + 1 : middle],
            lines[end],
        ]
        yield _variant("branch-order", i, end, "\n".join(body))
        return


def _bound_order(lines, original, current):
    def compared_loads(code):
        loads = []
        for ins in code:
            if ins.startswith("sltu "):
                return loads
            if match := re.fullmatch(r"(lbu|lw) \w+,(-?\d+)\((?!sp\))\w+\)", ins):
                loads.append(match.groups())
        return []

    target = compared_loads(original)
    if [op for op, _ in target] != ["lbu", "lw"] or compared_loads(current) != target[
        ::-1
    ]:
        return
    condition = re.compile(
        rf"(\s*)if \((\({_IDENT} \+ {_IDENT}\)) < (\(u8\*\)\(({_IDENT}) \* {_NUMBER} \+ {_NUMBER}\))\) \{{"
    )
    for i, line in enumerate(lines):
        m = condition.fullmatch(line)
        if not m or i < 3:
            continue
        indent, lhs, rhs, scalar = m.groups()
        pointer, size = re.findall(_IDENT, lhs)
        if not re.fullmatch(
            rf"\s*{pointer} = {_IDENT};", lines[i - 2]
        ) or not re.fullmatch(rf"\s*{size} = \(u8\){_IDENT};", lines[i - 1]):
            continue
        yield _variant("bound-first", i, i, f"{indent}if ({rhs} > {lhs}) {{")
        if not all(
            not row.strip() or re.fullmatch(rf"\s*{_IDENT}\s*\*?\s+{_IDENT};", row)
            for row in lines[1 : i - 2]
        ):
            continue
        for kind, value, name in (("u8*", rhs, "bound"), ("u32", scalar, "index")):
            local = f"{pointer}_{name}"
            if re.search(rf"\b{local}\b", "\n".join(lines)):
                continue
            body = [
                f"{indent}{kind} {local};",
                f"{indent}{local} = {value};",
                *lines[i - 2 : i],
                line.replace(rhs, rhs.replace(value, local)),
            ]
            yield _variant(f"load-{name}", i - 2, i, "\n".join(body))


def _loops(lines, original, current):
    for end, line in enumerate(lines):
        loop = re.fullmatch(
            rf"(\s*)\}} while \((\+\+)?({_IDENT}) < ({_NUMBER})\);", line
        )
        if not loop:
            continue
        indent, prefix, index, limit = loop.groups()
        start = next(
            (n for n in reversed(range(end)) if lines[n] == indent + "do {"), None
        )
        if start is None or not 0 < int(limit, 0) < 2**31:
            continue
        body = lines[start + 1 : end]
        if not any(row.strip() == f"{index} = 0;" for row in lines[:start]):
            continue
        if (
            not prefix
            and sum(row.strip() == index + "++;" for row in body) == 1
            and len(re.findall(rf"\b{index}\b", "\n".join(lines))) == 4
        ):
            for i, decl in enumerate(lines[:start]):
                if not re.fullmatch(rf"\s*[us]32\s+{index};", decl):
                    continue
                for op, other, kind in (
                    ("slti", "sltiu", "s32"),
                    ("sltiu", "slti", "u32"),
                ):
                    pattern = rf" \w+,\w+,{int(limit, 0)}"
                    if any(re.fullmatch(op + pattern, ins) for ins in original) and any(
                        re.fullmatch(other + pattern, ins) for ins in current
                    ):
                        if kind != decl.strip()[:3]:
                            yield _variant(
                                "counter-sign",
                                i,
                                i,
                                re.sub("[su]32", kind, decl, count=1),
                            )
        if not prefix or len(body) != 2:
            continue
        m = re.fullmatch(
            rf"(\s*\*{_IDENT}\s*=\s*\({_IDENT}\s*\*\)\()({_IDENT}) \+ ({_IDENT}) \+ {index} \* ({_NUMBER})\);",
            body[0],
        )
        if not m or not re.fullmatch(r"\s*\w+\+\+;", body[1]):
            continue
        store, base, offset, stride = m.groups()
        declarations = (
            rf"\s*u8\s*\*\s*{base};",
            rf"\s*u32\s+{offset};",
            rf"\s*[su]32\s+{index};",
        )
        if not all(
            any(re.fullmatch(pattern, row) for row in lines[:start])
            for pattern in declarations
        ):
            continue
        step = int(stride, 0)
        if step == 0 or not any(
            re.fullmatch(rf"addiu (\w+),\1,{step}", ins)
            for ins in original
            if ins not in current
        ):
            continue
        address = f"{offset} + ((u32){base} + {index} * {stride})"
        yield _variant("byte-address", start + 1, start + 1, f"{store}{address});")


def _indexed_publication(lines, original, current):
    def accesses(code):
        result = []
        for i, op in enumerate(code):
            if not (m := re.fullmatch(r"(lw|sw|lhu|sh) \w+,(-?\d+)\(at\)", op)):
                continue
            j = i - 1
            if j >= 0 and re.fullmatch(r"addu at,at,\w+", code[j]):
                j -= 1
            if j < 0 or not (hi := re.fullmatch(r"lui at,(0x[\da-f]+)", code[j])):
                return []
            result.append((m[1], ((int(hi[1], 16) << 16) + int(m[2])) & 0xFFFFFFFF))
        return result

    expected = accesses(original)
    if len(expected) != 4 or [op for op, _ in expected] != ["lw", "sw", "lhu", "sh"]:
        return
    word, publish, load, store = expected
    if load[1] != store[1] or accesses(current) != [load, word, store, publish]:
        return
    for i, line in enumerate(lines[:-1]):
        update = re.fullmatch(
            rf"( +)\*\(u16\*\)\(\(u8\*\)D_([\da-fA-F]{{8}}) \+ ({_IDENT})\) \|= ({_NUMBER});",
            line,
        )
        if not update:
            continue
        copy = re.fullmatch(
            rf"{update[1]}D_([\da-fA-F]{{8}}) = \*\(u32\*\)\(\(u8\*\)D_([\da-fA-F]{{8}}) \+ {update[3]}\);",
            lines[i + 1],
        )
        if not copy or not lines[i - 1].strip().startswith(update[3] + " = "):
            continue
        addresses = [int(x, 16) for x in (copy[2], copy[1], update[2])]
        if len(set(addresses)) != 3 or addresses != [
            word[1],
            publish[1],
            load[1],
        ]:
            continue
        if all(
            any(
                re.fullmatch(rf"ori (\w+),\1,{hex(int(update[4], 0))}", ins)
                for ins in code
            )
            for code in (original, current)
        ):
            yield _variant("publish-before-flag", i, i + 1, lines[i + 1] + "\n" + line)


def _reload_byte_base(lines, original, current):
    def reloads(code):
        return [
            (i, hi[2], lo[1], hi[1])
            for i, ins in enumerate(code[:-1])
            if (hi := re.fullmatch(r"lui (\w+),(0x[\da-f]+)", ins))
            and (lo := re.fullmatch(rf"lw {hi[1]},(-?\d+)\({hi[1]}\)", code[i + 1]))
        ]

    before, after = reloads(current), reloads(original)
    for i, line in enumerate(lines):
        init = re.fullmatch(rf" +({_IDENT}) = ({_IDENT});", line)
        if not init or not any(
            re.fullmatch(rf" +u8\s*\*\s*{init[1]};", s) for s in lines[:i]
        ):
            continue
        uses = [
            j
            for j in range(i + 1, len(lines))
            if re.search(rf"\b{init[1]}\b", lines[j])
        ]
        if (
            len(uses) < 2
            or uses != list(range(uses[0], uses[-1] + 1))
            or lines[uses[-1] + 1 :] != ["}"]
        ):
            continue
        stores = [
            re.fullmatch(
                rf" +{init[1]}\[({_NUMBER})\] (?:&=|=) {_NUMBER}[uU]?;", lines[j]
            )
            for j in uses
        ]
        if not all(stores):
            continue
        offsets = [int(store[1], 0) for store in stores]
        if len(set(offsets)) != len(offsets) or re.search(
            r"\b(?:if|for|while|goto|switch)\b", "\n".join(lines[i:])
        ):
            continue
        for hi, lo in sorted({(x[1], x[2]) for x in before}):
            loads = [x for x in after if x[1:3] == (hi, lo)]
            if len(loads) != len(uses) or sum(x[1:3] == (hi, lo) for x in before) != 1:
                continue
            base = next(x[3] for x in before if x[1:3] == (hi, lo))
            if sorted(
                int(m[1])
                for op in current
                if (m := re.fullmatch(rf"sb \w+,(-?\d+)\({base}\)", op))
            ) != sorted(offsets):
                continue
            if not any(
                re.fullmatch(rf"sb \w+,{offsets[0]}\({loads[0][3]}\)", op)
                for op in original[loads[0][0] + 2 : loads[1][0]]
            ):
                continue
            if all(
                any(
                    re.fullmatch(rf"sb \w+,{int(store[1], 0)}\({reg}\)", s)
                    for s in original[pos + 2 : pos + 5]
                )
                for (pos, _, _, reg), store in zip(loads[1:], stores[1:])
            ):
                yield _variant(
                    "reload-byte-base",
                    uses[1],
                    uses[-1],
                    "\n".join(
                        lines[j].replace(init[1] + "[", init[2] + "[", 1)
                        for j in uses[1:]
                    ),
                )
                break


def _difference_width(lines, original, current):
    def thresholds(code, masked):
        result = []
        for i, insn in enumerate(code):
            sub = re.fullmatch(r"subu (\w+),\w+,\w+", insn)
            if not sub:
                continue
            reg = sub[1]
            start = i + 1
            if masked:
                mask = re.fullmatch(
                    rf"andi (\w+),{reg},0xffff",
                    code[start] if start < len(code) else "",
                )
                if not mask:
                    continue
                reg = mask[1]
                start += 1
            if start + 2 >= len(code):
                continue
            first = re.fullmatch(rf"sltiu (\w+),{reg},(\d+)", code[start])
            second = re.fullmatch(rf"sltiu \w+,{reg},(\d+)", code[start + 2])
            if (
                first
                and second
                and first[1] != reg
                and re.fullmatch(rf"beqz {first[1]},0x[\da-f]+", code[start + 1])
            ):
                result.append((int(first[2]), int(second[1])))
        return result

    if len(current) != len(original) + 1:
        return
    bounds = thresholds(original, False)
    if len(bounds) != 1 or thresholds(current, True) != bounds:
        return
    low, high = bounds[0]
    for i, line in enumerate(lines):
        decl = re.fullmatch(rf"( +)u16 ({_IDENT});", line)
        if not decl:
            continue
        name = decl[2]
        uses = [s.strip() for s in lines if re.search(rf"\b{name}\b", s)]
        if (
            len(uses) == 4
            and re.fullmatch(
                rf"{name} = {_IDENT} - {_IDENT}(?:\[{_IDENT}(?: & {_NUMBER})?\])?\.{_IDENT};",
                uses[1],
            )
            and uses[2:]
            == [f"if ({name} < {low}) {{", f"}} else if ({name} < {high}) {{"]
        ):
            yield _variant("word-difference", i, i, f"{decl[1]}u32 {name};")


def control_variants(
    source: str, original: list[str], current: list[str]
) -> list[Variant]:
    if (
        not original
        or not current
        or original == current
        or mask_c_text(source) != source
        or "#" in source
    ):
        return []
    lines = source.splitlines()
    if re.search(r"\bvolatile\b", source):
        return list(_difference_width(lines, original, current))
    return [
        variant
        for rule in (
            _stores,
            _indexed_publication,
            _reload_byte_base,
            _reloads,
            _branches,
            _loops,
            _bound_order,
            _word_index,
            _difference_width,
            _masked_counter,
            _zero_fields,
            _increment_order,
            _guard_order,
        )
        for variant in rule(lines, original, current)
    ]
