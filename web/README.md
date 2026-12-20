# Publish decompilation progress

Set **Settings → Pages → Source** to **GitHub Actions**. Push to `main` or select
**Actions → Publish decompilation progress → Run workflow** on `main`.
The workflow builds the site, fast-forwards `gh-pages` with the verified files,
then deploys the same artifact. Only the publish job can write repository contents.
The deployment job uses the `github-pages` environment. Other branches cannot deploy.

## Build from a clean checkout

Use Linux, Docker with BuildKit, Git and Node.js 22 or later. Run from the repository root with
`out/pages/site` absent:

```sh
git submodule update --init --recursive -- web/site
node web/pages.mjs build
python3 -m http.server 8000 --directory out/pages/site
```

Open `http://localhost:8000`. The Node stage installs locked dependencies, lints,
type-checks and builds the pinned Vue site. The Python stage uses `uv.lock` and
runs `bin/harness pages build` via JSON stdin with networking disabled. The verifier
checks both catalogs, target inventory, allowed files, and asset links under
`/bof3-decompilation/`. Hash routes such as `#/api` and `#/target?id=exe/logo`
work without server rewrites.

The [frontend repository](https://github.com/loopyd/bof3-decomp-web) owns Vue,
SCSS, the binary viewer, Rust IPC and the [private development setup](site/README.md).
Push its tested revision before committing the `web/site` pointer in this repository.
The public browser fetches only static files; it requires no development backend.

## Refresh the public input

After committing changes to `config`, `include`, `src`, `tools/python/harness`,
`tools/rust`, `pyproject.toml` or `uv.lock`, refresh the export before pushing.
Use a trusted local checkout with the repository Python environment, Rizin,
PsyQo, Rust, original media in `out/extracted/` and prepared target binaries.
The export rebuilds the index from the committed revision in a temporary worktree.
It excludes header bytes and decoded text previews. Review the export before
replacing the tracked file. The output path must be new.

```sh
printf '%s\n' '[{"pages":{"command":"export","revision":"HEAD","output":"out/public-status.json.gz"}}]' | bin/harness
gzip -dc out/public-status.json.gz | jq '.snapshot | {revision, counts}'
mv out/public-status.json.gz web/public-status.json.gz
git add -- web/public-status.json.gz
git commit -m 'Refresh public progress data'
```

CI checks the source tree fingerprint, then sets the deployed revision to the
publishing commit. Website-only commits reuse the export. If inputs are stale,
refresh them rather than relabeling an old snapshot. A failed build leaves the
branch and live site untouched. If deployment fails after publication, rerun on
the current `main` revision. To roll back, revert the source change and restore
or regenerate its matching export. Never force-push the public branch.

The dashboard counts indexed functions within each target. Completed maps to
`exact`; partial maps to `partial`; unlifted includes `unlifted` and `invalid`.
Invalid entries receive no progress credit and have a separate disclosure. These
counts describe indexed declarations, not byte coverage, a fresh native build,
or runtime acceptance. A target without indexed functions has no completion
percentage.

Each target also has a symbol naming bar. Its denominator is rows in the reverse
index's `symbols` table, including function and data symbols once per target and
address. The index excludes aliases. Raw names match
`harness.naming.debt.classify_raw_symbol`, which recognizes address-based `func_`
and `D_` spellings. Named means all other indexed spellings, not proven semantic
correctness or complete symbol discovery. Targets without indexed symbols show
no symbol percentage. Snapshot schema `bof3.decomp-status/v3` includes named, raw,
and total symbol counts for each target and overall, plus original-byte partitions.

Each card also has a responsive binary diagram with an HTML color legend.
Hover to inspect a span, click or tap to retain it, or use arrow keys with the
canvas focused. See [target binary diagrams](../docs/agents/target-binary-diagrams.md)
for categories, coordinate rules, keyboard controls and classification limits.

Only HTML, CSS, JavaScript, the logo, status JSON, and `.nojekyll` reach the public
branch. The original logo comes from
`third_party/references/bof3-data-doc/src/DocAssets/Breathlogo.webp`. Breath of Fire
III and its logo belong to Capcom. The page uses local system fonts and has no
runtime font or script dependencies.

Tap an EMI family heading, or focus it and press Enter or Space, to collapse or
expand its cards. Families start expanded and keep their selected state when you
change filters or tabs until the page reloads.
