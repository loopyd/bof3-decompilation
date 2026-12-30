"""Narrow source edits anchored to the same C statement in RTL and CSE."""

import re

from harness.common.lexicon import mask_c_text


def statement_rtl(stage, source):
    blocks = {}
    current = None
    for row in stage.get("lines") or ():
        text = row["text"]
        if text.startswith("(note "):
            note = re.search(r'\("([^"]+)"\) (\d+)\)', text)
            if note:
                current = None
                if note[1] == source or note[1].endswith("/" + source):
                    current = blocks.setdefault(int(note[2]), [])
        elif current is not None:
            current.append(text.strip())
    return {number: " ".join(lines) for number, lines in blocks.items()}


def edit(number, replacement):
    return dict(start=number, end=number, replacement=replacement)


def compiler_residuals(diff, hints):
    rows = {r["index"]: r for r in diff["window"]["rows"]}
    passes = diff["compiler"]["passes"]
    if not hints or not all(passes.get(k, {}).get("available") for k in ("rtl", "cse")):
        return {}
    rtl, cse = (statement_rtl(passes[k], diff["source"]) for k in ("rtl", "cse"))
    result = {}
    for kind, hint in hints.items():
        row = rows.get(hint["row"], {})
        original, current = (row.get(k) or "" for k in ("original", "current"))
        if (
            kind == "width"
            and re.fullmatch(r"l[bh] .+", original)
            and current == original[:2] + "u" + original[2:]
        ):
            mode = "QI" if original.startswith("lb") else "HI"
            for n in sorted(rtl.keys() & cse.keys()):
                if all(
                    f"(mem/v:{mode} " in b
                    and "(sign_extend:SI " in b
                    and re.search(
                        r"\(if_then_else \((?:eq|ne):SI \(reg:SI \d+\) \(const_int 0\)",
                        b,
                    )
                    for b in (rtl[n], cse[n])
                ):
                    result[kind] = (
                        f"L{n}: signed through CSE, zero comparison ignores extension; skip equivalent casts and locals."
                    )
                    break
        if (
            kind == "register"
            and original.startswith("sb ")
            and any(
                r["original"]
                and r["original"].startswith("sra ")
                and r["current"] == "srl " + r["original"][4:]
                for r in rows.values()
            )
        ):
            if any("(div:SI " in b and "(subreg:QI " in b for b in cse.values()):
                result[kind] = (
                    "Signed quotient narrowed before store; test its live range, not the shared byte constant."
                )
        if kind == "address" and (
            base := re.fullmatch(r"addiu (\w+),\1,(-?\d+)", current)
        ):
            if re.fullmatch(rf"sb \w+,{base[2]}\(at\)", original):
                result[kind] = (
                    f"{base[1]} shared instead of at-relative stores; check value reuse across the store group."
                )
            elif any(
                re.fullmatch(rf"lw (\w+),{base[2]}\(\1\)", r["original"] or "")
                for r in rows.values()
            ):
                result[kind] = (
                    f"Field address in {base[1]} instead of direct lw; check CSE for inverse displacement."
                )
    return result


def function_controls(text, diff):
    from harness.domain.functions import parse_function_records
    from harness.match.control_variants import control_variants

    window = diff.get("instruction_window", diff["window"])
    if window.get("next_offset") is not None:
        return
    rows = window["rows"]
    original = [row["original"] for row in rows if row["original"]]
    current = [row["current"] for row in rows if row["current"]]
    counts = diff["instruction_count"]
    if len(original) != counts["original"] or len(current) != counts["current"]:
        return
    records = parse_function_records(text, validate_progress=False)
    if len(records) != 1 or records[0].kind != "function":
        return
    record = records[0]
    if record.spelling != diff["function"]:
        return
    offset = text.count("\n", 0, record.implementation_start)
    body = text[record.implementation_start : record.implementation_end]
    for plan in control_variants(body, original, current):
        for edit_row in plan["edits"]:
            edit_row["start"] += offset
            edit_row["end"] += offset
        yield plan


def compiler_variants(text, diff, hints):
    yield from function_controls(text, diff)
    residuals = compiler_residuals(diff, hints)
    if not hints or not all(
        diff["compiler"]["passes"].get(k, {}).get("available") for k in ("rtl", "cse")
    ):
        return
    code = mask_c_text(text)
    if re.search(r"(?m)^\s*#(?!include\b)|\\\r?\n|\b__LINE__\b", code):
        return
    passes = diff["compiler"]["passes"]
    rtl, cse = (statement_rtl(passes[k], diff["source"]) for k in ("rtl", "cse"))
    rows = diff["window"]["rows"]
    target = [r["original"] for r in rows if r["original"]]
    lines = [""] + text.splitlines()
    masked = [""] + code.splitlines()
    candidates = [
        n
        for n in sorted(rtl.keys() & cse.keys())
        if 0 < n < len(lines) - 1 and lines[n] == masked[n]
    ]
    for n in candidates:
        if "register" in residuals and "ordering" in hints:
            yield from delay_narrowing(n, lines, masked, rtl, cse, target)
        if "address" in residuals:
            row = next(r for r in rows if r["index"] == hints["address"]["row"])
            offset = int(row["current"].split(",")[-1])
            if row["original"]:
                yield from schedule_bytes(
                    n, lines, masked, code, rtl, cse, target, offset
                )
            else:
                yield from independent_base(
                    n, lines, masked, code, rtl, cse, target, offset
                )

    indexed = {r["index"]: r for r in rows}
    for n in candidates:
        blocks = rtl[n], cse[n]
        if "width" in hints:
            yield from signed_test(
                n, lines, masked, code, blocks, indexed[hints["width"]["row"]]
            )
        if "register" in hints:
            row = indexed[hints["register"]["row"]]
            yield from split_constant(
                n, lines, masked, blocks, row, indexed.get(row["index"] - 1, {})
            )
        if "address" in hints and lines[n + 1] == masked[n + 1]:
            row = indexed[hints["address"]["row"]]
            following = rtl.get(n + 1, ""), cse.get(n + 1, "")
            yield from address_edits(
                n, lines, masked, code, blocks, following, row, indexed, rtl, cse
            )


def delay_narrowing(n, lines, masked, rtl, cse, target):
    assignment = re.fullmatch(r" +(\w+) = \(u8\)\((\w+) - (\w+)\);", lines[n])
    if not assignment or n + 2 >= len(lines) or lines[n + 2] != masked[n + 2]:
        return
    local, ptr, table = assignment.groups()
    uses = [i for i, s in enumerate(masked) if re.search(rf"\b{local}\b", s)]
    if len(uses) != 3 or uses[1:] != [n, n + 2]:
        return
    decl = uses[0]
    if (
        lines[decl] != masked[decl]
        or not re.fullmatch(rf" +u8 {local};", lines[decl])
        or not re.fullmatch(rf" +\w+ = {local};", lines[n + 2])
    ):
        return
    if not all(
        "(div:SI " in b
        and "(subreg:QI " in b
        and all(f'(symbol_ref:SI ("{s}"))' in b for s in (ptr, table))
        for b in (rtl[n], cse[n])
    ):
        return
    clear = re.search(
        r"\(set \(mem:HI \(plus:SI \(reg:SI (\d+)\) \(const_int (\d+)\)\)\) \(const_int 0\)",
        cse.get(n + 1, ""),
    )
    if (
        not clear
        or f'(set (reg:SI {clear[1]}) (mem:SI (symbol_ref:SI ("{ptr}")))' not in cse[n]
    ):
        return
    if not re.search(rf"sh zero,{clear[2]}\((\w+)\)\nsubu \1,\1,", "\n".join(target)):
        return
    yield dict(
        name="narrow-quotient-at-store",
        edits=[
            edit(decl, lines[decl].replace("u8 ", "s32 ")),
            edit(n, lines[n].replace("(u8)", "")),
            edit(n + 2, lines[n + 2].replace("= ", "= (u8)")),
        ],
    )


def independent_base(n, lines, masked, code, rtl, cse, target, offset):
    field = re.fullmatch(
        r"( +)(\w+) = FIELD_REF\(s32, (\w+), (0x[\da-fA-F]+|[1-9]\d*)\);", lines[n]
    )
    if (
        not field
        or lines[n + 1] != masked[n + 1]
        or re.search(r"\bpublishBase\b", code)
    ):
        return
    indent, local, symbol, disp = field.groups()
    if not re.search(rf"^extern u8 {symbol}\[\];", code, re.M) or not re.fullmatch(
        rf" +\w+ = {symbol};", lines[n + 1]
    ):
        return
    delta = int(disp, 0)
    if not any(re.fullmatch(rf"addiu (\w+),\1,{offset - delta}", s) for s in target):
        return
    addr = re.search(
        r'\(set \(reg:SI (\d+)\) \(const:SI \(plus:SI \(symbol_ref:SI \("'
        + symbol
        + r'"\)\) \(const_int '
        + str(delta)
        + r"\)",
        cse[n],
    )
    if (
        not addr
        or f"(plus:SI (reg:SI {addr[1]}) (const_int {-delta}))"
        not in cse.get(n + 1, "")
        or not all(
            f'(symbol_ref:SI ("{symbol}"))' in rtl.get(i, "") for i in (n, n + 1)
        )
    ):
        return
    decl = next(
        (i for i in range(n - 1, 0, -1) if re.fullmatch(rf" +s32 {local};", lines[i])),
        None,
    )
    if not decl or not re.fullmatch(r" +\w+ = \w+;", "".join(masked[decl + 1 : n])):
        return
    yield dict(
        name="initialize-publish-base",
        edits=[
            edit(decl, lines[decl] + f"\n{indent}u8 *publishBase = {symbol};"),
            edit(n + 1, lines[n + 1].removesuffix(symbol + ";") + "publishBase;"),
        ],
    )


def schedule_bytes(n, lines, masked, code, rtl, cse, target, offset):
    base = re.fullmatch(r"( +)(\w+) = (\w+);", lines[n])
    if not base:
        return
    indent, cursor, symbol = base.groups()
    first = re.fullmatch(rf" +{cursor}\[0\] = (\w+);", lines[n + 1])
    if (
        not first
        or not re.search(rf"^extern u8 {symbol}\[\];", code, re.M)
        or not re.search(rf"^ +u8\s*\*\s*{cursor};$", code, re.M)
    ):
        return
    value = first[1]
    if not re.search(rf"^ +s32 {value};$", code, re.M) or not all(
        f'(symbol_ref:SI ("{symbol}"))' in b for b in (rtl[n], cse[n])
    ):
        return
    stores = []
    step = 0
    end = n
    for i in range(n + 1, len(lines)):
        if lines[i] != masked[i]:
            return
        if bump := re.fullmatch(rf" +{cursor} \+= ([1-9]\d{{0,3}});", lines[i]):
            if (
                step
                or int(bump[1]) != len(stores)
                or f"(const_int {bump[1]})" not in cse.get(i, "")
            ):
                return
            step = len(stores)
            continue
        store = re.fullmatch(
            rf" +{cursor}\[(\d+)\] = ({value}|0x[\da-fA-F]{{1,2}}|0|[1-9]\d{{0,2}});",
            lines[i],
        )
        if not store:
            break
        j = len(stores)
        if int(store[1]) + step != j or not all(
            re.search(r"\(set \(mem(?:/s)?:QI ", stage.get(i, ""))
            for stage in (rtl, cse)
        ):
            return
        operand = store[2]
        if j and (operand == value or int(operand, 0) > 255):
            return
        if not any(re.fullmatch(rf"sb \w+,{offset + j}\(at\)", s) for s in target):
            return
        stores.append(operand)
        end = i
    if (
        not 0 < step < len(stores)
        or masked[end + 1 :] != ["}"]
        or not next(
            (s.strip() for s in reversed(masked[:n]) if s.strip()), ""
        ).endswith(";")
    ):
        return
    if (
        re.search(
            rf"&\s*(?:{value}|{cursor})\b|\b(?:goto|while|for|switch|if|else)\b", code
        )
        or code.count("{") != 1
    ):
        return
    if not all(
        any(re.fullmatch(rf" +{ty} {name};", line) for line in masked[:n])
        for ty, name in ((r"u8\s*\*", cursor), ("s32", value))
    ):
        return
    body = []
    for j, operand in enumerate(stores):
        if j and int(operand, 0):
            body.append(f"{indent}{value} = {operand};")
            operand = value
        body.append(f"{indent}{symbol}[{j}] = {operand};")
    yield dict(
        name="reuse-store-value-register",
        edits=[dict(start=n, end=end, replacement="\n".join(body))],
    )


def signed_test(n, lines, masked, code, blocks, row):
    line = lines[n]
    test = re.fullmatch(r" +if \((\w+) (!=|==) 0\) \{", line)
    if not test:
        return
    name = test[1]
    width = (row["original"].split()[0], row["current"].split()[0])
    if width not in {("lb", "lbu"), ("lh", "lhu")}:
        return
    alias, mode = ("s8", "QI") if width[0] == "lb" else ("s16", "HI")
    load = f'(mem/v:{mode} (symbol_ref:SI ("{name}"))'
    if not re.search(rf"^extern volatile {alias} {name};", code, re.M) or not all(
        load in b and "(ashiftrt:SI " in b for b in blocks
    ):
        return
    decl = next(
        (
            i
            for i in range(n - 1, 0, -1)
            if re.fullmatch(r" +s32 \w+;", lines[i]) and lines[i] == masked[i]
        ),
        None,
    )
    if (
        decl
        and not re.search(r"\bsignedGate\b", code)
        and masked[n - 1].strip().endswith(";")
        and not re.search(r"[{}:]|\b(?:if|for|while|else)\b", "\n".join(masked[decl:n]))
    ):
        indent = line[: len(line) - len(line.lstrip())]
        yield dict(
            name="stage-signed-load",
            edits=[
                edit(decl, lines[decl] + f"\n{indent}s32 signedGate;"),
                edit(
                    n,
                    f"{indent}signedGate = {name};\n{indent}if (signedGate {test[2]} 0) {{",
                ),
            ],
        )
    yield dict(
        name="promote-signed-test",
        edits=[edit(n, line[: test.start(1)] + "(s32)" + line[test.start(1) :])],
    )


def split_constant(n, lines, masked, blocks, row, previous):
    assign = re.fullmatch(r" +(\w+) = (0x[\da-fA-F]{1,8}|[1-9]\d{0,8});", lines[n])
    if not assign:
        return
    name, literal = assign.groups()
    store = re.fullmatch(r"sb (\w+),(-?\d+)\(\w+\)", row["current"])
    if not store or previous.get("current") != f"li {store[1]},{int(literal, 0)}":
        return
    if not all(
        f"(const_int {int(literal, 0)})" in b and "(set (reg/v:QI " in b for b in blocks
    ):
        return
    uses = [i for i, s in enumerate(masked) if re.search(rf"\b{name}\b", s)]
    if (
        len(uses) != 4
        or uses[1:3] != [n, n + 1]
        or not re.fullmatch(rf" +u8 {name};", masked[uses[0]])
    ):
        return
    decl, last = uses[0], uses[-1]
    if (
        lines[last] == masked[last]
        and re.fullmatch(rf" +\w+ = {name};", lines[last])
        and re.fullmatch(rf" +\w+->\w+\[{store[2]}\] = {name};", masked[n + 1])
        and masked[n - 1].strip().endswith(";")
        and not re.search(
            r"[{}:]|\b(?:if|goto|for|while|switch)\b", "\n".join(masked[n:last])
        )
    ):
        if int(literal, 0) <= 255 and lines[decl] == masked[decl]:
            yield dict(
                name="widen-byte-temporary",
                edits=[edit(decl, lines[decl].replace("u8 ", "s32 ", 1))],
            )
        yield dict(
            name="split-byte-constant",
            edits=[
                edit(last, lines[last].removesuffix(name + ";") + f"(u8){literal};")
            ],
        )


def address_edits(n, lines, masked, code, blocks, following, row, rows, rtl, cse):
    offset = row["current"].split(",")[-1]
    line = lines[n]
    if base := re.fullmatch(r" +(\w+) = (\w+);", line):
        cursor, symbol = base.groups()
        if (
            re.search(rf"^extern u8 {symbol}\[\];", code, re.M)
            and re.search(rf"^ +u8\s*\*\s*{cursor};$", code, re.M)
            and re.fullmatch(rf" +{cursor}\[0\] = \w+;", lines[n + 1])
            and all(f'(symbol_ref:SI ("{symbol}"))' in b for b in blocks)
            and (row["original"] or "").startswith("sb ")
            and row["original"].endswith(f",{offset}(at)")
            and all("(set (mem:QI (reg/v:SI " in b for b in following)
            and re.search(
                r"[;{}]$",
                next((s.strip() for s in reversed(masked[:n]) if s.strip()), ""),
            )
        ):
            yield dict(
                name="direct-first-store",
                edits=[
                    edit(n + 1, lines[n + 1].replace(cursor + "[", symbol + "[", 1))
                ],
            )
            bump = n + 2
            while bump < len(lines) and re.fullmatch(
                rf" +{cursor}\[\d+\] = \w+;", masked[bump]
            ):
                bump += 1
            if bump < len(lines) and lines[bump] == masked[bump]:
                step = re.fullmatch(rf" +{cursor} \+= ([1-9]\d{{0,3}});", lines[bump])
                if (
                    step
                    and re.fullmatch(r"-?\d+", offset)
                    and all(
                        f"(const_int {step[1]})" in stage.get(bump, "")
                        for stage in (rtl, cse)
                    )
                    and f'(symbol_ref:SI ("{symbol}"))' in cse[bump]
                    and any(
                        (r["original"] or "").startswith("sb ")
                        and r["original"].endswith(f",{int(offset) + int(step[1])}(at)")
                        for r in rows.values()
                    )
                ):
                    yield dict(
                        name="rebase-next-store-group",
                        edits=[edit(bump, lines[bump].replace("+=", f"= {symbol} +"))],
                    )
    if field := re.fullmatch(
        r"( +)(\w+) = FIELD_REF\(s32, (\w+), (0x[\da-fA-F]{1,8}|[1-9]\d{0,8})\);", line
    ):
        indent, local, symbol, displacement = field.groups()
        if (
            masked[n - 1].strip().endswith(";")
            and re.search(rf"^extern u8 {symbol}\[\];", code, re.M)
            and re.fullmatch(rf" +\w+ = {symbol};", lines[n + 1])
            and not re.search(r"\bfieldBase\b", code)
            and f'(symbol_ref:SI ("{symbol}"))' in following[0]
            and f"(const_int {-int(displacement, 0)})" in following[1]
            and any(
                (r["original"] or "").startswith("lw ")
                and f",{offset}(" in r["original"]
                for r in rows.values()
            )
            and all(
                f'(symbol_ref:SI ("{symbol}")) (const_int {int(displacement, 0)})' in b
                for b in blocks
            )
        ):
            decl = [i for i, s in enumerate(masked[:n]) if s.strip() == f"s32 {local};"]
            if (
                len(decl) == 1
                and lines[decl[0]] == masked[decl[0]]
                and not re.search(r"[{}:]", "\n".join(masked[decl[0] : n]))
            ):
                if not re.search(r"\bfieldAddress\b", code):
                    yield dict(
                        name="stage-field-address",
                        edits=[
                            edit(
                                decl[0], lines[decl[0]] + f"\n{indent}u8 *fieldAddress;"
                            ),
                            edit(
                                n,
                                f"{indent}fieldAddress = {symbol} + {displacement};\n{indent}{local} = FIELD_REF(s32, fieldAddress, 0);",
                            ),
                        ],
                    )
                yield dict(
                    name="share-field-base",
                    edits=[
                        edit(decl[0], lines[decl[0]] + f"\n{indent}u8 *fieldBase;"),
                        edit(
                            n,
                            f"{indent}fieldBase = {symbol};\n"
                            + line.replace(", " + symbol + ",", ", fieldBase,"),
                        ),
                        edit(
                            n + 1,
                            lines[n + 1].removesuffix(symbol + ";") + "fieldBase;",
                        ),
                    ],
                )
