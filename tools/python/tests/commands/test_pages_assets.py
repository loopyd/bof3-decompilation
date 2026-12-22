"""Exercise source identity, empty layouts and physical Pages asset boundaries."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
import subprocess
from types import SimpleNamespace

import pytest

from harness.common.paths import ORIGINAL_DISC_JSON_RELATIVE
from harness.pages import assets
from harness.pages.binary_map import partition


@pytest.fixture
def collection(tmp_path, monkeypatch):
    source = "BIN/SAMPLE.EMI"
    path = tmp_path / "out/extracted" / source
    path.parent.mkdir(parents=True)
    payload = bytes(range(32))
    path.write_bytes(bytes(2048) + payload)
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    inventory = tmp_path / ORIGINAL_DISC_JSON_RELATIVE
    inventory.parent.mkdir()
    inventory.write_text(
        json.dumps(
            {
                "files": [
                    {
                        "path": source,
                        "size": path.stat().st_size,
                        "sha256": digest,
                        "emi_entries": 1,
                    }
                ]
            }
        )
    )
    monkeypatch.setenv("PSX_BOF3_TEXT", "unowned-text")
    monkeypatch.setattr(
        assets.MediaBuilder, "executable", lambda self, component: Path(component)
    )
    catalogs = assets.AssetCatalogs(tmp_path, tmp_path)
    assert catalogs.text == Path("text")
    resource = {
        "entry": 0,
        "source": source,
        "offset": 2048,
        "size": len(payload),
        "sha256": hashlib.sha256(payload).hexdigest(),
        "kind": "audio-owned-container",
    }
    records = []
    monkeypatch.setattr(catalogs, "texture_source", lambda *args: ([resource], records))
    text = {
        "archive": str(path),
        "archive_sha256": digest,
        "entries": [],
        "status": "no-verified-layout",
    }
    asset = {"source": str(path), "entry": 0, "kind": "bank", "id": f"{path}#entry=0"}
    entry = {"entry": 0, "offset": 2048, "bytes": len(payload), "id": asset["id"]}
    mapping = {
        "schema": "bof3.audio-mapping/v1",
        "associations": [
            {
                "bank": asset["id"],
                "body_entries": [],
                "auxiliary_entries": [],
                "songs": [],
            }
        ],
    }
    audio = {
        "schema": "bof3.audio-catalog/v1",
        "runtime_mapping": mapping,
        "sources": [
            {
                "source": str(path),
                "bytes": path.stat().st_size,
                "sha256": digest,
                "entries": [entry],
            }
        ],
        "assets": [asset, {**asset, "id": asset["id"] + "/sample=1", "kind": "sample"}],
    }
    replies = {
        ("text", "index"): text,
        ("audio", "index"): audio,
        ("audio", "query"): {"asset": asset, "runtime_mapping": mapping},
    }
    calls = []

    def run(command, **kwargs):
        calls.append(command)
        response = replies[tuple(command[:2])]
        return subprocess.CompletedProcess(command, 0, json.dumps(response), "")

    monkeypatch.setattr(assets.subprocess, "run", run)
    return SimpleNamespace(
        catalogs=catalogs,
        resource=resource,
        records=records,
        text=text,
        audio=audio,
        entry=entry,
        calls=calls,
        path=path,
        replies=replies,
        payload=payload,
        manifest=SimpleNamespace(disc_id=source + "#0"),
    )


def test_empty_verified_text_keeps_one_mapped_audio_range(collection):
    sample = collection
    data, spans, source = sample.catalogs.target(sample.manifest, sample.payload)
    assert data == sample.payload and source["offset"] == 2048
    assert [(s.start, s.end, s.category) for s in spans] == [(0, len(data), "audio")]
    assert all(call[:2] != ["text", "query"] for call in sample.calls)
    assert str(sample.path) not in json.dumps(partition(data, spans))


def test_missing_tool_and_text_errors_block_pages(collection, monkeypatch):
    sample = collection

    def missing(command, **kwargs):
        raise FileNotFoundError(command[0])

    monkeypatch.setattr(assets.subprocess, "run", missing)
    with pytest.raises(FileNotFoundError):
        sample.catalogs.target(sample.manifest, sample.payload)

    def failed(command, **kwargs):
        return subprocess.CompletedProcess(
            command, 1, "", "error: archive has no supported verified text layout\n"
        )

    monkeypatch.setattr(assets.subprocess, "run", failed)
    with pytest.raises(ValueError, match="asset query failed"):
        sample.catalogs.target(sample.manifest, sample.payload)


@pytest.mark.parametrize(
    "damage",
    [
        "text-digest",
        "text-path",
        "text-status",
        "audio-digest",
        "audio-extents",
        "audio-query",
        "texture-digest",
        "texture-extent",
        "texture-record",
        "text-row",
    ],
)
def test_inconsistent_observations_never_publish(collection, damage):
    sample = collection
    if damage == "text-digest":
        sample.text["archive_sha256"] = "stale"
    elif damage == "text-path":
        sample.text["archive"] = "foreign.EMI"
    elif damage == "text-status":
        sample.text.pop("status")
    elif damage == "audio-digest":
        sample.audio["sources"][0]["sha256"] = "stale"
    elif damage == "audio-extents":
        sample.entry["offset"] -= 1
    elif damage == "audio-query":
        sample.replies[("audio", "query")]["asset"] = {
            **sample.audio["assets"][0],
            "source": "other",
        }
    elif damage == "texture-digest":
        sample.resource["sha256"] = "stale"
    elif damage == "texture-extent":
        sample.resource["offset"] -= 1
    elif damage == "texture-record":
        sample.records.append(
            {
                "source": "BIN/SAMPLE.EMI",
                "entry": 0,
                "coordinate_space": "entry-payload",
                "coordinate_source_sha256": sample.resource["sha256"],
                "kind": "sprite-cell",
                "offset": -8,
                "size": 4,
            }
        )
    else:
        set_bank(sample, 2047)
    with pytest.raises(ValueError):
        sample.catalogs.target(sample.manifest, sample.payload)


def set_bank(sample, offset):
    sample.text.pop("status")
    sample.text["entries"] = [
        {
            "class": "dialogue",
            "entry": 0,
            "offset": 2048,
            "size": len(sample.payload),
            "ram_ptr": "0x8001a000",
            "status": "ok",
        }
    ]
    sample.replies[("text", "query")] = {
        "results": [
            {
                "source": str(sample.path) + "#0@0x8001A000",
                "matches": [
                    {
                        "string_offset": offset,
                        "string_length": 3,
                        "bank": 1,
                        "number": 2,
                        "text": "abc",
                    }
                ],
            }
        ]
    }


def test_bank_preview_survives_address_case_and_conflicts_stay_unknown(collection):
    sample = collection
    set_bank(sample, 2049)
    sample.records.append({"coordinate_space": "decoded", "offset": 10000})
    data, spans, _ = sample.catalogs.target(sample.manifest, sample.payload)
    assert [(s.start, s.end, s.preview) for s in spans if s.preview] == [(1, 4, "abc")]
    segments = partition(data, spans)
    assert len(segments) == 1
    assert segments[0]["category"] == "unknown"
    assert segments[0]["start"] == 0 and segments[0]["end"] == len(data)
