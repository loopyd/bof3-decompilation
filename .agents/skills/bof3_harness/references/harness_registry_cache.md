# harness.registry / harness.domain.registry / harness.common.cache
Purpose: OO in-memory cache adapter and registry lookups.

## InMemoryCache[K, V] (harness.common.cache)
`InMemoryCache(name, *, maxsize=4096, ttl_seconds=None, clock=time.monotonic)`
Methods: `lookup(key, *, fingerprint=_MISSING) -> (hit, value)`, `get(key, default=None, *, fingerprint=_MISSING)`, `set(key, value, *, fingerprint=None)`, `get_or_load(key, loader, *, fingerprint=None)`, `invalidate(key) -> bool`, `invalidate_where(predicate) -> int`, `invalidate_prefix(prefix) -> int`, `clear()`, `stats() -> CacheStats`, `keys()`, `len(cache)`, `key in cache`.
Correctness: LRU eviction at maxsize, lazy TTL expiry, RLock thread safety, fingerprint mismatch drops entry before loading.
## harness.registry
`DOMAINS`, `COMMAND_CACHE = InMemoryCache(...)`, `lookup_domain(name) -> Domain|None`, `lookup_action(domain_name, action_name) -> Action|None`, `lookup_passthrough(domain_name) -> Action|None`.
## harness.domain.registry
`REGISTRY_CACHE`, `clear_registry_cache() -> None`, `registry_cache_stats() -> CacheStats`.
- `resolve_function(root, value, *, manifests=None) -> ResolvedFunction`
- `resolve_target_functions(root, functions: tuple[FunctionId,...], *, manifests=None) -> list[ResolvedFunction]`
- `resolve_target(root, value) -> ResolvedTarget`
- `lookup_target_manifest(root, value) -> TargetManifest|None`
- `payload_end_for(root, manifest) -> int`
Cache validity: file stat fingerprint over manifest, splat, map, binary (resolve_target) and claimed source/header files; source/header/map edits produce new fingerprints.
