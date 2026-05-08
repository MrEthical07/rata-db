# RATA DB Architecture Summary

## System Architecture
RATA DB follows a layered design:

```text
Application Layer
        ↓
Public Database API
        ↓
Query Engine
        ↓
Storage Engine
        ↓
Disk Manager
```

Each layer has a focused responsibility and communicates through stable interfaces.

## Storage Engine
The `StorageEngine` coordinates collection lifecycle, document persistence, schema checks, index registration, and version history integration. It is responsible for document-level CRUD semantics while delegating raw file I/O to `DiskManager`.

## Slotted Pages
Collection files store records in fixed-size pages (4096 bytes). Each page uses a slotted layout:
- page header
- slot directory
- free space
- serialized records

This enables variable-length record placement and stable record lookup by `(pageId, slotId)`.

## Serialization
Documents are serialized into a deterministic binary format:
- record size prefix
- document metadata (document id, version, timestamps, deletion flag)
- sorted field list with typed values

Deserializer validation rejects malformed payloads (size mismatch, unknown types, trailing bytes).

## Query Engine
`QueryEngine` evaluates filter conditions over scanned documents and produces:
- result sets (`find`)
- execution diagnostics (`explain`) including scanned pages/records and index-usage indication

## Schema System
`SchemaManager` supports:
- `FLEXIBLE` mode (no enforcement)
- `STRICT` mode (required fields, known fields, type checks)
- `HYBRID` mode (required/type checks with extra-field allowance)

Schemas are persisted via metadata and restored on database startup.

## Versioning
`VersionManager` stores append-only document history per collection in `.rhist` files. Updates create new versions while preserving historical versions for retrieval through `getVersions` and `getVersion`.

## Metadata System
`MetadataManager` persists registry state in `data/metadata/`:
- `collections.meta`
- `schemas.meta`
- `indexes.meta`

Startup restoration rebuilds in-memory collection, schema, and index registries, enabling restart-safe operation.
