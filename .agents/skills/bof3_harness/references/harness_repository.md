# harness.repository
Purpose: sole owner of SQLite CRUD via SQLAlchemy 2.0 ORM and Pydantic v2 schemas.

- `reverse_index.ReverseIndexRepository` (`open_path`, `create`, `from_sqlite`): metadata/target/fingerprint/function/symbol/call/xref/type/macro CRUD; bulk methods `insert_functions(rows)`, `insert_data_references(rows)`, `insert_calls(rows)`, `insert_xrefs_ignore(rows)`, `write_models(model, rows)`; queries return Pydantic `records`/schema models or dict payloads.
- `repository.schema`: canonical DDL `create_schema(connection, *, atomic=False)`, `required_schema()`, `collect_indexes(connection)`.
- `repository.validation`: `validate_structure(connection)`, `validate_index(connection, root, *, manifests=None, manifest_loader=None, targets=None)`, `validate_status_index(connection, root, *, repository=None, targets=None)`, `validate_candidate_index(path, expected_targets, *, root, layout_repository=None)`.
- `repository.status_cache`: `StatusCacheRepository(root, *, read_only=False)` receipt storage (`get_inspection`, `put_inspection`, `get`, `observation`, `put`, `close`); schema `harness.decomp-status-cache/v12`.
- `repository.rename_store`: `RenameReceiptRepository(root, *, read_only=False)` with `new_plan`, `new_receipt`, `new_records`, `record_operation`, `record_many`, `latest_plan`, `plans`, `receipts`, `latest_receipt`, `records_for`, `receipt_payload`, `plan_payload`.
- `repository.paths`: `reverse_index_path(root)`, `status_cache_path(root)`, `rename_receipts_path(root)`.
All SQLite connections/CRUD live in this package.
