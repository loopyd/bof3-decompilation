"""Query the native asset owners for source-qualified physical byte ranges."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from harness.common.io import repo_layout
from harness.common.logging import emit_json
from harness.common.paths import ORIGINAL_DISC_JSON_RELATIVE
from harness.domain.psx import binary_offset_for
from harness.pages.binary_map import Span
from harness.toolchain.media import MediaBuilder

TEXTURE_KINDS = {
    "sprite-bank",
    "save-icon-source",
    "palette-bank",
    "compressed-bank",
    "texture-upload",
}
TABLE_KINDS = {
    "sprite-definition-table",
    "area-surface-metadata",
    "resident-animation-bank",
}


class AssetCatalogs:
    """One native index/query pass per original source, shared by its entries."""

    def __init__(self, root: Path, media_root: Path):
        self.root = root
        self.media_root = media_root.resolve()
        layout = repo_layout(root)
        builder = MediaBuilder(layout)
        self.text = builder.executable("text")
        self.audio = builder.executable("audio")
        self.textures = builder.executable("textures")
        self.sources = {}
        self.originals = {
            row["path"]: row
            for row in json.loads((root / ORIGINAL_DISC_JSON_RELATIVE).read_text())[
                "files"
            ]
        }

    def query(self, tool, *arguments, json_output=True):
        process = subprocess.run(
            [str(tool), *map(str, arguments)],
            cwd=self.root,
            capture_output=True,
            text=True,
            check=False,
        )
        if process.returncode:
            raise ValueError(
                f"pages asset query failed ({Path(tool).name}): {process.stderr.strip()}"
            )
        return json.loads(process.stdout) if json_output else None

    def source(self, disc_path: str):
        if disc_path not in self.sources:
            self.sources[disc_path] = self.collect(disc_path)
        return self.sources[disc_path]

    def texture_source(self, path: Path, disc_path: str, size: int, digest: str):
        with TemporaryDirectory(prefix="bof3-pages-assets-") as directory:
            catalog = Path(directory) / "textures.json"
            self.query(
                self.textures,
                "index",
                path,
                "--source",
                disc_path,
                "--output",
                catalog,
                json_output=False,
            )
            index = json.loads(catalog.read_text())
            if len(index["files"]) != 1 or any(
                index["files"][0].get(key) != value
                for key, value in {
                    "path": disc_path,
                    "size": size,
                    "sha256": digest,
                }.items()
            ):
                raise ValueError(f"texture source identity differs: {disc_path}")
            resources = self.query(self.textures, "query", catalog, "--json")
            records = self.query(self.textures, "query", catalog, "--records", "--json")
        return resources, records

    def collect(self, disc_path: str):
        path = self.media_root / "out/extracted" / disc_path
        if not path.is_file():
            raise ValueError(
                f"missing original source out/extracted/{disc_path}; run just extract"
            )
        data = path.read_bytes()
        digest = hashlib.sha256(data).hexdigest()
        expected = self.originals.get(disc_path, {})
        if expected.get("sha256") != digest or expected.get("size") != len(data):
            raise ValueError(f"source differs from original US inventory: {disc_path}")
        emit_json(dict(event="classify", path=str(disc_path)), flush=True)
        count = expected["emi_entries"]
        if count is None:
            entries = {None: (0, len(data))}
            ranges = []
        else:
            entries, ranges = self._texture_ranges(path, disc_path, data, digest, count)
            ranges.extend(self._audio_ranges(path, data, digest, entries))
        ranges.extend(self._text_ranges(path, digest, entries))
        for entry, span in ranges:
            offset, size = entries[entry]
            start = offset if entry is not None else binary_offset_for(data)
            if not start <= span.start < span.end <= offset + size:
                raise ValueError(
                    f"asset range escapes original entry: {disc_path}#{entry}: {span}"
                )
        return data, digest, entries, ranges

    def _texture_ranges(
        self, path: Path, disc_path: str, data: bytes, digest: str, count: int
    ):
        resources, records = self.texture_source(path, disc_path, len(data), digest)
        ranges = []
        entries = {}
        hashes = {}
        for row in resources:
            entry = row["entry"]
            start, size = row["offset"], row["size"]
            if (
                entry in entries
                or entry not in range(count)
                or row["source"] != disc_path
                or not 0 <= start <= start + size <= len(data)
                or row["sha256"]
                != hashlib.sha256(data[start : start + size]).hexdigest()
            ):
                raise ValueError(f"texture entry identity differs: {disc_path}#{entry}")
            entries[entry] = (start, size)
            hashes[entry] = row["sha256"]
            category = (
                "texture"
                if row["kind"] in TEXTURE_KINDS
                else "table"
                if row["kind"] in TABLE_KINDS
                else None
            )
            if category:
                ranges.append(
                    (
                        entry,
                        Span(
                            row["offset"],
                            row["offset"] + row["size"],
                            category,
                            f"textures: {row['kind']}",
                        ),
                    )
                )
        if len(entries) != count:
            raise ValueError(f"incomplete texture entry table: {disc_path}")
        for row in records:
            if row["coordinate_space"] != "entry-payload":
                continue
            entry = row["entry"]
            if (
                entry not in entries
                or row["source"] != disc_path
                or row["coordinate_source_sha256"] != hashes[entry]
            ):
                raise ValueError(
                    f"texture record identity differs: {disc_path}#{entry}"
                )
            base, size = entries[entry]
            if not 0 <= row["offset"] <= row["offset"] + row["size"] <= size:
                raise ValueError(f"texture record escapes entry: {disc_path}#{entry}")
            category = (
                "texture"
                if row["kind"] in {"bank-image", "palette-record", "save-icon-frame"}
                else "table"
                if row["kind"] in {"sprite-cell", "sprite-definition", "resident-group"}
                else None
            )
            if category and row["size"]:
                ranges.append(
                    (
                        entry,
                        Span(
                            base + row["offset"],
                            base + row["offset"] + row["size"],
                            category,
                            f"textures record: {row['kind']}",
                            40,
                        ),
                    )
                )
        return entries, ranges

    def _text_ranges(self, path: Path, digest: str, entries: dict):
        text_index = self.query(self.text, "index", path, "--json")
        if text_index.get("archive_sha256") != digest or text_index.get(
            "archive"
        ) != str(path):
            raise ValueError(f"text archive identity differs: {path.name}")
        layouts = text_index["entries"]
        if layouts == [] and text_index.get("status") == "no-verified-layout":
            return []
        if not layouts or text_index.get("status") is not None:
            raise ValueError(f"unexpected text layout status: {path.name}")
        ranges = []
        for row in layouts:
            if row["status"] != "ok" or entries.get(row["entry"]) != (
                row["offset"],
                row["size"],
            ):
                raise ValueError(f"text layout differs: {path.name}: {row['status']}")
            if row["class"] in {"dialogue", "battle"}:
                ranges.append(
                    (
                        row["entry"],
                        Span(
                            row["offset"],
                            row["offset"] + row["size"],
                            "text",
                            f"text index: {row['class']} bank",
                        ),
                    )
                )
        banks = {
            f"{path}#{row['entry']}@0x{int(row['ram_ptr'], 16):08X}": row
            for row in layouts
            if row["class"] in {"dialogue", "battle"}
        }
        text_query = self.query(self.text, "query", path, "--json")
        for report in text_query["results"]:
            literal = report.get("schema") == "bof3.literal-query/v1"
            bank = banks.get(report.get("source"))
            entry = report.get("entry")
            if literal:
                if (
                    report["source_sha256"] != digest
                    or report.get("source") != str(path)
                    or not any(layout["entry"] == entry for layout in layouts)
                    or report.get("entry_offset", entries[entry][0])
                    != entries[entry][0]
                ):
                    raise ValueError(f"text source identity differs: {path.name}")
            elif bank is None:
                raise ValueError(f"text query has no matching bank: {path.name}")
            for row in report["matches"]:
                start, length = row["string_offset"], row["string_length"]
                if literal and row["file_offset"] != start:
                    raise ValueError(f"text row file offset differs: {path.name}")
                if length:
                    detail = (
                        f"text query: {report['source_schema']} at 0x{start:X}"
                        if literal
                        else f"text query: {bank['class']} bank {row['bank']} row {row['number']}"
                    )
                    ranges.append(
                        (
                            entry if literal else bank["entry"],
                            Span(
                                start,
                                start + length,
                                "text",
                                detail,
                                30,
                                row["text"],
                            ),
                        )
                    )
        return ranges

    def _audio_ranges(self, path: Path, data: bytes, digest: str, entries: dict):
        args = ("--mode", "audio", "--archive", path)
        audio = self.query(self.audio, "index", *args, "--json")
        if len(audio["sources"]) != 1 or audio.get("schema") != "bof3.audio-catalog/v1":
            raise ValueError(f"invalid audio catalog: {path.name}")
        source = audio["sources"][0]
        mapping = audio.get("runtime_mapping")
        if (
            source["sha256"] != digest
            or source["bytes"] != len(data)
            or source["source"] != str(path.resolve())
            or not mapping
            or mapping["schema"] != "bof3.audio-mapping/v1"
        ):
            raise ValueError(f"audio source identity differs: {path.name}")
        ids = {}
        for row in source["entries"]:
            entry = row["entry"]
            if (
                entries.get(entry) != (row["offset"], row["bytes"])
                or row["id"] != f"{source['source']}#entry={entry}"
                or row["id"] in ids
            ):
                raise ValueError(f"audio entry differs: {path.name}#{entry}")
            ids[row["id"]] = entry
        if len(ids) != len(entries):
            raise ValueError(f"incomplete audio entry table: {path.name}")
        known = {}
        for asset in audio["assets"]:
            if asset["source"] != source["source"] or asset["entry"] not in entries:
                raise ValueError(f"audio asset identity differs: {path.name}")
            if asset["kind"] != "bank":
                continue
            selected = self.query(
                self.audio, "query", *args, "--id", asset["id"], "--json"
            )
            if (
                selected["asset"] != asset
                or ids.get(asset["id"]) != asset["entry"]
                or selected.get("runtime_mapping") != mapping
            ):
                raise ValueError(f"audio query identity differs: {path.name}")
            known[asset["id"]] = "bank"
        for association in mapping["associations"]:
            if association["bank"] not in known:
                raise ValueError(f"unqualified audio bank: {path.name}")
            for field, kind in (
                ("body_entries", "body"),
                ("auxiliary_entries", "auxiliary"),
                ("songs", "song"),
            ):
                for identity in association[field]:
                    if identity not in ids:
                        raise ValueError(f"unqualified audio {kind}: {path.name}")
                    known[identity] = kind
        ranges = []
        for identity, kind in known.items():
            entry = ids[identity]
            start, size = entries[entry]
            if size:
                ranges.append(
                    (entry, Span(start, start + size, "audio", f"audio query: {kind}"))
                )
        return ranges

    def target(self, manifest, binary: bytes):
        disc_path, separator, slot = manifest.disc_id.partition("#")
        entry = int(slot) if separator else None
        data, digest, entries, ranges = self.source(disc_path)
        if entry not in entries:
            raise ValueError(f"missing catalog entry: {manifest.disc_id}")
        offset, size = entries[entry]
        original = data[offset : offset + size]
        payload_offset = binary_offset_for(original) if entry is None else 0
        if original[payload_offset:] != binary:
            raise ValueError(f"original source differs from target: {manifest.disc_id}")
        spans = [
            Span(
                span.start - offset,
                span.end - offset,
                span.category,
                span.detail,
                span.priority,
                span.preview,
            )
            for slot, span in ranges
            if slot == entry
        ]
        return (
            original,
            spans,
            {"id": manifest.disc_id, "sha256": digest, "offset": offset},
        )
