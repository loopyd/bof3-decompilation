"""Reviewed duplicate and analyzer-only candidate index groups."""

from __future__ import annotations

import json
from collections import defaultdict


def insert_duplicate_groups(index) -> None:
    rows = index.reviewed_identity_rows()
    groups: dict[tuple[str, int], list[tuple]] = defaultdict(list)
    for row in rows:
        groups[(row[0], row[1])].append(row)
    for (digest, size), members in groups.items():
        if len(members) < 2:
            continue
        exact = [member for member in members if member[4] == "exact"]
        representative = (exact or members)[0]
        unlifted = sum(member[4] == "unlifted" for member in members)
        # Shared templates save lift effort, not runtime instructions: a
        # reusable representative removes one lift per still-unlifted member.
        effort = unlifted if exact else 0
        blockers = [] if exact else ["no exact member"]
        # Default-excluded from `rev-query duplicates` unless every member
        # is a classified return-only stub.
        trivial = int(all(member[8] is not None for member in members))
        index.insert_duplicate_group(
            (
                digest,
                size,
                len(members),
                unlifted,
                len({member[3] for member in members}),
                representative[2],
                "reusable" if exact else "analysis_representative",
                effort,
                json.dumps(blockers),
                trivial,
            )
        )
        index.insert_duplicate_members(
            (
                digest,
                size,
                member[2],
                member[4],
                member[5],
                member[9],
                int(member[6] == digest and member[7] == size),
            )
            for member in members
        )


def insert_unconfirmed_candidates(index) -> None:
    candidates: dict[tuple[str, int], list[str]] = defaultdict(list)
    for digest, size, function_id in index.unreviewed_function_rows():
        candidates[(digest, size)].append(function_id)
    for (digest, size), members in candidates.items():
        if len(members) > 1:
            index.insert_unconfirmed_candidate(
                digest, size, len(members), json.dumps(members)
            )
