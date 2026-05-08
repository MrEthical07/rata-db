# RATA DB Implementation Plan

# 1. Project Overview

RATA DB is a modular embedded NoSQL database engine implemented in C++.

The system focuses on implementing realistic database internals including:
- page-based storage
- binary serialization
- slotted pages
- indexing
- schema enforcement
- document versioning
- modular architecture

The implementation strategy prioritizes:
- correctness
- subsystem isolation
- extensibility
- incremental development

---

# 2. Development Philosophy

The project will be implemented in phases.

Each phase must:
- compile successfully
- remain independently testable
- expose stable interfaces
- avoid temporary hacks

The project should evolve from:
- core data structures
→ storage layer
→ CRUD engine
→ indexing
→ advanced features

The implementation order is critical.

Incorrect implementation order will create architectural instability later.

---

# 3. Technology Stack

| Component | Technology |
|---|---|
| Language | C++17 |
| Build System | CMake |
| Testing | Custom test executables |
| Persistence | Binary Storage |
| Architecture | Modular Layered Design |

---

# 4. Development Rules

# Mandatory Rules

## Rule 1 — No Direct File Manipulation Outside Disk Layer
Only the Disk Manager may perform filesystem operations.

---

## Rule 2 — No Console Printing Inside Engine
Engine modules must return:
- results
- status objects
- exceptions

The application layer handles output.

---

## Rule 3 — Strict Module Separation
Modules must communicate through interfaces only.

---

## Rule 4 — No Premature Optimization
Focus on correctness before optimization.

---

## Rule 5 — Stable Data Structures
Core structures should not frequently change after Phase 2.

---

## Rule 6 — Avoid Feature Creep
Do not implement:
- networking
- multithreading
- transactions
- distributed storage
before MVP completion.

---

# 5. Final Target Architecture

```text
Application Layer
        ↓
Public API Layer
        ↓
Query Engine
        ↓
Storage Engine
        ↓
Disk Manager
```

---

# 6. Phase Breakdown

# PHASE 0 — Project Setup

# Goal
Establish base project structure and build system.

---

# Deliverables

## Folder Structure

```text
RATA-DB/
│
├── src/
├── include/
├── tests/
├── docs/
├── data/
├── build/
│
├── CMakeLists.txt
└── README.md
```

---

## Build System

Setup:
- CMake
- executable targets
- include paths

---

## Initial Namespaces

Example:
```cpp
namespace rata {
}
```

---

## Basic Test Executable

Verify:
- compilation
- module linking

---

# Success Criteria

- project builds successfully
- clean folder organization exists
- executable runs successfully

---

# PHASE 1 — Core Data Model

# Goal
Implement foundational document and value system.

---

# Modules

## Value System
Implement typed value representation.

Supported types:
- int
- double
- bool
- string

Using:
```cpp
std::variant
```

---

## Document Structure

Implement:
```cpp
unordered_map<string, Value>
```

---

## Metadata Structures

Implement:
- DocumentID
- VersionNumber
- Timestamp
- DeletionFlag

---

## Utility Functions

Support:
- field lookup
- field insertion
- field validation

---

# Deliverables

## Value Class

Features:
- type-safe access
- type checking

---

## Document Class

Features:
- add field
- remove field
- get field
- field existence checks

---

## Metadata Structures

Document metadata support.

---

# Success Criteria

- documents can be created
- fields can be manipulated
- values preserve type integrity

---

# PHASE 2 — Serialization System

# Goal
Implement binary serialization/deserialization.

---

# Modules

## Serializer

Converts:
- document → binary buffer

---

## Deserializer

Converts:
- binary buffer → document

---

# Binary Record Format

```text
[record_size]
[document_id]
[version]
[field_count]

[field_type]
[field_name_length]
[field_name]
[field_value]
```

---

# Supported Features

## String Serialization
## Integer Serialization
## Boolean Serialization
## Double Serialization

---

# Deliverables

## Binary Encoder
## Binary Decoder
## Validation Utilities

---

# Success Criteria

- documents serialize correctly
- deserialized documents match originals
- binary format remains stable

---

# PHASE 3 — Disk Manager

# Goal
Implement raw persistent storage layer.

---

# Modules

## File Manager
Handles:
- file creation
- file opening
- file existence checks

---

## Page I/O
Handles:
- page reads
- page writes

---

# Constants

## Page Size

```text
4096 bytes
```

---

# Deliverables

## DiskManager Class

Functions:
```cpp
readPage()
writePage()
createFile()
openFile()
```

---

## Binary Page Operations

---

# Success Criteria

- pages persist correctly
- page reads/writes remain consistent

---

# PHASE 4 — Page System

# Goal
Implement slotted page architecture.

---

# Modules

## Page Header

Tracks:
- page ID
- free space offset
- slot count

---

## Slot Directory

Tracks:
- record offsets
- record lengths

---

## Free Space Manager

Tracks remaining page capacity.

---

# Page Layout

```text
--------------------------------
| Page Header                 |
| Slot Directory              |
| Free Space                  |
| Serialized Records          |
--------------------------------
```

---

# Deliverables

## Page Class

Supports:
- insert record
- delete record
- retrieve record

---

## Slot Management

---

# Success Criteria

- records fit correctly into pages
- free space tracked correctly
- slot lookup works reliably

---

# PHASE 5 — Storage Engine

# Goal
Implement collection-level record management.

---

# Modules

## Collection Manager

Tracks:
- collection files
- metadata

---

## Record Manager

Handles:
- insertions
- retrieval
- updates
- deletions

---

## Free Page Selection

Finds pages with available space.

---

# Deliverables

## Collection File Support
## Record Insertion Logic
## Record Retrieval Logic

---

# Success Criteria

- records persist correctly
- records retrievable after restart
- pages allocated properly

---

# PHASE 6 — Public API Layer

# Goal
Expose clean database API.

---

# Modules

## Database API

Supports:
```cpp
createCollection()
dropCollection()
insert()
find()
update()
remove()
```

---

# Deliverables

## Database Class
## Collection Interface

---

# Success Criteria

- API successfully communicates with storage engine
- CRUD operations functional

---

# PHASE 7 — Query Engine

# Goal
Implement filtering and query execution.

---

# Modules

## Query Builder

Supports:
```cpp
Query()
.where("age")
.greaterThan(20)
```

---

## Condition Evaluator

Supports:
- equality
- comparisons
- logical operators

---

## Sequential Scan Executor

Scans collection pages.

---

# Deliverables

## Query Classes
## Query Executor

---

# Success Criteria

- filtering works correctly
- records returned accurately

---

# PHASE 8 — Index Manager

# Goal
Implement secondary indexing.

---

# Modules

## Hash Index

Structure:
```text
key → page_id + slot_id
```

---

## Index Persistence

Store indexes on disk.

---

## Index Updater

Updates indexes during:
- insert
- update
- delete

---

# Deliverables

## IndexManager Class
## Index File Format

---

# Success Criteria

- indexed queries faster than scans
- indexes remain consistent

---

# PHASE 9 — Schema Manager

# Goal
Implement schema validation modes.

---

# Modes

## FLEXIBLE
No schema enforcement.

---

## STRICT
Enforces:
- required fields
- fixed types

---

## HYBRID
Supports:
- required fields
- optional additional fields

---

# Deliverables

## Schema Class
## Validation Engine

---

# Success Criteria

- invalid documents rejected
- valid documents accepted correctly

---

# PHASE 10 — Version Manager

# Goal
Implement document history tracking.

---

# Features

## Append-Oriented Updates

Updates create new versions.

---

## Historical Retrieval

Retrieve older versions.

---

## Soft Deletion

Deleted documents recoverable.

---

# Deliverables

## VersionManager Class
## History Retrieval Logic

---

# Success Criteria

- document history preserved
- versions retrievable correctly

---

# PHASE 11 — Metadata Manager

# Goal
Manage database-wide metadata.

---

# Features

## Collection Registry
## Index Registry
## Schema Registry
## Page Metadata

---

# Deliverables

## Metadata Files
## Metadata Loader

---

# Success Criteria

- metadata survives restart
- collections load correctly

---

# PHASE 12 — Explain Engine

# Goal
Provide query execution analysis.

---

# Features

Return:
- index usage
- scanned pages
- scanned records
- execution time

---

# Deliverables

## ExplainReport Structure

---

# Success Criteria

- query metrics displayed correctly

---

# PHASE 13 — Testing & Validation

# Goal
Validate correctness and stability.

---

# Testing Areas

## Serialization Tests
## Page Tests
## CRUD Tests
## Query Tests
## Index Tests
## Versioning Tests

---

# Deliverables

## Test Executables
## Validation Reports

---

# Success Criteria

- stable CRUD behavior
- persistent correctness
- index consistency

---

# PHASE 14 — Final Integration

# Goal
Integrate all modules into complete MVP.

---

# Deliverables

## Demo Application

Demonstrates:
- collection creation
- document insertion
- querying
- indexing
- schema validation
- version history

---

## Final Build System

---

## Performance Demonstration

Basic benchmark comparisons:
- indexed lookup
- sequential scan

---

# Success Criteria

- full MVP operational
- all modules integrated successfully

---

# 7. Recommended Development Timeline

| Phase | Priority |
|---|---|
| Phase 0–4 | Critical Foundation |
| Phase 5–7 | Core MVP |
| Phase 8–10 | Distinctive Features |
| Phase 11–12 | Advanced Features |
| Phase 13–14 | Finalization |

---

# 8. Critical Risks

# Risk 1 — Serialization Instability
Changing binary format later can break all storage.

Mitigation:
- finalize record format early.

---

# Risk 2 — Poor Module Separation
Tight coupling will slow future development.

Mitigation:
- enforce interface boundaries.

---

# Risk 3 — Overengineering
Adding advanced DB features too early may collapse progress.

Mitigation:
- strictly follow implementation phases.

---

# Risk 4 — Page Corruption
Incorrect offset calculations can corrupt storage.

Mitigation:
- implement validation checks.

---

# 9. MVP Completion Definition

The MVP is considered complete when the system supports:

- collection creation
- document CRUD operations
- persistent storage
- page-based record management
- indexed querying
- schema validation
- version history
- explainable query execution

---

# 10. Long-Term Expansion

Possible future upgrades:
- multithreading
- transaction manager
- distributed clustering
- replication
- TCP server
- B+ tree indexes
- caching layer
- query optimizer

These are explicitly outside MVP scope.

---

# 11. Final Notes

The project must prioritize:
- correctness
- architecture quality
- subsystem isolation
- realistic database concepts

A smaller but correctly engineered database engine is significantly stronger than a larger but unstable system.