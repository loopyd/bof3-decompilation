"""Archived example arguments for opaque external CLI nodes."""

from __future__ import annotations

EXAMPLE_ARGUMENTS: dict[str, list[str]] = {
    "emi archive": ["list", "archive.EMI"],
    "media disc": ["extract", "-i", "inputs/external/disc.cue", "-o", "out/extracted"],
    "text analyze": ["out/extracted/BIN/WORLD00/AREA000.EMI"],
    "text build-index": [],
    "text coverage": ["--root", "out/extracted", "--strict"],
    "text extract": [
        "out/extracted/BIN/WORLD00/AREA000.EMI",
        "-o",
        "out/text/AREA000.json",
    ],
    "text extract-corpus": ["--root", "out/extracted", "-o", "out/text-export"],
    "text index": ["out/extracted/BIN/WORLD00/AREA000.EMI"],
    "text map": [],
    "text pack": [
        "--original",
        "out/extracted/BIN/WORLD00/AREA000.EMI",
        "--text",
        "out/text/AREA000.json",
        "-o",
        "out/text/AREA000.EMI",
    ],
    "text payloads": ["--root", "out/extracted/BIN"],
    "text prepare": ["--root", "out/extracted/BIN"],
    "text probe": ["out/extracted/BIN/WORLD00/AREA000.EMI", "--round-trip"],
    "text query": ["out/extracted/BIN/WORLD00/AREA000.EMI", "--grep", "McNeil"],
    "text readability": ["--text", "Worker CTTTT"],
    "text scan": ["out/extracted/BIN/WORLD00/AREA000.EMI", "--json"],
    "text search": ["--grep", "spring"],
    "text validate": ["out/text/AREA000.json"],
    "text verify": [],
    "text vocabulary": [],
    "text windows": ["--root", "out/extracted/BIN"],
}
