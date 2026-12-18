"""Watch the planned read-only files for one native rename transaction."""

from harness.common.paths import OUT_ROOT, SOURCE_ROOT

from contextlib import closing, contextmanager
from contextvars import ContextVar
from pathlib import Path
import tempfile

from harness.common.inputs import InputBatch
from harness.common.lease import require_writer
from harness.common.observation import PathWatch

from .evidence import _LIMIT, _path

_batch = ContextVar("planned_mounts", default=None)


@contextmanager
def shared_mounts(root, overrides):
    """Hold one watched POST view until all target workers have joined."""
    require_writer(root)
    view = Path(tempfile.mkdtemp(prefix="naming-mounts-", dir=root / OUT_ROOT))
    planned = dict(overrides)
    with override_mounts(root, view, planned) as mounts:
        token = _batch.set((root, planned, tuple(mounts)))
        try:
            yield
        finally:
            _batch.reset(token)


@contextmanager
def override_mounts(root, view, overrides):
    """Expose planned siblings read-only and hold the input watches through capture."""
    if not overrides:
        yield []
        return
    active = _batch.get()
    if active is not None:
        owner, planned, mounts = active
        if root != owner or overrides != planned:
            raise ValueError("transaction mount inputs changed")
        yield mounts
        return

    groups = {}
    for name in overrides:
        path = _path(root, name)
        groups.setdefault(path.parent, []).append(path)
    parents = sorted(groups)
    if any(a != b and a.is_relative_to(b) for a in parents for b in parents):
        raise ValueError("nested preservation views are unsupported")
    with (
        tempfile.TemporaryDirectory(dir=view, prefix="sources-") as temporary,
        InputBatch(root) as batch,
        closing(PathWatch(set(), directories=set(parents))) as watch,
    ):
        command = []
        staging = Path(temporary)
        retained = view / "retained"
        retained.mkdir()
        staged_dirs = {retained, staging}
        # Only directories containing explicitly captured files need a private view.
        seed_index = 0
        remaining = _LIMIT
        for parent in parents:
            children = {path.name: path for path in parent.iterdir()}
            for path in groups[parent]:
                children.setdefault(path.name, path)
            if len(children) > 16384:
                raise ValueError("preservation directory view exceeds its entry bound")
            # A bind per file exceeds bwrap's argument limit across source directories.
            # Stage only flat source siblings, keeping their inputs watched until exit.
            if parent.is_relative_to(root / SOURCE_ROOT) and all(
                child.suffix in {".c", ".s", ".S"} for child in children.values()
            ):
                projected = staging / parent.relative_to(root)
                projected.mkdir(parents=True)
                staged_dirs.add(projected)
                for name, path in sorted(children.items()):
                    _, original = batch.read(path, max_bytes=_LIMIT, single_link=True)
                    relative = path.relative_to(root).as_posix()
                    if original is None and relative not in overrides:
                        raise ValueError(f"preservation source disappeared: {path}")
                    content = overrides.get(relative, original)
                    if content is None:
                        continue
                    remaining -= len(content)
                    if remaining < 0:
                        raise ValueError(
                            "preservation source view exceeds its byte bound"
                        )
                    with (projected / name).open("xb") as stream:
                        stream.write(content)
                command.extend(("--ro-bind", str(projected), str(parent)))
                continue
            command.extend(("--tmpfs", str(parent)))
            for name, path in sorted(children.items()):
                relative = path.relative_to(root).as_posix()
                if relative in overrides:
                    content = overrides[relative]
                    if content is None:
                        continue
                    seed = retained / f"{seed_index:04d}.bin"
                    seed_index += 1
                    seed.write_bytes(content)
                    command.extend(("--ro-bind", str(seed), str(path)))
                else:
                    if path.is_symlink():
                        raise ValueError(
                            "preservation directory view contains a symlink"
                        )
                    command.extend(("--ro-bind", str(path), str(path)))
            command.extend(("--remount-ro", str(parent)))
        watch.add_paths(set(), directories=staged_dirs)
        yield command
        watch.validate()
