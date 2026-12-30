"""Publish compatible, installed invocation groups from a fresh merge packet."""

from hashlib import sha256
from pathlib import Path
import re
import tomllib

from harness.commands.gate import _generation
from harness.common.files import read_file
from harness.common.lease import acquire_writer
from harness.common.lexicon import c_preprocessing_tokens, mask_c_text
from harness.domain.functions import parse_function_records
from harness.naming.combined import CombinedEdit, publish_combined
from harness.decomp import metadata
from harness.domain.manifests import load_target_manifests
from harness.domain.ids import parse_function_id
from harness.domain.registry import resolve_target_functions
from harness.domain.target_units import split_units
from .extraction import _plan
from .merge import _snapshot, verify_merge


def _destination(root, group, before):
    sources = group["sources"]
    clean = [s for s in sources if not re.search(r"\d$", Path(s).stem)]
    if clean:
        return max(clean, key=lambda s: len(parse_function_records(before[s])))
    first = Path(sources[0])
    stem = re.sub(r"_?\d+$", "", first.stem)
    if not re.fullmatch(r"[a-z][A-Za-z0-9]*", stem):
        raise ValueError(f"no semantic merge stem: {first}")
    dest = first.with_name(stem + ".c")
    if read_file(root, str(dest), missing_ok=True) is not None:
        owner = Path(group["target"])
        if owner.parts[:2] == ("emi", first.parent.name):
            owner = Path(*owner.parts[2:])
        dest = first.parent / owner / dest.name
    return str(dest)


def _join(texts):
    if len(texts) == 1:
        return texts[0]
    includes = None
    declarations = {}
    bodies = []
    for text in texts:
        records = parse_function_records(text)
        prefix = text[: records[0].metadata_start]
        headers = tuple(re.findall(r"(?m)^#include [^\n]+", prefix))
        if includes is None:
            includes = headers
        if (
            not headers
            or headers != includes
            or not prefix.startswith("\n".join(headers))
        ):
            raise ValueError("incompatible include order in merge family")
        start = len("\n".join(headers))
        masked = mask_c_text(prefix)
        for end in re.finditer(";", masked):
            stop = prefix.find("\n", end.end())
            if stop < 0 or stop < start or masked[end.end() : stop].strip():
                raise ValueError("expected one declaration per line")
            block = prefix[start:stop].strip()
            tokens = c_preprocessing_tokens(block)
            if (
                not tokens
                or tokens[0] not in ("extern", "typedef", "void")
                or any(t in tokens for t in ("#", "{", "}", "="))
            ):
                raise ValueError("unsafe declaration in merge source")
            declarations.setdefault(tokens, block)
            start = stop + 1
        if prefix[start:].strip():
            raise ValueError("unsupported merge preamble")
        bodies.append(text[records[0].metadata_start :].rstrip())
    return "\n\n".join(["\n".join(includes), *declarations.values(), *bodies]) + "\n"


def _claims(text, sources, dest, *, grouped=False):
    doc = tomllib.loads(text)
    first = (
        None
        if grouped
        else next(
            s
            for field in ("sources", "support_sources")
            for s in doc.get(field, ())
            if s in sources
        )
    )
    for path in sources:
        if first != path:
            text, count = re.subn(
                rf'(?m)^[ \t]*"{re.escape(path)}",?[ \t]*\n', "", text
            )
            if count != 1:
                raise ValueError(f"cannot remove source claim: {path}")
    if grouped:
        claims = doc.get("target_sources", [])
        if dest in claims:
            return text
        if "target_sources" in doc:
            suffix = ", " if claims else ""
            text, count = re.subn(
                r"(?m)^target_sources *= *\[", rf'\g<0>"{dest}"{suffix}', text
            )
        else:
            text, count = re.subn(
                r"(?m)^(?:sources|support_sources) *=",
                rf'target_sources = ["{dest}"]\n\g<0>',
                text,
                count=1,
            )
        if count != 1 or tomllib.loads(text).get("target_sources") != [dest, *claims]:
            raise ValueError(f"cannot add target source claim: {dest}")
        return text
    if text.count(f'"{first}"') != 1:
        raise ValueError(f"ambiguous source claim: {first}")
    return text.replace(f'"{first}"', f'"{dest}"')


def _placement(text, members, dest, views, target=None):
    for member in members:
        symbol = re.escape(member["symbol"])
        source = re.escape(views.get(member["source"], member["source"]))
        pattern = (
            rf"(?m)^(?P<indent> +)- c\n(?P=indent)- {symbol}\n"
            rf"(?:(?P=indent)- '@source: {source}'\n)?"
            rf"(?:(?P=indent)- '@target: {re.escape(target or '')}'\n)?"
            r"(?!(?P=indent)- '@(?:source|target):)"
        )

        def replace(match):
            indent = match["indent"]
            row = f"{indent}- c\n{indent}- {member['symbol']}\n{indent}- '@source: {dest}'\n"
            if target:
                row += f"{indent}- '@target: {target}'\n"
            return row

        text, count = re.subn(pattern, replace, text)
        if count != 1:
            raise ValueError(f"unsupported Splat source row: {symbol}")
    return text


def _flat_text(units):
    prefix = None
    blocks = []
    for owner, text in sorted(units.items()):
        match = re.match(r"(?:#include [^\n]+\n)+", text)
        if not match or (prefix is not None and prefix != match[0]):
            raise ValueError("incompatible include order in target family")
        prefix = match[0]
        body = text[match.end() :].strip("\n")
        blocks.append(f"/* @target {owner} */\n{body}")
    return prefix + "\n" + "\n\n".join(blocks) + "\n"


def _composition(root, plan):
    views = plan["views"]
    before = {k: v for k, v in plan["before"].items() if k not in views}
    after = before.copy()
    groups = plan["groups"]
    grouped = len(groups) > 1 or bool(views)
    if (
        len({g["target"] for g in groups}) != len(groups)
        or len(set(views.values())) > 1
    ):
        raise ValueError("incompatible target groups or multiple authored families")
    if views:
        dest = next(iter(views.values()))
        units = split_units(before[dest])
    else:
        dest = _destination(root, groups[0], before)
        units = {}
        if dest not in groups[0]["sources"] and dest in before:
            raise ValueError(f"merge destination collision: {dest}")
        before.setdefault(dest, None)
    for group in groups:
        owner = group["target"]
        paths = group["sources"]
        old = [path for path in paths if path not in views]
        if (owner in units) != (len(old) < len(paths)):
            raise ValueError(f"ambiguous target block: {owner}")
        for path in old:
            after[path] = None
        units[owner] = _join([plan["before"][path] for path in paths])
        manifest, splat = group["manifest"], group["splat"]
        after[manifest] = _claims(after[manifest], old, dest, grouped=grouped)
        after[splat] = _placement(
            after[splat],
            [plan["members"][k] for k in group["selectors"]],
            dest,
            views,
            owner if grouped else None,
        )
    after[dest] = _flat_text(units) if grouped else units[groups[0]["target"]]

    def encode(files):
        return {
            path: text.encode() if text is not None else None
            for path, text in files.items()
        }

    return CombinedEdit(encode(before), encode(after), {}, ())


def apply_merge(root, packet, digest):
    root = root.resolve()
    plan = _plan(root, packet, digest)
    live = _snapshot(root, plan["target"], plan["selector"], plan["definition"])
    if dict(live, gates=plan["gates"]) != plan:
        raise ValueError("stale merge packet")
    edit = _composition(root, live)
    changed = sorted(k for k in edit.after if edit.before[k] != edit.after[k])
    if changed:

        def check_pre():
            if (
                sha256(read_file(root, live["header"])).hexdigest()
                != live["header_sha256"]
            ):
                raise ValueError("merge definition changed")
            manifests = load_target_manifests(root)
            for group in live["groups"]:
                refs = tuple(map(parse_function_id, group["selectors"]))
                functions = resolve_target_functions(root, refs, manifests=manifests)
                pins = _generation(
                    root, [(f.id, f.manifest, f.source) for f in functions]
                )
                if any(
                    pins[f.source] != plan["gates"].get(str(f.id)) for f in functions
                ):
                    raise ValueError("merge native inputs changed")
            if any(
                read_file(root, k, missing_ok=True) != v for k, v in edit.before.items()
            ):
                raise ValueError("merge inputs changed")

        def check_post():
            manifests = load_target_manifests(root)
            for group in live["groups"]:
                report = metadata.report(
                    root,
                    group["target"],
                    check=True,
                    selectors=tuple(group["selectors"]),
                    manifests=manifests,
                )
                exact = {
                    str(parse_function_id(r["selector"]))
                    for r in report["records"]
                    if r.get("selector")
                    and (r.get("measurement") or {}).get("state") == "live"
                    and r["measurement"].get("status") == "exact"
                }
                if not report["passed"] or exact != set(group["selectors"]):
                    raise ValueError(
                        f"merge verification failed: {group['target']} {report['findings'][:1]} {exact}"
                    )

        with acquire_writer(root):
            publish_combined(
                root,
                edit,
                verify_current=check_pre,
                verify_final=check_post,
            )
    result = verify_merge(root, packet, digest)
    return dict(result, changed=changed, applied=bool(changed))
