"""Validate mission requests and construct the emulator launch environment."""

from __future__ import annotations

import re
from pathlib import Path
from typing import Mapping, Sequence

ARGUMENT_NAME = re.compile(r"[A-Za-z][A-Za-z0-9_]{0,63}")
MAX_ARGUMENTS = 64
MAX_ARGUMENT_BYTES = 4096
SETTINGS_SCHEMA = "psx.runtime-settings/v1"
GUEST_CLOCK_HZ = 33_868_800
MAX_MOVIE_SECONDS = ((1 << 63) - 1) // GUEST_CLOCK_HZ
MAX_MOVIE_BYTES = (1 << 53) - 1
RESERVED_MOVIE_NAMES = frozenset(
    {"receipt", "completion", "mission", "movie-failure", "stdout", "stderr"}
)

LAUNCH_FLAGS = (
    "-cli",
    "-interpreter",
    "-softgpu",
    "-debugger",
    "-no-gdb",
    "-no-webserver",
    "-no-pcdrv",
    "-no-fastboot",
    "-noupdate",
    "-run",
)
DISABLED_FEATURES = ("gdb", "webserver", "pcdrv", "fastboot", "updates")
SETTINGS_LIMITATIONS = (
    "Not a snapshot of all effective native settings.",
    "Lua may change settings during a mission.",
    "Host audio, physical controllers and scheduler are not pinned.",
    "Origin verification does not establish original runtime settings.",
)
PROCESS_LIMITATIONS = (
    "Trusted Lua scripts are not sandboxed.",
    "Process success alone does not establish guest behavior or fidelity.",
)


def parse_arguments(values: Sequence[str] | None) -> dict[str, str]:
    """Normalize ``NAME=VALUE`` mission arguments into one case-insensitive map."""

    parameters: dict[str, str] = {}
    for argument in values or []:
        name, separator, value = argument.partition("=")
        if (
            not separator
            or ARGUMENT_NAME.fullmatch(name) is None
            or "\x00" in value
            or len(value.encode("utf-8")) > MAX_ARGUMENT_BYTES
            or name.upper() in parameters
        ):
            raise ValueError(
                "runtime arguments require unique NAME=VALUE pairs (names ignore case)"
            )
        parameters[name.upper()] = value
    if len(parameters) > MAX_ARGUMENTS:
        raise ValueError("runtime accepts at most 64 mission arguments")
    return parameters


def validate_movies(movies: list[dict], mission: str | None, cooperative: bool) -> None:
    if not isinstance(movies, list) or len(movies) > 64:
        raise ValueError("runtime accepts at most 64 movie declarations")
    if movies and cooperative:
        raise ValueError("movie recording excludes cooperative audio capture")
    if (
        movies
        and mission is not None
        and (mission not in {"frames", "replay"} or len(movies) != 1)
    ):
        raise ValueError(
            "builtin movie recording requires one movie with frames or replay"
        )
    names = set(RESERVED_MOVIE_NAMES)
    for item in movies:
        if not isinstance(item, dict) or set(item) != {
            "name",
            "max_seconds",
            "max_bytes",
        }:
            raise ValueError("invalid movie declaration")
        name = item["name"]
        if (
            not isinstance(name, str)
            or not re.fullmatch("[A-Za-z][A-Za-z0-9_-]{0,63}", name)
            or name.lower() in names
        ):
            raise ValueError("movie names must be unique, unreserved ASCII leaf stems")
        names.add(name.lower())
        for field, maximum in (
            ("max_seconds", MAX_MOVIE_SECONDS),
            ("max_bytes", MAX_MOVIE_BYTES),
        ):
            if type(item[field]) is not int or not 1 <= item[field] <= maximum:
                raise ValueError(f"movie {field} must be 1..{maximum}")


def parse_movies(
    values: Sequence[str] | None, mission: str | None, cooperative: bool
) -> list[dict]:
    movies = []
    for value in values or ():
        fields = value.split(",")
        if len(fields) != 3 or any(
            not re.fullmatch("[1-9][0-9]{0,15}", s) for s in fields[1:]
        ):
            raise ValueError(
                "movie requires NAME,MAX_SECONDS,MAX_BYTES with positive decimal limits"
            )
        name, seconds, size = fields
        movies.append(
            {"name": name, "max_seconds": int(seconds), "max_bytes": int(size)}
        )
    validate_movies(movies, mission, cooperative)
    return movies


def parse_integer_argument(name: str, text: str) -> int:
    if not isinstance(text, str) or not re.fullmatch(r"[0-9]+|0[xX][0-9a-fA-F]+", text):
        raise ValueError(f"{name} requires a decimal or hex integer")
    return int(text, 16 if text.lower().startswith("0x") else 10)


def movie_arguments(
    mission: str | None, arguments: Mapping[str, str]
) -> dict[str, int]:
    if mission is None:
        return {}
    if not isinstance(arguments, Mapping):
        raise ValueError("invalid movie mission arguments")
    if (mission == "replay" and "FRAMES" in arguments) or (
        mission == "frames" and ("RUNS" in arguments or "MOVIE_RUN" in arguments)
    ):
        raise ValueError("movie arguments do not match the selected mission")
    result = {}
    for key in ("FRAMES", "RUNS", "MOVIE_RUN", "MOVIE_FROM", "MOVIE_TO"):
        if key not in arguments:
            continue
        result[key] = parse_integer_argument(f"movie {key.lower()}", arguments[key])
    maximum = (1 << 32) - 1
    deadline = result.get("FRAMES", 1 if mission == "frames" else maximum)
    runs = result.get("RUNS", 2)
    first, last = result.get("MOVIE_FROM", 0), result.get("MOVIE_TO", deadline)
    if not (
        0 <= first < last <= deadline <= maximum
        and 1 <= result.get("MOVIE_RUN", 1) <= runs
        and 2 <= runs <= 8
    ):
        raise ValueError("movie frame or run bounds are invalid")
    return result


def parse_audio_capture(
    value: str | None, *, cooperative: bool = False
) -> tuple[int, ...] | None:
    """Validate cold capture capacities and optional cooperative actor inputs."""

    if value is None:
        return None
    maxima = (2_646_000, 65_536, 65_536, 1_048_576)
    fields = "SAMPLES,BLOCKS,EVENTS,SCHEDULING"
    if cooperative:
        maxima += (1_000_000, 2048)
        fields += ",QUANTUM,CHUNK"
    parts = value.split(",")
    if len(parts) != len(maxima) or any(
        re.fullmatch(r"[1-9][0-9]*", part) is None for part in parts
    ):
        raise ValueError(f"audio capture requires positive decimal {fields}")
    limits = tuple(map(int, parts))
    if any(
        not 1 <= limit <= maximum for limit, maximum in zip(limits, maxima, strict=True)
    ):
        raise ValueError(
            "audio capture limits must be " + ",".join(f"1..{n}" for n in maxima)
        )
    return limits


def emulator_arguments(
    *,
    output: Path,
    bios: str,
    script: str | None = None,
    mission: str | None = None,
    executable: str | None = None,
    media_cue: str | None = None,
    audio_cold_capture: tuple[int, ...] | None = None,
    audio_cooperative_capture: tuple[int, ...] | None = None,
) -> list[str]:
    """The exact maintained flag set for one mission, with no caller additions."""

    if (script is None) == (mission is None):
        raise ValueError("Select exactly one builtin mission or external script")
    if audio_cold_capture is not None and audio_cooperative_capture is not None:
        raise ValueError("Select only one cold or cooperative audio capture context")
    command = [
        "-portable",
        str(output),
        *LAUNCH_FLAGS,
        "-bios",
        bios,
        *(["-exe", executable] if executable is not None else []),
        *(["-mission", mission] if mission is not None else ["-dofile", script]),
        *(["-iso", media_cue] if media_cue is not None else []),
        *(
            ["-audio-cold-capture", ",".join(map(str, audio_cold_capture))]
            if audio_cold_capture is not None
            else []
        ),
        *(
            [
                "-audio-cooperative-capture",
                ",".join(map(str, audio_cooperative_capture)),
            ]
            if audio_cooperative_capture is not None
            else []
        ),
    ]
    return command


def launch_settings(
    source: str,
    audio_cold_capture: tuple[int, ...] | None = None,
    audio_cooperative_capture: tuple[int, ...] | None = None,
    movies: Sequence[dict] = (),
) -> dict:
    """The recorded launch-settings description, never an effective-settings claim."""

    settings = {
        "schema": SETTINGS_SCHEMA,
        "source": source,
        "cpu": "interpreter",
        "gpu": "software",
        "debugger": True,
        "disabled": list(DISABLED_FEATURES),
        "defaults": "pinned emulator build; no preexisting portable configuration",
        "limits": list(SETTINGS_LIMITATIONS),
    }
    if audio_cold_capture is not None:
        settings["audio_cold_capture"] = {
            "samples": audio_cold_capture[0],
            "blocks": audio_cold_capture[1],
            "events": audio_cold_capture[2],
            "scheduling": audio_cold_capture[3],
            "context": "first SPU worker deferred until initial reset and recorder begin",
        }
    if audio_cooperative_capture is not None:
        settings["audio_cooperative_capture"] = {
            "samples": audio_cooperative_capture[0],
            "blocks": audio_cooperative_capture[1],
            "events": audio_cooperative_capture[2],
            "scheduling": audio_cooperative_capture[3],
            "quantum": audio_cooperative_capture[4],
            "chunk": audio_cooperative_capture[5],
            "context": "cold serialized native producer and consumer turns",
            "order": "prime-fill;post-quantum-consume-fill;wait-consume-fill",
            "retirement_boundary": "after-delayed-load-and-counters/before-debugger",
        }
    if movies:
        settings["movies"] = list(movies)
    return settings


def mission_environment(
    *,
    base: Mapping[str, str],
    directory: Path,
    arguments: Mapping[str, str],
    module_directory: Path | None = None,
    entry: int | None = None,
    origin_validated: bool = False,
    media: str = "",
    inputs: Sequence[tuple[str, Path]] = (),
    builtin: bool = False,
    binary_sha256: str | None = None,
    source_manifest_sha256: str | None = None,
    movies: Sequence[dict] = (),
) -> dict[str, str]:
    """One explicit mission environment; inherited ``PSX_RUNTIME_*`` is dropped.

    ``directory`` is the mission working directory; ``module_directory`` is the
    directory that holds the ``lua/`` module search root and defaults to
    ``directory``, so the interactive session keeps its existing Lua path while a
    confined service can point at a separate sealed module directory.
    """

    environment = {
        key: value for key, value in base.items() if not key.startswith("PSX_RUNTIME_")
    }
    lua_root = Path(directory) if module_directory is None else Path(module_directory)
    environment["LUA_PATH"] = "" if builtin else str(lua_root / "lua" / "?.lua")
    environment["LUA_CPATH"] = ""
    if binary_sha256 is not None or source_manifest_sha256 is not None:
        for name, value in (
            ("EMULATOR_SHA256", binary_sha256),
            ("SOURCE_MANIFEST_SHA256", source_manifest_sha256),
        ):
            if (
                not isinstance(value, str)
                or re.fullmatch(r"[0-9a-f]{64}", value) is None
            ):
                raise ValueError(
                    "Mission build identity must contain exact SHA-256 values"
                )
            environment["PSX_RUNTIME_" + name] = value
    environment["PSX_RUNTIME_ARGUMENT_NAMES"] = ",".join(arguments)
    environment.update(
        {f"PSX_RUNTIME_ARG_{name}": value for name, value in arguments.items()}
    )
    if entry is not None:
        environment["PSX_RUNTIME_ENTRY"] = str(entry)
    if origin_validated:
        environment["PSX_RUNTIME_ORIGIN_VALIDATED"] = "1"
    environment["PSX_RUNTIME_DIRECTORY"] = str(directory)
    environment["PSX_RUNTIME_MEDIA"] = media
    if movies:
        environment["PSX_RUNTIME_MOVIES"] = ";".join(
            f"{item['name']},{item['max_seconds']},{item['max_bytes']}"
            for item in movies
        )
    environment.update(
        {f"PSX_RUNTIME_INPUT_{name}": str(path) for name, path in inputs}
    )
    return environment


__all__ = [
    "ARGUMENT_NAME",
    "LAUNCH_FLAGS",
    "MAX_ARGUMENTS",
    "MAX_ARGUMENT_BYTES",
    "PROCESS_LIMITATIONS",
    "SETTINGS_SCHEMA",
    "emulator_arguments",
    "launch_settings",
    "mission_environment",
    "parse_arguments",
    "parse_integer_argument",
    "parse_movies",
    "movie_arguments",
    "validate_movies",
]
