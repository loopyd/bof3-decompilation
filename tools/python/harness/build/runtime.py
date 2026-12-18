"""Derive bounded runtime candidates from versioned, source-pinned stage policies."""

from __future__ import annotations

import os
import re
import sys
from harness.common.models import HarnessRecord, dataclass
from pathlib import Path
from typing import TYPE_CHECKING


if TYPE_CHECKING:
    from harness.build.invocation import Invocation

MASPSX_POLICY = "maspsx-local-sources/v3"
ASSEMBLER_POLICY = "bof3-assembler-wrapper/v1"
GCC_POLICY = "gcc-psx-search/v2"
_GCC_VERSIONS = {
    "4eb1d9e0335ef61aa484afe1c671e807f54a2526c483a48ee6ae9e5e98f408c6": "2.7.2",
    "80a1b3266ee51706408174e888a7708b0801fddadc74666cc73d42e23e659d19": "2.6.3",
}
_GCC_263_PROGRAMS = {
    "cpp": "317381cac25ef95fbb891145777156556b5d35c56d5e29ab3058ebf7730e2020",
    "cc1": "16696ec7b00a15c76bb5c245904799b547af59028416896e833eabc2939ed17a",
}
_MAX_EXECUTABLE_SEARCH_ROOTS = 64
_SOURCES = {
    MASPSX_POLICY: "e244d578668402691839f8e5170324aa918afd2f43086ec8ae072bd40e7780cd",
    ASSEMBLER_POLICY: "7523666ae7b33a1556539ec2698ffc108a1856522adc3ca894867619b5089cf8",
}
_COMMON = {"provider", "root", "stage", "cwd", "operand", "spelling"}
_FIELDS = {
    MASPSX_POLICY: {
        "interpreter",
        "python_path",
        "cache_tag",
        "optimization",
        "cache_prefix",
        "interpreter_flags",
    },
    ASSEMBLER_POLICY: {"assembler", "path"},
    GCC_POLICY: {"exec_prefix", "compiler_path", "path", "controls"},
}


def _is_search_control(argument: str) -> bool:
    return argument.startswith(("-B", "-b", "-V", "-specs", "--", "@", "-x"))


def gcc_specs_paths(exec_prefix: str, *, version: str = "2.7.2") -> tuple[str, ...]:
    suffix = f"mips-sony-psx/{version}/"
    roots = (
        (exec_prefix, (suffix, "")),
        ("/opt/cross/lib/gcc-lib/", (suffix,)),
        ("/usr/lib/gcc/", (suffix,)),
        ("/opt/cross/mips-sony-psx/lib/", (suffix, "")),
    )
    return tuple(
        prefix + ending + "specs" for prefix, endings in roots for ending in endings
    )


def _gcc_candidates(
    seed: dict, version: str
) -> list[tuple[str, str, list[str] | None]]:
    machine = "mips-sony-psx/"
    suffix = machine + version + "/"
    standard = ("/opt/cross/lib/gcc-lib/", "/usr/lib/gcc/")
    tool = "/opt/cross/mips-sony-psx/"
    compiler_paths = [
        (path if path.endswith("/") else path + "/") if path else "./"
        for path in seed["compiler_path"].split(os.pathsep)
    ]
    executables = [
        *((prefix, (suffix, "")) for prefix in [seed["exec_prefix"], *compiler_paths]),
        *((prefix, (suffix, machine)) for prefix in standard),
        (tool + "bin/", (suffix, "")),
    ]
    pending = [
        ("runtime-source", path, None)
        for path in gcc_specs_paths(seed["exec_prefix"], version=version)
    ]
    for name in ("cpp", "cc1"):
        pending.extend(
            ("runtime-executable", prefix + ending + name, None)
            for prefix, endings in executables
            for ending in endings
        )
        pending.append(("runtime-executable", name, seed["path"]))
    return pending


@dataclass(frozen=True, slots=True)
class Runtime(HarnessRecord):
    provider: str
    root: Path

    def describe(self) -> dict:
        return {"provider": self.provider, "root": str(self.root)}


def describe_seeds(invocation: Invocation) -> list[dict]:
    """Bind provider inputs to actual stage operands and effective lookup settings."""
    seeds = []
    for stage in invocation.stages:
        if stage.runtime is None:
            continue
        policy = stage.runtime
        environment = dict(stage.environment)
        operand = (
            stage.files[0]
            if policy.provider == MASPSX_POLICY and len(stage.files) == 1
            else 0
        )
        seed = {
            **policy.describe(),
            "stage": stage.name,
            "cwd": str(stage.cwd),
            "operand": operand,
            "spelling": stage.arguments[operand],
        }
        if policy.provider == MASPSX_POLICY:
            flags = stage.arguments[1:operand]
            if (operand, flags) not in ((2, ("-P",)), (4, ("-P", "-S", "-B"))):
                raise ValueError(
                    "maspsx policy differs from its script/interpreter roles"
                )
            path = environment.get("PYTHONPATH")
            if not isinstance(path, str):
                raise ValueError("maspsx policy requires an explicit search path")
            seed.update(
                interpreter=stage.arguments[0],
                interpreter_flags=list(flags),
                python_path=path.split(os.pathsep),
                cache_tag=sys.implementation.cache_tag,
                optimization=environment.get("PYTHONOPTIMIZE", ""),
                cache_prefix=environment.get("PYTHONPYCACHEPREFIX", ""),
            )
        elif policy.provider == GCC_POLICY:
            seed.update(
                exec_prefix=environment.get("GCC_EXEC_PREFIX"),
                compiler_path=environment.get("COMPILER_PATH"),
                path=os.get_exec_path(environment),
                controls=[
                    argument.tokens[0]
                    for argument in stage.parse_compiler_arguments()
                    if argument.role in {"option", "delimiter"}
                    and _is_search_control(argument.tokens[0])
                ],
            )
        else:
            seed.update(
                path=os.get_exec_path(environment),
                assembler=environment.get("PSX_AS")
                or str(policy.root / "toolchains/psyqo/bin/mipsel-none-elf-as"),
            )
        seeds.append(seed)
    validate_seeds(seeds)
    return seeds


def validate_seeds(seeds: object) -> None:
    """Validate policy settings without importing or executing their dependencies."""
    if not isinstance(seeds, list) or len(seeds) > 16:
        raise ValueError("runtime policy seed budget exceeded")
    identities = set()
    for seed in seeds:
        if (
            not isinstance(seed, dict)
            or not isinstance(seed.get("provider"), str)
            or seed["provider"] not in _FIELDS
        ):
            raise ValueError("unknown runtime candidate policy")
        python = seed["provider"] == MASPSX_POLICY
        gcc = seed["provider"] == GCC_POLICY
        if set(seed) != _COMMON | _FIELDS[seed["provider"]]:
            raise ValueError("runtime policy seed fields differ")
        spellings = (
            "root",
            "stage",
            "cwd",
            "spelling",
        ) + (
            ("exec_prefix", "compiler_path")
            if gcc
            else ("interpreter" if python else "assembler",)
        )
        for name in spellings:
            value = seed[name]
            if (
                not isinstance(value, str)
                or not value
                or "\0" in value
                or len(os.fsencode(value)) > 16384
            ):
                raise ValueError("runtime seed spelling is invalid")
        for name in ("root", "cwd"):
            path = Path(seed[name])
            if not path.is_absolute() or str(path) != seed[name] or ".." in path.parts:
                raise ValueError("runtime seed directory is not canonical")
        operand = seed["operand"]
        if (
            type(operand) is not int
            or (
                python
                and (operand, seed["interpreter_flags"])
                not in ((2, ["-P"]), (4, ["-P", "-S", "-B"]))
            )
            or (not python and operand != 0)
        ):
            raise ValueError("runtime seed operand differs")
        paths = seed["python_path" if python else "path"]
        if (
            not isinstance(paths, list)
            or not 1 <= len(paths) <= (16 if python else _MAX_EXECUTABLE_SEARCH_ROOTS)
            or any(
                not isinstance(path, str)
                or "\0" in path
                or len(os.fsencode(path)) > 16384
                for path in paths
            )
            or (
                len(paths) > 16
                and sum(len(os.fsencode(path)) + 1 for path in paths) > 16384
            )
        ):
            raise ValueError("runtime search roots exceed their bounds")
        if gcc:
            controls = seed["controls"]
            if (
                len(seed["compiler_path"].split(os.pathsep)) > 16
                or not isinstance(controls, list)
                or len(controls) > 256
                or any(
                    not isinstance(value, str)
                    or "\0" in value
                    or len(os.fsencode(value)) > 16384
                    or not _is_search_control(value)
                    for value in controls
                )
            ):
                raise ValueError("GCC search controls exceed their bounds")
        if python and any(
            not isinstance(seed[name], str)
            or "\0" in seed[name]
            or len(os.fsencode(seed[name])) > 16384
            for name in ("cache_tag", "optimization", "cache_prefix")
        ):
            raise ValueError("Python cache settings are invalid")
        identity = (seed["stage"], seed["provider"])
        if identity in identities:
            raise ValueError("duplicate runtime stage policy")
        identities.add(identity)


def _python_cache_status(seed: dict, primary: list[dict], nodes: dict) -> str:
    """Qualify the running interpreter's cache tag using captured program identity."""
    if seed["interpreter_flags"] != ["-P", "-S", "-B"]:
        return "unsupported-python-startup"
    if (
        not Path(seed["interpreter"]).is_absolute()
        or re.fullmatch(r"cpython-[0-9]+", seed["cache_tag"]) is None
        or seed["optimization"] not in {"", "0", "1", "2"}
        or seed["cache_prefix"]
    ):
        return "unsupported-python-cache"
    programs = {}
    for role in ("executable", "supervisor"):
        matches = [
            request
            for request in primary
            if request["stage"] == seed["stage"] and request["role"] == role
        ]
        if len(matches) != 1 or len(matches[0]["lookups"]) != 1:
            return "unsupported-interpreter"
        lookup = matches[0]["lookups"][0]
        if lookup["status"] != "file":
            return "unsupported-interpreter"
        programs[role] = nodes[lookup["terminal"]]
    if any(
        programs["executable"][field] != programs["supervisor"][field]
        for field in ("identity", "sha256")
    ):
        return "unsupported-interpreter"
    return "candidate-only"


def _python_candidates(seed: dict) -> list[tuple[str, str, None]]:
    optimization = seed["optimization"]
    suffix = ".opt-" + optimization if optimization in {"1", "2"} else ""
    tag = seed["cache_tag"] + suffix + ".pyc"
    names = (
        "maspsx/__init__.py",
        "maspsx.py",
        "maspsx/__init__.pyc",
        "maspsx.pyc",
        "maspsx/__pycache__/__init__." + tag,
        "__pycache__/maspsx." + tag,
    )
    return [
        ("runtime-source", os.path.join(directory, name), None)
        for directory in seed["python_path"]
        for name in names
    ]


def derive_candidates(
    root: Path, seeds: list[dict], primary: list[dict], nodes: dict[str, dict]
) -> tuple[list[dict], list[dict]]:
    """Re-derive candidate causes from captured source hashes, never guessed selection."""
    validate_seeds(seeds)
    requests = []
    edges = []
    for seed in seeds:
        if seed["root"] != str(root):
            raise ValueError("runtime seed is bound to a different repository")
        python = seed["provider"] == MASPSX_POLICY
        matches = [
            index
            for index, request in enumerate(primary)
            if request["stage"] == seed["stage"]
            and request["role"] == ("script" if python else "executable")
            and request["operand"] == seed["operand"]
        ]
        if len(matches) != 1:
            raise ValueError("runtime policy lacks one primary operand")
        source_index = matches[0]
        source = primary[source_index]
        if source["cwd"] != seed["cwd"] or source["spelling"] != seed["spelling"]:
            raise ValueError("runtime policy primary binding differs")
        if python:
            interpreters = [
                request
                for request in primary
                if request["stage"] == seed["stage"] and request["role"] == "executable"
            ]
            if (
                len(interpreters) != 1
                or interpreters[0]["spelling"] != seed["interpreter"]
            ):
                raise ValueError("runtime interpreter binding differs")
        checksum = None
        if len(source["lookups"]) == 1:
            lookup = source["lookups"][0]
            if lookup["status"] == "file":
                checksum = nodes[lookup["terminal"]]["sha256"]
        gcc = seed["provider"] == GCC_POLICY
        gcc_version = _GCC_VERSIONS.get(checksum) if gcc else None
        recognized = (
            gcc_version is not None if gcc else checksum == _SOURCES[seed["provider"]]
        )
        status = "candidate-only" if recognized else "unrecognized-source"
        if seed["provider"] == ASSEMBLER_POLICY and source["spelling"] != str(
            root / "bin/as"
        ):
            status = "unsupported-location"
        if gcc and status == "candidate-only" and seed["controls"]:
            status = "unsupported-controls"
        if gcc_version == "2.6.3":
            prefix = seed["exec_prefix"]
            if (
                seed["compiler_path"] + "/" != prefix
                or source["spelling"] != prefix + "gcc"
            ):
                status = "unsupported-location"
        if python and status == "candidate-only":
            status = _python_cache_status(seed, primary, nodes)
        pending = []
        if status == "candidate-only":
            if python:
                pending = _python_candidates(seed)
            elif gcc:
                pending = _gcc_candidates(seed, gcc_version)
            else:
                pending = [
                    ("runtime-executable", "/bin/sh", None),
                    ("runtime-executable", "dirname", seed["path"]),
                    ("runtime-executable", seed["assembler"], seed["path"]),
                ]
        indices = []
        for role, spelling, search in pending:
            candidates = (
                [spelling]
                if search is None or "/" in spelling
                else [os.path.join(directory, spelling) for directory in search]
            )
            indices.append(len(primary) + len(requests))
            requests.append(
                {
                    "stage": seed["stage"],
                    "role": role,
                    "operand": None,
                    "spelling": spelling,
                    "command": None,
                    "cwd": seed["cwd"],
                    "candidates": candidates,
                }
            )
        edges.append(
            {
                "provider": seed["provider"],
                "source": source_index,
                "source_sha256": checksum,
                "status": status,
                "requests": indices,
                "unresolved": (
                    [
                        "effective-import-selection",
                        "extension-loaders",
                        "unsupported-interpreter-cache-settings",
                        "startup-stdlib-runtime"
                        if seed["operand"] == 2
                        else "stdlib-runtime",
                    ]
                    if python
                    else [
                        "source-build-correspondence",
                        "executable-suffix-variants",
                        "specs-command-expansion",
                        "post-specs-prefixes",
                        "language-specific-backends",
                        "effective-executable-selection",
                        "preprocessor-inputs",
                    ]
                    if gcc
                    else [
                        "shell-command-semantics",
                        "shell-directory-resolution",
                        "assembler-loader-libraries",
                    ]
                ),
            }
        )
    return requests, edges


def qualify_assembler_inspection(description: dict) -> None:
    """Require the reviewed configured runtime inputs for assembly discovery."""
    requests, nodes = description["requests"], description["nodes"]
    if any(
        edge["status"] != "candidate-only" for edge in description["runtime_edges"]
    ) or any(
        row["role"] == "runtime-source"
        and row["spelling"].endswith("/specs")
        and any(lookup["status"] == "file" for lookup in row["lookups"])
        for row in requests
    ):
        raise ValueError("unsupported compiler or assembler dependency program")
    for edge in description["runtime_edges"]:
        if (
            edge["provider"] != GCC_POLICY
            or _GCC_VERSIONS.get(edge["source_sha256"]) != "2.6.3"
        ):
            continue
        driver = Path(requests[edge["source"]]["spelling"])
        rows = {
            requests[index]["spelling"]: requests[index]["lookups"]
            for index in edge["requests"]
        }
        for name, checksum in _GCC_263_PROGRAMS.items():
            local = str(driver.with_name(name))
            versioned = str(driver.parent / "mips-sony-psx/2.6.3" / name)
            candidate = rows[local][0]
            if (
                rows[versioned][0]["status"] != "missing"
                or candidate["status"] != "file"
                or candidate["terminal"] != local
                or nodes[local]["sha256"] != checksum
            ):
                raise ValueError(f"unsupported GCC 2.6.3 backend input: {name}")
