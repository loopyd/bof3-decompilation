import re
from dataclasses import dataclass


@dataclass(frozen=True)
class _Set:
    uid: int
    line: int
    text: str


def _sets(window: dict) -> list[_Set]:
    rows = window.get("lines", [])
    result = []
    for i, row in enumerate(rows):
        match = re.match(r"^\((?:jump_)?insn (\d+) \d+ \d+ \(set (.*)", row["text"])
        if not match:
            continue
        parts = [match[2]]
        for following in rows[i + 1 : i + 6]:
            text = following["text"]
            if not text.startswith(" ") or text.lstrip().startswith("(expr_list"):
                break
            parts.append(text.strip())
        result.append(_Set(int(match[1]), row["line"], " ".join(parts)))
    return result


def _register(name: str) -> str:
    return rf"\(reg(?:/v)?:\w+ \d+ {re.escape(name)}\)"


def _constant(sets, original, current):
    load = re.fullmatch(r"li (\w+),(-?\d+)", current)
    target = re.fullmatch(r"li (\w+),(-?\d+)", original)
    if not load or not target or load[2] != target[2] or load[1] == target[1]:
        return
    reg = _register(load[1])
    for i, insn in enumerate(sets):
        if not re.match(rf"{reg} \(const_int {load[2]}\)", insn.text):
            continue
        stores = []
        for use in sets[i + 1 :]:
            if re.match(reg, use.text):
                break
            if re.match(rf"\(mem.*\) {reg}\)", use.text):
                stores.append(use)
        if len(stores) >= 2:
            return (
                "shared-store-constant",
                [insn, stores[0], stores[-1]],
                f"The value {load[2]} in {load[1]} feeds multiple stores; target uses {target[1]}.",
                "Test separate literal assignments instead of a shared local. Compare the live range and register at the first store.",
            )


def _byte(sets, original, current):
    load = re.fullmatch(r"(lbu?) (\w+),(.+)", current)
    if not load:
        return
    wanted = "lb" if load[1] == "lbu" else "lbu"
    if original != f"{wanted} {load[2]},{load[3]}":
        return
    reg = _register(load[2])
    for insn, branch in zip(sets, sets[1:]):
        source = re.match(
            rf'{reg} \(mem(?:/v)?:QI \(symbol_ref:SI \("([^"]{{1,128}})"\)', insn.text
        )
        if source and re.search(
            rf"\((?:ne|eq):SI \(subreg:SI {reg} 0\) \(const_int 0\)", branch.text
        ):
            sign = "signed" if wanted == "lb" else "unsigned"
            return (
                "byte-zero-test",
                [insn, branch],
                f"{source[1]} feeds a zero test through {load[2]}; only load extension differs here.",
                f"Check for a {sign} read before combine. If already {sign}, trace extension removal at the zero test; preserve the single read and its volatility. Verify {wanted} without an extra mask.",
            )


def _direct_store(base, actual, expected):
    for text in sorted(filter(None, actual)):
        store = re.fullmatch(rf"(s[bhw] \w+),0\({base}\)", text or "")
        if not store:
            continue
        for target in sorted(filter(None, expected)):
            direct = re.fullmatch(rf"{store[1]},(-?\d+)\(at\)", target or "")
            if direct and f"addiu {base},{base},{direct[1]}" in actual:
                return target


def _address(sets, original, current, rows):
    high = re.fullmatch(r"lui (\w+),(\S+)", current)
    if not high:
        return
    base, upper = high.groups()
    actual = {row["current"] for row in rows}
    expected = {row["original"] for row in rows}
    reg = _register(base)
    for i, insn in enumerate(sets):
        address = re.match(
            rf'{reg} (?:\(const:SI \(plus:SI )?\(symbol_ref:SI \("([^"]{{1,128}})"\)\)(?: \(const_int (-?\d+)\))?',
            insn.text,
        )
        if not address:
            continue
        symbol, offset = address.groups()
        for use in sets[i + 1 :]:
            if re.match(reg, use.text):
                break
            if offset and not original:
                delta = -int(offset)
                subtract = re.match(
                    rf"\(reg:SI \d+ (\w+)\) \(plus:SI {reg} \(const_int {delta}\)",
                    use.text,
                )
                if (
                    subtract
                    and f"addiu {subtract[1]},{base},{delta}" in actual
                    and f"lui {subtract[1]},{upper}" in expected
                ):
                    return (
                        "derived-symbol-base",
                        [insn, use],
                        f"{base} holds {symbol} + {offset}; adding {delta} recovers the base instead of a separate lui.",
                        f"Test forming {symbol} directly before the indexed address, rather than deriving one pointer from the other. Preserve memory access order.",
                    )
            elif not offset and original == f"lui at,{upper}":
                direct = _direct_store(base, actual, expected)
                if direct and re.match(rf"\(mem(?:/s)?:\w+ {reg}\)", use.text):
                    return (
                        "materialized-store-base",
                        [insn, use],
                        f"{symbol} is materialized in {base} for a store; target uses {direct}.",
                        f"Test direct {symbol}[index] stores instead of a pointer local. Check for displacement stores without the base addiu.",
                    )


def diagnose(diff: dict, passes: dict) -> list[dict]:
    mismatch = diff.get("first_mismatch") or {}
    current = mismatch.get("current") or ""
    original = mismatch.get("original") or ""
    sets = _sets(passes.get("greg", {}))
    finding = (
        _constant(sets, original, current)
        or _byte(sets, original, current)
        or _address(sets, original, current, diff.get("window", {}).get("rows", []))
    )
    if not finding:
        return []
    kind, sites, evidence, test = finding
    uids = [site.uid for site in sites]
    related = []
    for stage in ("combine", "sched2"):
        locations = {insn.uid: insn.line for insn in _sets(passes.get(stage, {}))}
        if all(uid in locations for uid in uids):
            related.append({"stage": stage, "lines": [locations[uid] for uid in uids]})
    return [
        {
            "kind": kind,
            "stage": "greg",
            "lines": [site.line for site in sites],
            "insns": uids,
            "related": related,
            "evidence": evidence,
            "test": test,
        }
    ]
