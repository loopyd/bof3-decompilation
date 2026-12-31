"""Verify ordinary capture budgets and the separate movie outputs of a mission."""

from __future__ import annotations

import hashlib
import json
import os
import re
import stat
from contextlib import contextmanager
from pathlib import Path

from harness.common.io import file_sha256
from harness.runtime.launch import GUEST_CLOCK_HZ, movie_arguments, validate_movies
from harness.runtime.origin import decode_object

COMPLETION_SCHEMA = "psx.runtime-completion/v1"
MAX_MARKER_BYTES = 65536
MAX_CAPTURE_FILES = 128
MAX_CAPTURE_BYTES = 64 * 1024 * 1024
MAX_TOTAL_CAPTURE_BYTES = 128 * 1024 * 1024
RESERVED_CAPTURE_NAMES = frozenset(
    {
        "completion.json",
        "receipt.json",
        "mission.lua",
        "stdout.log",
        "stderr.log",
        "movie-failure.json",
    }
)
MOVIE_FIELDS = frozenset(
    "name path run requested_from requested_to actual_from actual_to max_seconds max_bytes bytes "
    "start_cycle end_cycle elapsed_cycles clock_hz video_frames video_start video_end video_hz "
    "audio_frames audio_start audio_end audio_hz finalized".split()
)


def _validate_script_replay(item: dict, raw: bytes | None) -> None:
    if raw is None:
        raise ValueError("frame-labelled script movie requires a replay report")
    report = json.loads(raw, object_pairs_hook=decode_object)
    runs = report.get("runs") if isinstance(report, dict) else None
    if (
        not isinstance(runs, list)
        or report.get("schema") != "psx.runtime-replay/v1"
        or report.get("complete") is False
        or "failure" in report
        or not 2 <= len(runs) <= 8
        or report.get("runs_requested") != len(runs)
        or report.get("runs_completed") != len(runs)
        or item["run"] > len(runs)
    ):
        raise ValueError("movie requires a completed replay pass")
    selected = runs[item["run"] - 1]
    if (
        not isinstance(selected, dict)
        or selected.get("number") != item["run"]
        or type(selected.get("stop_frame")) is not int
        or not 1 <= selected["stop_frame"] < 1 << 32
        or item["actual_to"] != min(item["requested_to"], selected["stop_frame"])
        or (
            item["actual_to"] < item["requested_to"]
            and selected.get("reason") != "condition matched"
        )
    ):
        raise ValueError("movie boundaries disagree with the selected replay pass")


def _validate_movie(
    item: dict,
    declaration: dict,
    mission: str | None,
    arguments: dict,
    replay: bytes | None,
) -> None:
    if (
        not isinstance(item, dict)
        or set(item) != MOVIE_FIELDS
        or item["finalized"] is not True
        or item["path"] != declaration["name"] + ".mkv"
        or any(item[k] != v for k, v in declaration.items())
    ):
        raise ValueError("movie output differs from its declaration or is incomplete")
    for key in (
        "run",
        "max_seconds",
        "max_bytes",
        "bytes",
        "clock_hz",
        "video_frames",
        "video_hz",
        "audio_frames",
        "audio_hz",
        "audio_start",
        "audio_end",
    ):
        if type(item[key]) is not int or item[key] < 1:
            raise ValueError(f"invalid movie field {key}")
    for key in ("start_cycle", "end_cycle", "elapsed_cycles"):
        if not isinstance(item[key], str) or not re.fullmatch(
            "0|[1-9][0-9]{0,19}", item[key]
        ):
            raise ValueError(f"invalid movie cycle field {key}")
    start, end = int(item["start_cycle"]), int(item["end_cycle"])
    if (
        not 0 < end - start <= GUEST_CLOCK_HZ * declaration["max_seconds"]
        or end >= 1 << 64
        or end - start != int(item["elapsed_cycles"])
        or item["clock_hz"] != GUEST_CLOCK_HZ
        or item["video_hz"] != GUEST_CLOCK_HZ
        or item["video_start"] != item["start_cycle"]
        or item["video_end"] != item["end_cycle"]
        or item["video_frames"] > end - start
        or item["audio_hz"] != 44_100
        or item["audio_start"] != start // 768 + 1
        or item["audio_end"] != end // 768 + 1
        or item["audio_frames"] != item["audio_end"] - item["audio_start"]
        or not item["audio_frames"] * 4 < item["bytes"] <= declaration["max_bytes"]
    ):
        raise ValueError("invalid movie duration, byte budget or track coverage")
    first, last = item["requested_from"], item["requested_to"]
    actual_first, actual_last = item["actual_from"], item["actual_to"]
    if item["run"] >= 1 << 32:
        raise ValueError("invalid movie run")
    boundaries = first, last, actual_first, actual_last
    if mission is None and all(v is False for v in boundaries):
        if item["run"] != 1:
            raise ValueError("invalid manual movie boundaries")
        return
    if (
        any(type(n) is not int for n in boundaries)
        or not 0 <= first == actual_first < actual_last <= last < 1 << 32
    ):
        raise ValueError("movie frame boundaries disagree")
    if mission is None:
        _validate_script_replay(item, replay)
        return

    if (
        item["run"] != arguments.get("MOVIE_RUN", 1)
        or first != arguments.get("MOVIE_FROM", 0)
        or last
        != arguments.get(
            "MOVIE_TO", arguments.get("FRAMES", 1) if mission == "frames" else last
        )
        or (mission == "frames" and (actual_last != last or item["run"] != 1))
        or (mission == "replay" and item["run"] > arguments.get("RUNS", 2))
    ):
        raise ValueError("movie run or requested boundaries differ from launch")


@contextmanager
def open_output(output: Path, name: str, maximum: int):
    if Path(name).name != name or name in {"", ".", ".."}:
        raise ValueError("invalid runtime output leaf")
    flags = os.O_RDONLY | os.O_CLOEXEC | os.O_NOFOLLOW
    directory = os.open(output, flags | os.O_DIRECTORY)
    try:
        before = os.stat(name, dir_fd=directory, follow_symlinks=False)
        if (
            not stat.S_ISREG(before.st_mode)
            or before.st_nlink != 1
            or before.st_size > maximum
        ):
            raise ValueError(f"invalid runtime output identity or size: {name}")
        descriptor = os.open(name, flags | os.O_NONBLOCK, dir_fd=directory)
        try:

            def unchanged(observed: os.stat_result) -> bool:
                return (
                    os.path.samestat(before, observed)
                    and observed.st_nlink == 1
                    and observed.st_size == before.st_size
                    and observed.st_mtime_ns == before.st_mtime_ns
                    and observed.st_ctime_ns == before.st_ctime_ns
                )

            if not unchanged(os.fstat(descriptor)):
                raise ValueError(f"runtime output changed before verification: {name}")
            yield descriptor, before.st_size
            if (
                not unchanged(os.fstat(descriptor))
                or not unchanged(os.stat(name, dir_fd=directory, follow_symlinks=False))
                or not os.path.samestat(os.fstat(directory), output.lstat())
            ):
                raise ValueError(f"runtime output changed during verification: {name}")
        finally:
            os.close(descriptor)
    finally:
        os.close(directory)


def _hash_movie(output: Path, movie: dict, read_chunk) -> str:
    name = movie["path"]
    digest = hashlib.sha256()
    with open_output(output, name, movie["max_bytes"]) as (fd, remaining):
        if remaining != movie["bytes"]:
            raise ValueError(f"movie size differs: {name}")
        prefix = b""
        while remaining:
            limit = min(1 << 20, remaining)
            data = read_chunk(fd, limit)
            if not data or len(data) > limit:
                raise ValueError(f"incomplete movie read: {name}")
            if len(prefix) < 4:
                prefix += data[: 4 - len(prefix)]
            digest.update(data)
            remaining -= len(data)
        if prefix != b"\x1aE\xdf\xa3" or read_chunk(fd, 1):
            raise ValueError(f"invalid Matroska header or output extent: {name}")
    return digest.hexdigest()


def validate_completion(
    output: Path,
    *,
    reader=None,
    movies: list[dict] | None = None,
    mission: str | None = None,
    arguments: dict | None = None,
    read_chunk=os.read,
) -> dict:
    if movies is None:
        movies = []
    validate_movies(movies, mission, False)
    bounds = movie_arguments(mission, arguments or {}) if movies else {}

    marker = output / "completion.json"
    try:
        with open_output(output, marker.name, MAX_MARKER_BYTES) as (fd, size):
            raw = (
                os.read(fd, size)
                if reader is None
                else reader(marker, MAX_MARKER_BYTES, None)
            )
            if len(raw) != size:
                raise ValueError("runtime completion.json changed during verification")
    except OSError as error:
        raise ValueError("runtime requires a regular completion.json") from error
    completion = json.loads(raw, object_pairs_hook=decode_object)
    expected = {"schema", "captures"}
    if movies:
        expected.add("movies")
    if (
        not isinstance(completion, dict)
        or set(completion) != expected
        or completion["schema"] != COMPLETION_SCHEMA
    ):
        raise ValueError("invalid runtime completion schema")
    captures = completion["captures"]
    if not isinstance(captures, list) or len(captures) > MAX_CAPTURE_FILES:
        raise ValueError("runtime captures must be a list of at most 128 files")
    outputs = {item["name"] + ".mkv" for item in movies}
    if any(
        path.name not in outputs
        and path.name.lower().endswith((".mkv", ".mkv.partial"))
        for path in output.iterdir()
    ):
        raise ValueError("undeclared or partial movie output")
    seen = set(RESERVED_CAPTURE_NAMES)
    for name in outputs:
        seen.update((name, name + ".partial"))
    replay = None
    verified = []
    total = 0
    for item in captures:
        if not isinstance(item, dict) or set(item) != {"path", "bytes"}:
            raise ValueError("invalid runtime capture descriptor")
        name, size = item["path"], item["bytes"]
        if (
            not isinstance(name, str)
            or not name
            or Path(name).name != name
            or name in seen
            or name in {".", ".."}
        ):
            raise ValueError(
                "runtime capture paths must be unique, unreserved leaf names"
            )
        if type(size) is not int or not 0 <= size <= MAX_CAPTURE_BYTES:
            raise ValueError("runtime capture size must be 0..67108864")
        total += size
        if total > MAX_TOTAL_CAPTURE_BYTES:
            raise ValueError("runtime captures exceed 128 MiB")
        path = output / name
        if path.is_symlink() or not path.is_file() or path.stat().st_size != size:
            raise ValueError(f"missing or invalid runtime capture: {name}")
        seen.add(name)
        script_replay = mission is None and len(movies) == 1 and name == "replay.json"
        if reader is None and not script_replay:
            sha256 = file_sha256(path)
        else:
            if reader is None:
                with open_output(output, name, size) as (fd, _):
                    content = os.read(fd, size)
            else:
                content = reader(path, size, None)
            if len(content) != size:
                raise ValueError("runtime capture changed while consumed")
            sha256 = hashlib.sha256(content).hexdigest()
            if script_replay:
                replay = content
        verified.append({"path": name, "bytes": size, "sha256": sha256})
    result = {"schema": completion["schema"], "captures": verified}
    if movies:
        if os.path.lexists(output / "movie-failure.json"):
            raise ValueError("movie failure conflicts with completion")
        rows = completion["movies"]
        if not isinstance(rows, list) or len(rows) != len(movies):
            raise ValueError("movie completion count differs from launch")
        verified_movies = []
        for row, declaration in zip(rows, movies, strict=True):
            _validate_movie(row, declaration, mission, bounds, replay)
            try:
                digest = _hash_movie(output, row, read_chunk)
            except OSError as error:
                raise ValueError(f"cannot verify movie: {row['path']}") from error
            verified_movies.append({**row, "sha256": digest})
        result["movies"] = verified_movies
    return result


__all__ = [
    "COMPLETION_SCHEMA",
    "MAX_CAPTURE_BYTES",
    "MAX_CAPTURE_FILES",
    "MAX_MARKER_BYTES",
    "MAX_TOTAL_CAPTURE_BYTES",
    "MOVIE_FIELDS",
    "RESERVED_CAPTURE_NAMES",
    "open_output",
    "validate_completion",
]
