"""Model-scoped maintenance for the central reverse store."""

from collections import Counter
from contextlib import closing
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import sqlite3
from uuid import uuid4

from pydantic import BaseModel, ConfigDict, Field

from harness.common.directory import (
    open_parent_chain,
    verify_parent_chain,
    close_descriptors,
)
from .central import open_store
from .paths import reverse_index_path


class PruneRequest(BaseModel):
    model_config = ConfigDict(strict=True, extra="forbid")
    model: str | None = None
    apply: bool = False
    plan: str | None = Field(default=None, pattern=r"^[a-f0-9]{64}$")
    test_table: list[str] = Field(default_factory=list)
    test_target: list[str] = Field(default_factory=list)
    vacuum: bool = False
    details: bool = False
    previous_bytes: int | None = Field(default=None, gt=0, le=2**63 - 1)


def _advice(db, report, previous_bytes):
    size = (
        db.execute("PRAGMA page_count").fetchone()[0]
        * db.execute("PRAGMA page_size").fetchone()[0]
    )
    free = report["reclaimable_bytes"]
    density = {}
    actions = []
    for table, reasons in report["findings"].items():
        if not reasons:
            continue
        total = db.execute(f'SELECT count(*) FROM "{table}"').fetchone()[0]
        density[table] = round(100 * sum(reasons.values()) / total, 2)
    if (
        report["foreign_key_violations"]
        or report["test_tables"]
        or report["test_targets"]
    ):
        actions.append("review-integrity")
    if report["rows"]:
        actions.append(
            "prioritize-prune"
            if any(p >= 10 for p in density.values())
            else "review-prune"
        )
    if free >= 16 << 20 and free * 10 >= size:
        actions.append("review-vacuum")
    growth = size - previous_bytes if previous_bytes else None
    if growth is not None and growth >= 16 << 20 and growth * 4 >= previous_bytes:
        actions.append("inspect-growth")
    return dict(
        logical_bytes=size,
        growth_bytes=growth,
        free_percent=round(100 * free / max(size, 1), 2),
        candidate_percent=density,
        recommendations=actions,
    )


def model_tables():
    from .models import Base
    from .rename_models import RenameBase
    from .status_cache import StatusCacheBase
    from .schemas import schema_for

    models = {}
    for base in (Base, RenameBase, StatusCacheBase):
        for mapper in base.registry.mappers:
            schema_for(mapper.class_)
            models[mapper.local_table.name] = mapper.local_table
    return models


PI_KEYS = {
    "pi_metrics": ("file",),
    "pi_metric_dimensions": ("dimension", "label", "file"),
    "pi_files": ("file",),
    "pi_events": ("file", "line"),
    "pi_postings": ("file", "term", "line"),
    "pi_grams": ("file", "gram", "term"),
}


def _missing_source(root, source):
    if not isinstance(source, str) or not re.fullmatch(r"src/bof3/[\w/-]+\.c", source):
        return False
    path = root / source
    if path.resolve() != path:
        return False
    try:
        path.lstat()
    except FileNotFoundError:
        return True
    return False


def _links():
    links = {
        "pi_metric_dimensions": ("pi_metrics", ("file",)),
        "pi_events": ("pi_files", ("file",)),
        "pi_postings": ("pi_events", ("file", "line")),
        "pi_grams": ("pi_postings", ("file", "term")),
    }
    return links


def _test_name(name):
    return bool(re.fullmatch(r"(?:test_[A-Za-z0-9_]+|[A-Za-z0-9_]+_test)", name))


def _test_target(value):
    return re.fullmatch(
        r"(?:test|fixture)[_/-][\w/-]+|(?:exe|emi)/test(?:[_/-][\w/-]+)?", value
    )


def _where(columns):
    return " AND ".join(f'"{key}" IS ?' for key in columns)


def _dependents(db, scope, present, identities, victims):
    edges = {}
    for child in present:
        for number, _, parent, local, remote, *_ in db.execute(
            "SELECT * FROM pragma_foreign_key_list(?)", (child,)
        ):
            edges.setdefault((child, parent, number), []).append((local, remote))
    for child, (parent, columns) in _links().items():
        if child in present and child != "pi_grams":
            edges[child, parent, None] = [(name, name) for name in columns]
    pending = {n: set(keys) for n, keys in victims.items() if keys}
    while pending:
        following = {}
        for (child, parent, _), pairs in edges.items():
            if parent not in pending:
                continue
            if (
                child not in identities
                or not re.fullmatch(r"[a-z_]+", child)
                or any(
                    not re.fullmatch(r"[a-z_0-9]+", k or "")
                    for pair in pairs
                    for k in pair
                )
            ):
                raise ValueError(
                    f"unregistered dependency of {parent}; inspect manually"
                )
            join = " AND ".join(
                f'c."{local}" = p."{remote}"' for local, remote in pairs
            )
            candidate = ",".join(f'c."{key}"' for key in identities[child])
            match = " AND ".join(
                f"p.\"{key}\" IS json_extract(j.value,'$[{i}]')"
                for i, key in enumerate(identities[parent])
            )
            query = f'SELECT {candidate} FROM json_each(?) j JOIN "{parent}" p ON {match} JOIN "{child}" c ON {join}'
            for key in db.execute(query, (json.dumps(list(pending[parent])),)):
                if child not in scope:
                    raise ValueError(
                        f"{parent} has dependent {child} rows; report database maintenance instead"
                    )
                if key not in victims[child]:
                    victims[child][key] = "dependents"
                    following.setdefault(child, set()).add(key)
        pending = following


def _plan(db, root, request):
    models = model_tables()
    known = set(models) | PI_KEYS.keys()
    if request.model is not None and request.model not in known:
        raise ValueError("unknown registry model")
    schema = dict(
        db.execute(
            "SELECT name, sql FROM sqlite_schema WHERE type='table' AND name NOT LIKE 'sqlite_%'"
        )
    )
    present = set(schema)
    scope = {request.model} & present if request.model else known & present
    tests = sorted(n for n in present - known if _test_name(n))
    test_targets = []
    if "targets" in present:
        test_targets = [
            target
            for (target,) in db.execute("SELECT id FROM targets ORDER BY id")
            if target and _test_target(target)
        ]
    drops = sorted(set(request.test_table))
    if not set(drops) <= set(tests) or request.model and drops:
        raise ValueError(
            "only explicitly selected unregistered test tables may be dropped by maintenance"
        )
    if any(not _test_target(t) for t in request.test_target):
        raise ValueError(
            "test_target must identify an explicit test or fixture namespace"
        )
    if db.execute(
        "SELECT 1 FROM sqlite_schema WHERE type='trigger' LIMIT 1"
    ).fetchone():
        raise ValueError("unexpected triggers; inspect database manually")
    for name in drops:
        if not re.match(r"CREATE TABLE\s", schema[name], re.I):
            raise ValueError("not an ordinary test table")
        if db.execute(
            "SELECT 1 FROM sqlite_schema s JOIN pragma_foreign_key_list(s.name) fk WHERE s.type='table' AND fk.\"table\"=? LIMIT 1",
            (name,),
        ).fetchone():
            raise ValueError("referenced test table requires manual review")
    links = _links()
    all_victims = {}
    identities = {}
    before = Counter()
    for table, rowid, parent, fk in db.execute("PRAGMA foreign_key_check"):
        before[table] += 1
    for name in sorted(present & known):
        columns = list(db.execute(f'PRAGMA table_info("{name}")'))
        names = [r[1] for r in columns]
        keys = tuple(r[1] for r in sorted(columns, key=lambda r: r[5]) if r[5])
        expected = (
            PI_KEYS[name]
            if name in PI_KEYS
            else tuple(c.name for c in models[name].primary_key)
        )
        if set(keys) != set(expected) or (
            name in models and set(names) != set(models[name].columns.keys())
        ):
            raise ValueError(f"unexpected schema for {name}")
        rowid = "WITHOUT ROWID" not in schema[name].upper()
        identity = ("rowid",) if rowid else keys
        identities[name] = identity
        if name not in scope:
            continue
        fields = ",".join(f'"{key}"' for key in identity)
        victims = all_victims[name] = {}

        def collect(reason, condition, params=()):
            for key in db.execute(
                f'SELECT {fields} FROM "{name}" AS child WHERE {condition}', params
            ):
                victims.setdefault(key, reason)

        if rowid and any(not r[3] and r[5] for r in columns):
            nullable = " OR ".join(
                f'"{r[1]}" IS NULL' for r in columns if not r[3] and r[5]
            )
            group = ",".join(f'"{col}"' for col in names)
            collect(
                "duplicates",
                f'({nullable}) AND rowid NOT IN (SELECT min(rowid) FROM "{name}" WHERE {nullable} GROUP BY {group})',
            )
        if before[name]:
            for _, rid, _, _ in db.execute(f'PRAGMA foreign_key_check("{name}")'):
                if rid is None:
                    raise ValueError(f"cannot resolve orphan in {name}")
                victims.setdefault((rid,), "orphans")
        if name in links:
            parent, refs = links[name]
            if parent in present:
                join = " AND ".join(f'p."{k}"=child."{k}"' for k in refs)
                if name == "pi_grams" and {"pi_files", "pi_events"} <= present:
                    join += " AND EXISTS (SELECT 1 FROM pi_events e JOIN pi_files f ON f.file=e.file WHERE e.file=p.file AND e.line=p.line)"
                collect(
                    "orphans", f'NOT EXISTS (SELECT 1 FROM "{parent}" p WHERE {join})'
                )
        if name == "status_results" and {"functions", "source_fingerprints"} <= present:
            for (
                rid,
                source,
            ) in db.execute("""SELECT s.rowid,s.source FROM status_results s
              WHERE NOT EXISTS(SELECT 1 FROM source_fingerprints p WHERE p.target_id=s.target AND p.source_path=s.source)
              AND EXISTS(SELECT 1 FROM functions f WHERE f.target_id=s.target AND f.address=s.address AND f.source IS NOT NULL)"""):
                if _missing_source(root, source):
                    victims.setdefault((rid,), "orphans")
        if request.test_target:
            column = next(
                (
                    c
                    for c in ("target_id", "target", "owner_target", "selector")
                    if c in names
                ),
                None,
            )
            if name == "targets":
                column = "id"
            if column:
                for target in request.test_target:
                    expression = (
                        "substr(selector,1,instr(selector,'@')-1)"
                        if column == "selector"
                        else f'"{column}"'
                    )
                    collect("tests", expression + "=?", (target,))
    if any(all_victims.values()):
        _dependents(db, scope, present, identities, all_victims)
    counts = {n: dict(Counter(rows.values())) for n, rows in all_victims.items()}
    deletes = {
        n: (identities[n], sorted(rows, key=repr))
        for n, rows in all_victims.items()
        if rows
    }
    stamp = reverse_index_path(root).stat()
    wal = Path(str(reverse_index_path(root)) + "-wal")
    change = wal.lstat() if wal.exists() else None
    signature = [
        None
        if not change
        else (change.st_ino, change.st_size, change.st_mtime_ns, change.st_ctime_ns),
        stamp.st_dev,
        stamp.st_ino,
        stamp.st_size,
        stamp.st_mtime_ns,
        stamp.st_ctime_ns,
        db.execute("pragma schema_version").fetchone()[0],
        request.model,
        sorted(request.test_target),
        drops,
        request.vacuum,
        deletes,
    ]
    token = sha256(json.dumps(signature, sort_keys=True).encode()).hexdigest()
    result = dict(
        plan=token,
        model=request.model,
        applied=False,
        models_scanned=len(scope),
        rows=sum(len(v[1]) for v in deletes.values()),
        findings={k: v for k, v in counts.items() if v or request.details},
        test_tables=tests,
        test_targets=test_targets,
        selected_test_targets=sorted(request.test_target),
        vacuum=request.vacuum,
        drop_tables=drops,
        unknown_tables=sorted(present - known - set(tests)),
        foreign_key_violations=sum(before.values()),
        bytes=stamp.st_size,
        reclaimable_bytes=db.execute("pragma freelist_count").fetchone()[0]
        * db.execute("pragma page_size").fetchone()[0],
    )
    if request.model is None:
        result["advice"] = _advice(db, result, request.previous_bytes)
    return result, deletes


def _backup(root):
    name = f"out/maintenance/reverse-{uuid4().hex}.backup"
    descriptors, leaf = open_parent_chain(root, name, create=True)
    try:
        fd = os.open(
            leaf,
            os.O_CREAT | os.O_EXCL | os.O_RDWR | os.O_NOFOLLOW,
            0o666,
            dir_fd=descriptors[-1],
        )
        with (
            os.fdopen(fd, "rb+") as handle,
            closing(open_store(root, read_only=True)) as source,
            closing(
                sqlite3.connect((root / name).as_uri() + "?mode=rw", uri=True)
            ) as backup,
        ):

            def verify():
                verify_parent_chain(root, name, descriptors)
                info = os.fstat(handle.fileno())
                if info.st_nlink != 1 or not os.path.samestat(
                    info, (root / name).lstat()
                ):
                    raise ValueError("unsafe backup identity")

            verify()
            source.backup(backup)
            verify()
            if backup.execute("PRAGMA quick_check(1)").fetchone() != ("ok",):
                raise ValueError("maintenance backup failed integrity validation")
    finally:
        close_descriptors(descriptors)
    return name


def maintain(root: Path, request: PruneRequest):
    root = root.absolute()
    if request.apply != bool(request.plan):
        raise ValueError("apply requires the plan from an identical report request")
    if not reverse_index_path(root).is_file():
        raise FileNotFoundError("missing reverse database")
    with closing(open_store(root, read_only=not request.apply)) as db, db:
        db.execute("BEGIN IMMEDIATE" if request.apply else "BEGIN")
        report, deletes = _plan(db, root, request)
        if not request.apply:
            return report
        if request.plan != report["plan"]:
            raise ValueError("stale maintenance plan; report again")
        if not deletes and not report["drop_tables"] and not request.vacuum:
            return dict(report, applied=True, removed=0)
        report["backup"] = _backup(root)
        if _plan(db, root, request)[0]["plan"] != request.plan:
            raise ValueError("maintenance inputs changed during backup")
        db.execute("PRAGMA defer_foreign_keys=ON")
        start = db.total_changes
        for name, (identity, keys) in deletes.items():
            db.executemany(f'DELETE FROM "{name}" WHERE {_where(identity)}', keys)
        if db.total_changes - start != report["rows"]:
            raise ValueError("unplanned cascading changes; rolling back")
        for name in report["drop_tables"]:
            db.execute(f'DROP TABLE "{name}"')
        if db.execute("PRAGMA foreign_key_check").fetchone() or db.execute(
            "PRAGMA quick_check(1)"
        ).fetchone() != ("ok",):
            raise ValueError("maintenance integrity check failed; rolling back")
        db.commit()
        report.update(applied=True, removed=report["rows"])
        try:
            if request.vacuum:
                db.execute("VACUUM")
            db.execute("PRAGMA optimize")
        except sqlite3.Error as error:
            report["optimization_error"] = str(error)
        report["bytes_after"] = reverse_index_path(root).stat().st_size
        return report
