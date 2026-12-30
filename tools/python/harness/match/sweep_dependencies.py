import re

_ABI = "zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra".split()
_REGISTERS = {
    alias: name for i, name in enumerate(_ABI) for alias in (name, f"r{i}", f"${i}")
}
_REGISTERS["s8"] = "fp"
_PREFIX = re.compile(r"^(?:(?:0x)?[0-9a-f]+:\s*(?:[0-9a-f]{8}\s+)?)?")


def _register(operand: str) -> str | None:
    return _REGISTERS.get(operand) or _REGISTERS.get(operand.removeprefix("$"))


def instruction(line: str) -> str:
    return _PREFIX.sub("", line.partition("#")[0].lower().strip())


_MEMORY = re.compile(r"\(([^()]+)\)$")
_STORES = set("sb sh sw swl swr sd swc0 swc1 swc2 swc3".split())
_PRODUCT = set("mult multu div divu".split())
_READ_ONLY = (
    _STORES
    | _PRODUCT
    | set("jr mthi mtlo mtc0 mtc1 mtc2 ctc0 ctc1 ctc2 syscall break".split())
)


def dependency_edges(code):
    _, trace = _mips_tokens(code)
    return {
        (
            i,
            operand,
            int(parent),
            trace[int(parent)].split(":", 1)[0],
            line.split(":", 1)[0],
        )
        for i, line in enumerate(trace)
        for operand, parent in enumerate(re.findall(r"r\d+@(-?\d+)", line))
        if int(parent) >= 0
    }


def dependency_change(original, previous, current):
    expected = dependency_edges(original)
    if not expected or len(current) != len(previous) or len(current) > 512:
        return 0, 0
    old = expected & dependency_edges(previous)
    new = expected & dependency_edges(current)
    return len(new - old), len(old - new)


def _mips_tokens(instructions: list[str]) -> tuple[list[str], list[str]]:
    tokens: list[str] = []
    trace: list[str] = []
    registers: dict[str, int] = {}
    definitions: dict[str, int] = {}
    for line in instructions:
        text = instruction(line)
        if not text or text.endswith(":") or text.startswith("."):
            continue
        op, *args = text.split(None, 1)
        operands = [part.strip() for part in args[0].split(",")] if args else []
        reads: list[str] = []
        writes: list[str] = []
        shape = [op]
        if op in _PRODUCT:
            writes.extend(("hi", "lo"))
        elif op in {"mfhi", "mflo"}:
            reads.append(op[2:])
        elif op in {"mthi", "mtlo"}:
            writes.append(op[2:])
        elif op in {"jal", "bal", "bgezal", "bltzal"} or (
            op == "jalr" and len(operands) == 1
        ):
            writes.append("ra")
        for index, operand in enumerate(operands):
            memory = _MEMORY.search(operand)
            reg = _register(memory[1].strip() if memory else operand)
            if (
                reg is None
                or op in {"jal", "j"}
                or (op.startswith("b") and index == len(operands) - 1)
            ):
                shape.append("imm")
                continue
            shape.append("mem" if memory else "reg")
            if reg == "zero":
                continue
            if (
                index
                or memory
                or op in _READ_ONLY
                or op.startswith("b")
                or (op == "jalr" and len(operands) == 1)
            ):
                reads.append(reg)
            else:
                writes.append(reg)
                if op in {"lwl", "lwr"}:
                    reads.append(reg)
        edges = [op]
        for reg in reads:
            identity = registers.setdefault(reg, len(registers))
            edges.append(f"r{identity}@{definitions.get(reg, -1)}")
        for reg in writes:
            identity = registers.setdefault(reg, len(registers))
            edges.append(f"w{identity}")
            definitions[reg] = len(tokens)
        tokens.append(":".join(shape))
        trace.append(":".join(edges))
    return tokens, trace
