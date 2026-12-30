"""Search public Pi metadata in a named parent or explicitly selected child runs."""

from __future__ import annotations

import argparse
from collections import Counter
from functools import cache
import hashlib
import json
import os
from pathlib import Path
import re
import sqlite3
from time import perf_counter
from typing import Annotated

from pydantic import ConfigDict, Field, StringConstraints

from harness.common.cli import run_main
from harness.common.config import ActionInput
from harness.common.logging import emit_json
from harness.pi.ledger import (
    CALL,
    ROOT,
    RUN,
    checked,
    classify,
    reported_outcome,
    text,
    file_generation,
)
from harness.repository.pi import PiRepository

Keyword = Annotated[
    str, StringConstraints(strip_whitespace=True, min_length=2, max_length=128)
]


class Search(ActionInput):
    model_config = ConfigDict(hide_input_in_errors=True)

    parent: Path
    run: list[str] = Field(default_factory=list)
    keyword: list[Keyword] = Field(min_length=1, max_length=32)
    match: str = Field(default="all", pattern="^(all|any)$")
    limit: int = Field(default=5, ge=1, le=100)
    offset: int = Field(default=0, ge=0, le=2**63 - 1)


@cache
def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness pi search", description=__doc__)
    parser.add_argument("parent", help=".pi/sessions/NAME.jsonl")
    parser.add_argument(
        "--run", action="append", default=[], help="only these child UUIDs"
    )
    parser.add_argument(
        "--keyword",
        action="append",
        required=True,
        help="repeat for multiple metadata terms (2-128 characters)",
    )
    parser.add_argument("--match", choices=("all", "any"), default="all")
    parser.add_argument("--limit", type=int, default=5)
    parser.add_argument("--offset", type=int, default=0)
    parser.set_defaults(handler=run)
    return parser


def scope(parent: Path, runs: list[str]) -> list[Path]:
    if (
        parent.parent != ROOT
        or parent.suffix != ".jsonl"
        or parent.stem in (".", "..")
        or not all(RUN.fullmatch(r) for r in runs)
    ):
        raise ValueError("expected .pi/sessions/NAME.jsonl and valid run IDs")
    checked(parent)
    if not runs:
        return [parent]
    directory = parent.with_suffix("")
    if directory.is_symlink():
        raise ValueError("linked child directory")
    files = []
    for run in runs:
        child = directory / run
        if child.is_symlink() or not child.is_dir():
            raise ValueError("missing or linked child run")
        attempts = sorted(child.glob("run-*"))
        if not attempts:
            raise ValueError("missing child attempts")
        files.extend(checked(attempt / "session.jsonl") for attempt in attempts)
    return files


TOOL = re.compile(r"[a-zA-Z][a-zA-Z0-9_.-]{0,89}")
ACTION = re.compile(r"[a-z][a-z0-9-]{0,39}(?: [a-z][a-z0-9-]{0,39})?")
SELECTOR = re.compile(
    r"(?:emi/[\w-]+/[\w-]+/\d{1,2}|exe/[\w.]+|SLUS_004\.22|LOGO\.EXE|(?:BIN/)?[\w-]+/[\w-]+\.EMI#\d{1,2})(?:@(?:0x)?[0-9a-f]{8})?",
    re.I | re.ASCII,
)
FILENAME = re.compile(
    r"[\w.-]{1,100}\.(?:c|h|s|py|md|jsonl?|toml|yaml|yml|txt|rs|ts|js|sh|asm|emi|exe)",
    re.I | re.ASCII,
)


CREDENTIAL = re.compile(
    r"(?:^|[\s\/_@.-])(?:api[_-]?key|private[_-]?key|credentials?|secret|password|token|sk-|ghp_|github_pat_|AKIA|xox[baprs]-)",
    re.I,
)


def arguments(params: dict) -> set[str]:
    terms = set()
    for key in (
        "path",
        "file",
        "source",
        "file_path",
        "target",
        "selector",
        "selectors",
        "refs",
        "function_id",
    ):
        value = params.get(key)
        for item in value if isinstance(value, list) else [value]:
            if not isinstance(item, str) or len(item) > 512 or CREDENTIAL.search(item):
                continue
            if key in ("path", "file", "source", "file_path"):
                name = Path(item).name
                if FILENAME.fullmatch(name):
                    terms.add(name)
            elif SELECTOR.fullmatch(item):
                terms.add(item)
    return terms


def call_terms(block: dict) -> set[str]:
    name = block.get("name")
    if not isinstance(name, str) or not TOOL.fullmatch(name) or CREDENTIAL.search(name):
        return set()
    terms = {name}
    args = block.get("arguments")
    if not isinstance(args, dict):
        return terms
    terms.update(arguments(args))
    if name == "bof3_harness":
        batch = args.get("batch")
        if not isinstance(batch, list):
            action = args.get("action")
            batch = [{action: args.get("args")}] if isinstance(action, str) else []
        for request in batch:
            if isinstance(request, dict):
                for action, params in request.items():
                    if ACTION.fullmatch(action) and not CREDENTIAL.search(action):
                        terms.add(action)
                        if isinstance(params, dict):
                            command = params.get("command")
                            if action in {
                                "naming",
                                "macros",
                                "combiner",
                                "types",
                            } and command in (
                                "list",
                                "check",
                                "review",
                                "packet",
                                "rename",
                                "batch",
                            ):
                                terms.add(command)
                            terms.update(arguments(params))
    return terms


def metadata(row: dict) -> set[str]:
    if row.get("type") == "session_info" and isinstance(row.get("name"), str):
        return {classify(row["name"], "")[0]}
    message = row.get("message")
    if row.get("type") != "message" or not isinstance(message, dict):
        return set()
    role = message.get("role")
    if role == "toolResult":
        terms = {role}
        name = message.get("toolName")
        if (
            isinstance(name, str)
            and TOOL.fullmatch(name)
            and not CREDENTIAL.search(name)
        ):
            terms.add(name)
        if isinstance(message.get("isError"), bool):
            terms.add("error" if message["isError"] else "success")
        return terms
    if role != "assistant":
        return set()
    terms = {role}
    content = message.get("content")
    if isinstance(content, list):
        for block in content:
            if isinstance(block, dict) and block.get("type") == "toolCall":
                terms.update(call_terms(block))
    stop = message.get("stopReason")
    if stop in ("error", "aborted", "stop", "toolUse", "length"):
        terms.add(stop)
    if stop == "stop" and isinstance(content, (list, str)):
        outcome = reported_outcome(text(message))
        if outcome != "unknown":
            terms.add(outcome)
    return terms


def refresh(repo: PiRepository, parent: Path, path: Path) -> str:
    file = str(path)
    info = checked(path).lstat()
    if info.st_nlink != 1:
        raise ValueError("linked Pi ledger")
    generation = file_generation(path)
    previous = repo.generation(file)
    if (
        previous
        and previous["generation"] == generation
        and previous["size"] == info.st_size
    ):
        return "cached"
    fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
    with os.fdopen(fd, "rb") as stream:
        opened = os.fstat(fd)
        if opened.st_nlink != 1 or not os.path.samestat(info, opened):
            raise ValueError("ledger replaced")
        digest = hashlib.sha256()
        lines = 0
        if (
            previous
            and previous["generation"].partition(":")[0] == generation.partition(":")[0]
            and 0 < previous["size"] < info.st_size
        ):
            remaining = previous["size"]
            while remaining:
                chunk = stream.read(min(remaining, 1024 * 1024))
                if not chunk:
                    raise ValueError("ledger truncated")
                digest.update(chunk)
                remaining -= len(chunk)
            stream.seek(-1, os.SEEK_CUR)
            if stream.read(1) == b"\n" and digest.hexdigest() == previous["digest"]:
                lines = previous["lines"]
        mode = "appended" if lines else "rebuilt"
        if not lines:
            stream.seek(0)
            digest = hashlib.sha256()
            repo.clear(file)
        events = []
        for raw in stream:
            lines += 1
            digest.update(raw)
            try:
                row = json.loads(raw)
                if not isinstance(row, dict):
                    raise ValueError
                if lines == 1:
                    if row.get("type") != "session" or not CALL.fullmatch(
                        row.get("id", "")
                    ):
                        raise ValueError
                    if path != parent and row.get("parentSession") not in (
                        str(parent),
                        str(parent.absolute()),
                    ):
                        raise ValueError
                terms = metadata(row)
            except (TypeError, ValueError, RecursionError):
                raise ValueError(f"invalid Pi ledger record at line {lines}") from None
            if terms:
                events.append((lines, sorted(terms)))
            if len(events) >= 512:
                repo.index(file, events)
                events.clear()
        if (
            not lines
            or stream.tell() != info.st_size
            or file_generation(path) != generation
        ):
            raise ValueError("empty or changing Pi ledger")
        repo.index(file, events)
        repo.record(file, generation, info.st_size, digest.hexdigest(), lines)
        return mode


def run(args: ActionInput) -> int:
    started = perf_counter()
    query = Search.model_validate(args.model_dump())
    keywords = sorted({k.lower() for k in query.keyword})
    runs = sorted(set(query.run))
    try:
        files = scope(query.parent, runs)
        with PiRepository() as repo, repo.transaction():
            repo.prepare()
            cache = Counter(refresh(repo, query.parent, path) for path in files)
            indexed = perf_counter()
            total, hits = repo.search(
                list(map(str, files)),
                keywords,
                len(keywords) if query.match == "all" else 1,
                query.limit,
                query.offset,
            )
    except (OSError, sqlite3.Error) as error:
        raise ValueError(
            f"Pi ledger or cache unavailable: {type(error).__name__}"
        ) from None
    finished = perf_counter()
    emit_json(
        dict(
            parent=str(query.parent),
            runs=runs,
            files=len(files),
            cache=dict(cache),
            match=query.match,
            limit=query.limit,
            offset=query.offset,
            total=total,
            hits=hits,
            timings_ms=dict(
                index=round((indexed - started) * 1000, 2),
                query=round((finished - indexed) * 1000, 2),
            ),
        )
    )
    return 0


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
