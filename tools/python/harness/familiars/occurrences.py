"""Bind the supported direct-call and macro pointer-argument forms to reviewed
occurrences."""

from __future__ import annotations

from harness.common.models import HarnessRecord, dataclass
import hashlib
import re

from harness.build.expansion import source_lines
from harness.common.lexicon import c_preprocessing_tokens, iter_c_lexemes, mask_c_text
from harness.domain.c_context import declaration_records
from harness.domain.functions import parse_function_records
from harness.domain.ids import FunctionId

from .calls import _original_calls, external_prototype
from .resolution import Facts


@dataclass(frozen=True)
class ForeignOccurrences(HarnessRecord):
    source: str
    sha256: str
    spans: tuple[tuple[int, int], ...]
    selectors: tuple[str, ...]
    callsites: tuple[tuple[str, tuple[int, ...], tuple[int, ...]], ...]


def _confirmed_sites(facts, identity, supplier, address, source, expected):
    manifest, _ = facts.manifest(identity.target.value)
    contexts = {"all-loads"} | {
        row.context
        for row in manifest.game_residency
        if row.supplier_address == address
    }
    sites = None
    for context in sorted(contexts):
        edges = [
            edge
            for edge in _original_calls(facts, identity, context)
            if edge.destination_address == address
        ]
        # A compiler may tail-merge several source calls into one original
        # callsite, so the confirmed original roster may be smaller than the
        # authored call count; only an excess of original calls is a mismatch.
        if len(edges) > expected or any(
            edge.status != "confirmed"
            or edge.destination is None
            or edge.destination.target != supplier
            for edge in edges
        ):
            raise ValueError(
                f"{source}: unique original callsite or supplier is unconfirmed for {context}"
            )
        observed = {edge.evidence[1].address for edge in edges}
        if (
            len(observed) > expected
            or None in observed
            or (sites is not None and sites != observed)
        ):
            raise ValueError(
                f"{source}: residency evidence does not identify the same original callsites"
            )
        sites = observed
    return sites


def retained_callsites(facts, owner, supplier, address, sites):
    """Account for unchanged ASM callers alongside proven direct C imports."""
    retained = {}
    for site in sites:
        if site["source"] is None:
            retained.setdefault(site["function"], []).append(site)
    result = set()
    for entry, group in retained.items():
        image = facts.image(owner)
        boundary = image.layout.find_boundary_at(entry)
        body = image.body(entry)
        if (
            not boundary
            or boundary.kind != "asm"
            or boundary.source is not None
            or not body
            or any(
                row["kind"] != "jal"
                or row.get("retained_sha256") != hashlib.sha256(body).hexdigest()
                for row in group
            )
        ):
            raise ValueError(f"unverified retained foreign caller: {owner}@{entry:08x}")
        expected = {row["site"] for row in group}
        confirmed = _confirmed_sites(
            facts, image.function(entry), supplier, address, owner, len(group)
        )
        if expected != confirmed:
            raise ValueError(f"retained transfer set changed: {owner}@{entry:08x}")
        result.update(expected)
    return result


def _argument_position(masked: str, start: int) -> bool:
    """True when the token at start occupies a macro argument list position."""
    return masked[:start].rstrip().endswith((",", "("))


def bind_direct_occurrences(
    facts: Facts,
    owner: str,
    source: str,
    supplier: str,
    address: int,
    spelling: str,
    *,
    expanded: str,
) -> ForeignOccurrences:
    """Collect candidate spans for a later compiler-to-original callsite check.

    The configured expansion and original call roster are independent evidence.
    Matching them here does not authorize a live edit.
    """
    manifest, _ = facts.manifest(owner)
    path = facts.root / source
    if (
        source not in manifest.sources and source not in manifest.support_sources
    ) or path.suffix != ".c":
        raise ValueError(f"{source}: foreign occurrence is not in an authored C unit")
    content, proof = facts.file(source, "foreign-occurrence-source")
    text = content.decode("utf-8")
    token = re.compile(r"\b" + re.escape(spelling) + r"\b")
    masked = mask_c_text(text)
    if re.search(r"\\\r?\n|\?\?", text):
        raise ValueError(
            f"{source}: source spelling may be changed before preprocessing"
        )
    matches = tuple(token.finditer(masked))
    declaration = external_prototype(text, masked, spelling, address)
    if declaration is None:
        raise ValueError(f"{source}: expected one address-tagged external declaration")
    declared_tokens = tuple(
        token.finditer(masked, declaration.start(), declaration.end())
    )
    if len(declared_tokens) != 1:
        raise ValueError(
            f"{source}: external declaration contains ambiguous occurrences"
        )
    records = parse_function_records(text, validate_progress=False)
    calls = {}
    pointer_arguments = set()
    for match in matches:
        if match.span() == declared_tokens[0].span():
            continue
        record = next(
            (
                row
                for row in records
                if row.implementation_start <= match.start() < row.implementation_end
            ),
            None,
        )
        statement = masked[match.start() :].split("\n", 1)[0]
        call_form = bool(
            record is not None
            and record.kind == "function"
            and re.match(re.escape(spelling) + r"[ \t]*\(", statement)
        )
        # A macro-generated body may receive the symbol as a pointer argument
        # in argument position, whether the enclosing unit is a standalone
        # template or an ordinary function that invokes the macro; the
        # attributed expansion and the original callsite roster confirm the
        # call the macro makes through it.
        argument_form = bool(
            record is not None
            and record.kind in ("template", "function")
            and re.match(re.escape(spelling) + r"[ \t]*[),]", statement)
            and _argument_position(masked, match.start())
        )
        if not (call_form or argument_form):
            raise ValueError(
                f"{source}: foreign occurrence is not a direct call in a function"
            )
        calls.setdefault(record.address, []).append(match)
        if argument_form:
            pointer_arguments.add(match.start())
    if not calls or declaration.end() > min(
        match.start() for group in calls.values() for match in group
    ):
        raise ValueError(
            f"{source}: foreign declaration must precede its reviewed calls"
        )
    lines = source_lines(facts.root, path, expanded)
    expected_counts = {}
    for match in matches:
        line = text.count("\n", 0, match.start()) + 1
        expected_counts[line] = expected_counts.get(line, 0) + 1
    active_counts = {
        line: count
        for line, fragments in lines.items()
        if (count := len(token.findall(mask_c_text("".join(fragments)))))
    }
    # Internal headers inlined into the expansion carry their own declarations
    # of the symbol; the foreign proof covers the .c's own occurrences, so scope
    # the totals and declaration check to the .c-attributed expansion lines.
    unit = "".join("".join(fragments) for _, fragments in sorted(lines.items()))
    if active_counts != expected_counts or len(token.findall(mask_c_text(unit))) != len(
        matches
    ):
        raise ValueError(f"{source}: preprocessing changed the active occurrence set")
    visible = [
        record for record in declaration_records(unit) if spelling in record.names
    ]
    if len(visible) != 1 or not visible[0].statement.lstrip().startswith("extern "):
        raise ValueError(f"{source}: preprocessed declaration is not unique external")
    callsites = []
    for member, group in calls.items():
        active_lines = []
        for match in group:
            number = text.count("\n", 0, match.start()) + 1
            active = "".join(lines[number])
            if match.start() in pointer_arguments:
                # The macro substitutes the pointer argument into its body,
                # so the rewritten argument-list line cannot be compared
                # token for token. Require the attributed expansion to invoke
                # the symbol through the pointer instead.
                if not re.search(
                    re.escape(spelling) + r"[ \t]*\)[ \t]*\(",
                    mask_c_text(active),
                ):
                    raise ValueError(
                        f"{source}: configured expansion does not call the pointer argument"
                    )
                active_lines.append(number)
                continue
            line_start = text.rfind("\n", 0, match.start()) + 1
            original = text[line_start:].split("\n", 1)[0]
            act_tokens = c_preprocessing_tokens(active)
            orig_tokens = c_preprocessing_tokens(original)
            # Preprocessing expands call-argument macros, so the argument list
            # may legitimately differ. Require the statement context through the
            # call spelling to be preserved rather than the full line.
            act_head = (
                act_tokens[: act_tokens.index(spelling) + 1]
                if spelling in act_tokens
                else act_tokens
            )
            orig_head = (
                orig_tokens[: orig_tokens.index(spelling) + 1]
                if spelling in orig_tokens
                else orig_tokens
            )
            if act_head != orig_head:
                raise ValueError(
                    f"{source}: configured expansion changed the direct call"
                )
            active_lines.append(number)
        identity = FunctionId(manifest.id, member)
        sites = _confirmed_sites(
            facts, identity, supplier, address, source, len(active_lines)
        )
        callsites.append(
            (identity.value, tuple(sorted(active_lines)), tuple(sorted(sites)))
        )
    # Rename the symbol in comment prose as well as code: the masked-text scan
    # above only sees code tokens, so collect whole-word occurrences inside
    # comments and fold their spans into the replacement set.
    comment_spans = [
        (lexeme.start() + found.start(), lexeme.start() + found.end())
        for lexeme in iter_c_lexemes(text)
        if lexeme.group().startswith(("/*", "//"))
        for found in token.finditer(lexeme.group())
    ]
    return ForeignOccurrences(
        source,
        proof.sha256,
        tuple(sorted([match.span() for match in matches] + comment_spans)),
        tuple(FunctionId(manifest.id, row.address).value for row in records),
        tuple(sorted(callsites)),
    )


def rewrite_occurrences(
    content: bytes, plan: ForeignOccurrences, old: str, new: str
) -> bytes:
    if hashlib.sha256(content).hexdigest() != plan.sha256:
        raise ValueError(f"{plan.source}: foreign occurrence offsets are stale")
    text = content.decode("utf-8")
    end = len(text)
    for first, last in reversed(plan.spans):
        if not 0 <= first < last <= end or text[first:last] != old:
            raise ValueError(f"{plan.source}: invalid foreign occurrence span")
        text = text[:first] + new + text[last:]
        end = first
    return text.encode("utf-8")
