import argparse
import json
from pathlib import Path


def documents():
    yield Path("AGENTS.md")
    yield from Path(".pi/agents").glob("*.md")
    for skill in Path(".agents/skills").iterdir():
        if skill.is_symlink() or not skill.is_dir():
            continue
        yield skill / "SKILL.md"
        references = skill / "references"
        if not references.is_symlink():
            yield from references.rglob("*.md")


def main():
    parser = argparse.ArgumentParser(
        description="Count project instructions from the repository root."
    )
    parser.add_argument(
        "--top",
        type=int,
        help="Show the largest N files; totals always cover all files.",
    )
    args = parser.parse_args()
    if args.top is not None and args.top < 1:
        parser.error("--top must be positive")

    rows = []
    for path in sorted(documents()):
        if path.is_symlink():
            continue
        text = path.read_bytes().decode("utf-8")
        rows.append(dict(path=str(path), words=len(text.split()), characters=len(text)))
    rows.sort(key=lambda row: row["characters"], reverse=True)
    totals = {key: sum(row[key] for row in rows) for key in ("words", "characters")}
    print(json.dumps(dict(files=len(rows), **totals, documents=rows[: args.top])))


if __name__ == "__main__":
    main()
