"""Disposable, scope-keyed Pi ledger metadata index."""

from __future__ import annotations

from difflib import SequenceMatcher
import json
from pathlib import Path
import re
from harness.repository.central import open_store

from harness.repository.core import SqliteRepository

DIMENSIONS = ("agent", "lane", "selector", "model", "error_classification", "campaign")


def grams(term: str) -> set[str]:
    return {term[i : i + 2] for i in range(len(term) - 1)}


def similarity(keyword: str, term: str) -> int:
    term = term.lower()
    if keyword == term:
        return 100
    if keyword in term:
        return 95
    if len(keyword) < 4:
        return 0
    score = max(
        (
            SequenceMatcher(None, keyword, part).ratio()
            for part in [term, *re.split(r"[^a-z0-9]+", term)]
            if len(keyword) * 0.6 <= len(part) <= len(keyword) * 1.6
        ),
        default=0,
    )
    return round(score * 94) if score >= 0.74 else 0


class PiRepository(SqliteRepository):
    def __init__(self) -> None:
        root = Path.cwd()
        super().__init__(open_store(root), root=root)
        self.connection.create_function("similarity", 2, similarity, deterministic=True)

    def prepare(self) -> None:
        self.execute("BEGIN IMMEDIATE")
        self.execute("""CREATE TABLE IF NOT EXISTS pi_metrics (
            file TEXT PRIMARY KEY, generation TEXT NOT NULL, start INTEGER NOT NULL,
            stop INTEGER NOT NULL, report TEXT NOT NULL
        ) WITHOUT ROWID""")
        self.execute("""CREATE TABLE IF NOT EXISTS pi_metric_dimensions (
            dimension TEXT, label TEXT, file TEXT, PRIMARY KEY(dimension, label, file)
        ) WITHOUT ROWID""")
        self.execute(
            "CREATE INDEX IF NOT EXISTS pi_metric_file ON pi_metric_dimensions(file)"
        )
        self.execute("""CREATE TABLE IF NOT EXISTS pi_files (
            file TEXT PRIMARY KEY, generation TEXT, size INTEGER, digest TEXT, lines INTEGER
        )""")
        self.execute("""CREATE TABLE IF NOT EXISTS pi_events (
            file TEXT, line INTEGER, terms TEXT, PRIMARY KEY(file, line)
        ) WITHOUT ROWID""")
        self.execute("""CREATE TABLE IF NOT EXISTS pi_postings (
            file TEXT, term TEXT, line INTEGER, PRIMARY KEY(file, term, line)
        ) WITHOUT ROWID""")
        self.execute("""CREATE TABLE IF NOT EXISTS pi_grams (
            file TEXT, gram TEXT, term TEXT, PRIMARY KEY(file, gram, term)
        ) WITHOUT ROWID""")

    def metrics(self, file: str, generation: str, start: int, stop: int) -> dict | None:
        row = self.row(
            """SELECT report FROM pi_metrics WHERE file=? AND generation=? AND start=? AND stop=?
            AND (SELECT count(*) FROM pi_metric_dimensions WHERE file=pi_metrics.file)=?""",
            (file, generation, start, stop, len(DIMENSIONS) - 1),
        )
        return json.loads(row["report"]) if row else None

    def save_metrics(
        self, file: str, generation: str, start: int, stop: int, report: dict
    ) -> None:
        self.execute(
            "INSERT OR REPLACE INTO pi_metrics VALUES (?,?,?,?,?)",
            (
                file,
                generation,
                start,
                stop,
                json.dumps(report, separators=(",", ":"), allow_nan=False),
            ),
        )

        self.execute("DELETE FROM pi_metric_dimensions WHERE file=?", (file,))
        self.execute_many(
            "INSERT INTO pi_metric_dimensions VALUES (?,?,?)",
            (
                (dimension, report[dimension], file)
                for dimension in DIMENSIONS
                if dimension != "campaign"
            ),
        )

    def aggregate(self, scope: list[tuple], dimensions: tuple[str, ...]) -> dict:
        self.execute("""CREATE TEMP TABLE selected_metrics (
            file TEXT PRIMARY KEY, generation TEXT, start INTEGER, stop INTEGER, campaign TEXT
        ) WITHOUT ROWID""")
        self.execute_many("INSERT INTO selected_metrics VALUES (?,?,?,?,?)", scope)
        self.execute("CREATE INDEX selected_campaign ON selected_metrics(campaign)")
        groups = {}
        for dimension in dimensions:
            if dimension == "campaign":
                source = "SELECT campaign AS label, * FROM selected_metrics"
                params = ()
            else:
                source = """SELECT label, s.* FROM pi_metric_dimensions d
                    JOIN selected_metrics s USING(file) WHERE dimension=?"""
                params = (dimension,)
            rows = self.rows(
                f"""SELECT label, count(*) sessions,
                sum(coalesce(json_extract(report,'$.usage.turns'),0)) turns,
                sum(coalesce(json_extract(report,'$.usage.totalTokens'),0)) totalTokens,
                sum(json_extract(report,'$.usage.span_ms')) span_ms,
                sum(coalesce(json_extract(report,'$.usage.missing_usage'),0)) missing_usage,
                sum(coalesce((SELECT sum(json_extract(value,'$.calls')) FROM json_each(report,'$.tools')),0)) calls,
                sum(coalesce((SELECT sum(json_extract(value,'$.errors')) FROM json_each(report,'$.tools')),0)) errors
                FROM ({source}) JOIN pi_metrics USING(file,generation,start,stop)
                GROUP BY label ORDER BY label""",
                params,
            )
            if sum(row["sessions"] for row in rows) != len(scope):
                raise ValueError("incomplete Pi dimension index")
            groups[dimension] = {row.pop("label"): row for row in rows}
        return groups

    def generation(self, file: str) -> dict | None:
        return self.row("SELECT * FROM pi_files WHERE file=?", (file,))

    def clear(self, file: str) -> None:
        for table in ("pi_events", "pi_postings", "pi_grams"):
            self.execute(f"DELETE FROM {table} WHERE file=?", (file,))

    def index(self, file: str, events: list[tuple[int, list[str]]]) -> None:
        self.execute_many(
            "INSERT INTO pi_events VALUES (?,?,?)",
            ((file, line, json.dumps(terms)) for line, terms in events),
        )
        self.execute_many(
            "INSERT INTO pi_postings VALUES (?,?,?)",
            ((file, term, line) for line, terms in events for term in terms),
        )
        vocabulary = {term for _, terms in events for term in terms}
        self.execute_many(
            "INSERT OR IGNORE INTO pi_grams VALUES (?,?,?)",
            ((file, gram, term) for term in vocabulary for gram in grams(term.lower())),
        )

    def record(
        self, file: str, generation: str, size: int, digest: str, lines: int
    ) -> None:
        self.execute(
            "INSERT OR REPLACE INTO pi_files VALUES (?,?,?,?,?)",
            (file, generation, size, digest, lines),
        )

    def search(
        self,
        files: list[str],
        keywords: list[str],
        minimum: int,
        limit: int,
        offset: int,
    ) -> tuple[int, list[dict]]:
        params = {
            "files": json.dumps(files),
            "grams": json.dumps([(k, g) for k in keywords for g in grams(k)]),
            "minimum": minimum,
            "limit": limit,
            "offset": offset,
        }
        rows = self.rows(
            """
            WITH candidates AS MATERIALIZED (
                SELECT DISTINCT json_extract(q.value,'$[0]') AS keyword, g.file, g.term
                FROM json_each(:files) f CROSS JOIN json_each(:grams) q
                CROSS JOIN pi_grams g WHERE g.file=f.value AND g.gram=json_extract(q.value,'$[1]')
            ), scores AS MATERIALIZED (
                SELECT file, term, keyword, similarity(keyword, term) AS score FROM candidates
            ), matches AS (
                SELECT s.file, p.line, s.keyword, max(score) AS best
                FROM scores s CROSS JOIN pi_postings p
                WHERE score>0 AND p.file=s.file AND p.term=s.term
                GROUP BY s.file, p.line, s.keyword
            ), ranked AS MATERIALIZED (
                SELECT file, line, count(*) AS matched, round(avg(best),1) AS score
                FROM matches GROUP BY file, line HAVING count(*)>=:minimum
            ), page AS (
                SELECT * FROM ranked ORDER BY matched DESC, score DESC, file, line
                LIMIT :limit OFFSET :offset
            )
            SELECT totals.total, page.*, pi_events.terms
            FROM (SELECT count(*) AS total FROM ranked) totals LEFT JOIN page ON true
            LEFT JOIN pi_events USING(file,line)
            ORDER BY matched DESC, score DESC, file, line
        """,
            params,
        )
        total = rows[0]["total"]
        hits = []
        for row in rows:
            if row["file"] is not None:
                del row["total"]
                row["terms"] = json.loads(row["terms"])
                hits.append(row)
        return total, hits
