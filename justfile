root := justfile_directory()
python_env := env_var_or_default("VIRTUAL_ENV", root + "/.venv")
python := python_env + "/bin/python"
pythonpath := root + "/tools/python"

default: help

help:
    @just --list

[private]
venv:
    @if [ -n "${VIRTUAL_ENV:-}" ]; then test -x "{{ python }}"; \
    elif [ ! -x "{{ python }}" ]; then UV_CACHE_DIR="{{ root }}/.uv-cache" uv sync --extra dev --frozen; fi

# Initialize retained dependencies, user-authorized media, and local toolchains.
setup *args: venv
    @PYTHONPATH={{ pythonpath }} {{ python }} -m harness.commands.setup {{ args }}

maintenance *args:
    @{{ root }}/bin/harness database maintenance {{ args }}

doctor: venv
    @PYTHONPATH={{ pythonpath }} {{ python }} -m harness.commands.doctor

# Restore reviewed executable payloads and EMI images without running setup.
binaries: venv
    @PYTHONPATH={{ pythonpath }} {{ python }} -m harness.commands.binaries

build:
    @{{ root }}/bin/harness build all
    @PYTHONPATH={{ pythonpath }} {{ python }} -m harness.commands.compile_commands

# Run shared gates per lift or batch. Harness units use `check-all` or `check-unit`.
check: venv
    @PYTHONPATH={{ pythonpath }} {{ python }} -m ruff check tools/python
    @just check-text
    @just check-audio
    @just check-textures
    @{{ root }}/bin/harness source symbols check
    @PYTHONPATH={{ pythonpath }} {{ python }} -m harness.commands.validate_sources

# Early gate for lifts, names, maps and layouts.
check-source: venv
    @PYTHONPATH={{ pythonpath }} {{ python }} -m ruff check tools/python
    @{{ root }}/bin/harness source symbols check
    @PYTHONPATH={{ pythonpath }} {{ python }} -m harness.commands.validate_sources

[private]
check-media component: venv
    @rustup run 1.98.1 cargo fmt --all --manifest-path tools/rust/bof3-{{ component }}/Cargo.toml -- --check
    @rustup run 1.98.1 cargo clippy --offline --locked --release --workspace --all-targets --all-features --manifest-path tools/rust/bof3-{{ component }}/Cargo.toml --target-dir build/tools/rust/bof3-{{ component }} -- -D warnings
    @rustup run 1.98.1 cargo test --offline --locked --release --workspace --all-features --manifest-path tools/rust/bof3-{{ component }}/Cargo.toml --target-dir build/tools/rust/bof3-{{ component }}
    @rustup run 1.98.1 cargo doc --offline --locked --release --workspace --no-deps --manifest-path tools/rust/bof3-{{ component }}/Cargo.toml --target-dir build/tools/rust/bof3-{{ component }}
    @sh tools/rust/bof3-{{ component }}/crates/bof3-{{ component }}-capi/tests/check.sh build/tools/rust/bof3-{{ component }}/release

check-text: venv
    @printf '%s\n' '[{"text build":{}}]' | {{ root }}/bin/harness
    @printf '%s\n' '[{"text windows":{}}]' | env -u PSX_BOF3_TEXT {{ root }}/bin/harness
    @printf '%s\n' '[{"text build-index":{}}]' | env -u PSX_BOF3_TEXT {{ root }}/bin/harness
    @just check-media text
    @printf '%s\n' '[{"text build-index":{"arguments":["--check"]}}]' | env -u PSX_BOF3_TEXT {{ root }}/bin/harness
    @printf '%s\n' '[{"text verify":{}}]' | env -u PSX_BOF3_TEXT {{ root }}/bin/harness
    @printf '%s\n' '[{"text search":{"arguments":["--verify-entries"]}}]' | env -u PSX_BOF3_TEXT {{ root }}/bin/harness
    @env -u PSX_BOF3_TEXT PYTHONPATH={{ pythonpath }} {{ python }} -m pytest -q -p no:cacheprovider tools/python/tests/text

check-audio: venv
    @printf '%s\n' '[{"audio build":{}}]' | {{ root }}/bin/harness
    @just check-media audio
    @printf '%s\n' '[{"doctor":{"component":"audio"}}]' | {{ root }}/bin/harness

check-textures: venv
    @printf '%s\n' '[{"textures build":{}}]' | {{ root }}/bin/harness
    @just check-media textures
    @printf '%s\n' '[{"textures categories":{}}]' | {{ root }}/bin/harness

# Full gate: every pytest unit plus the shared scoped gate.
check-all: check
    @PYTHONDONTWRITEBYTECODE=1 PYTHONPATH={{ pythonpath }} {{ python }} -m pytest -q -p no:cacheprovider tools/python/tests

# Unit-scoped gate: run one module's tests plus the shared gates.
# Usage: just check-unit naming   (or any path/pattern under tools/python/tests)
check-unit unit:
    @PYTHONDONTWRITEBYTECODE=1 PYTHONPATH={{ pythonpath }} {{ python }} -m pytest -q -p no:cacheprovider tools/python/tests/{{ unit }}
    @just check

format: venv
    @PYTHONPATH={{ pythonpath }} {{ python }} -m ruff format tools/python
    @find src include -type f \( -name '*.c' -o -name '*.h' \) -print0 | xargs -0 -r clang-format -i

index: venv
    @{{ root }}/bin/harness analysis index

clean:
    @{{ root }}/bin/harness build clean
