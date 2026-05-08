# RATA DB Development Conventions

# 1. Purpose

This document defines the mandatory development conventions, implementation rules, architectural constraints, and coding standards for the RATA DB project.

All contributors, developers, and AI coding agents MUST follow these conventions throughout the project lifecycle.

These conventions exist to ensure:
- architectural consistency
- maintainability
- subsystem isolation
- implementation stability
- predictable code structure
- long-term extensibility

Violation of these conventions can introduce:
- tight coupling
- architectural instability
- inconsistent interfaces
- maintenance difficulties
- storage corruption risks

This document acts as the authoritative engineering rulebook for the project.

---

# 2. Mandatory Reference Files

Every implementation task MUST follow the specifications defined in:

- README.md
- architecture.md
- plan.md
- conventions.md

No implementation may contradict these documents unless explicitly approved through architectural revision.

---

# 3. Core Engineering Principles

# 3.1 Modular Architecture

Each subsystem must have a clearly isolated responsibility.

Modules must not absorb responsibilities belonging to other layers.

Example:
- DiskManager handles raw file I/O
- StorageEngine handles page management
- QueryEngine handles filtering
- API layer coordinates operations

No module should become a "god object."

---

# 3.2 Layered Design

The architecture hierarchy must remain:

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

Lower layers must never depend on higher layers.

---

# 3.3 Storage Engine Orientation

RATA DB is a storage-engine-oriented database project.

The implementation must focus on:
- page management
- binary persistence
- record allocation
- indexing
- metadata management

The system must NOT degrade into:
- plain JSON persistence
- simple text file storage
- fake database abstractions

---

# 3.4 Incremental Stability

Each completed phase must:
- compile successfully
- remain testable
- expose stable interfaces
- avoid temporary implementations

Do not build future features on unstable foundations.

---

# 3.5 Simplicity Over Cleverness

Prefer:
- readable code
- explicit logic
- maintainable structures

Avoid:
- excessive abstraction
- template overengineering
- premature optimization
- unnecessary metaprogramming

---

# 4. Namespace Rules

All code must exist within the `rata` namespace.

Example:

```cpp
namespace rata {
}
```

Subsystem namespaces:

```cpp
namespace rata::document
namespace rata::storage
namespace rata::disk
namespace rata::query
namespace rata::indexing
namespace rata::schema
namespace rata::versioning
namespace rata::metadata
```

Global namespace pollution is prohibited.

---

# 5. File Naming Conventions

# 5.1 Source Files

Use PascalCase naming.

Examples:

```text
Document.cpp
DiskManager.cpp
StorageEngine.cpp
Page.cpp
```

---

# 5.2 Header Files

Use PascalCase naming.

Examples:

```text
Document.hpp
DiskManager.hpp
StorageEngine.hpp
Page.hpp
```

---

# 5.3 Avoid Mixed Naming Styles

Do NOT use:
- snake_case filenames
- kebab-case filenames
- inconsistent capitalization

---

# 6. Class Naming Conventions

Use PascalCase for:
- classes
- structs
- enums

Examples:

```cpp
class Document
class DiskManager
class QueryEngine

enum class ValueType
```

---

# 7. Function Naming Conventions

Use camelCase for:
- methods
- functions

Examples:

```cpp
insertRecord()
writePage()
serializeDocument()
findCollection()
```

---

# 8. Variable Naming Conventions

Use camelCase for variables.

Examples:

```cpp
pageId
recordOffset
fieldCount
freeSpaceOffset
```

---

# 9. Constant Rules

Use `constexpr` for compile-time constants.

Example:

```cpp
constexpr size_t PAGE_SIZE = 4096;
```

Avoid magic numbers.

---

# 10. Header Rules

All headers must use:

```cpp
#pragma once
```

Avoid:
- unnecessary includes
- circular dependencies

Prefer forward declarations when possible.

---

# 11. Include Order Rules

Include order:

1. Corresponding header
2. Project headers
3. STL headers
4. Third-party headers

Example:

```cpp
#include "storage/Page.hpp"

#include "document/Document.hpp"

#include <vector>
#include <string>
```

---

# 12. Memory Management Rules

# Mandatory Rule

Avoid raw ownership using:
- `new`
- `delete`

Use:
- stack allocation
- `std::unique_ptr`
- RAII principles

Shared ownership should be minimized.

---

# 13. Error Handling Rules

# 13.1 Fatal Errors

Use exceptions for:
- storage corruption
- invalid file access
- unrecoverable failures

---

# 13.2 Recoverable Errors

Use:
- status objects
- return validation
- optional values

Avoid silent failures.

---

# 13.3 Forbidden Behavior

Engine modules must NEVER:
- print directly to console
- terminate application abruptly

---

# 14. Logging Rules

No logging inside engine modules during MVP development.

Only:
- tests
- demo applications

may print diagnostic information.

---

# 15. Filesystem Access Rules

# Critical Rule

ONLY the DiskManager module may:
- open files
- create files
- write files
- seek files

No other module may directly access filesystem APIs.

Violation of this rule breaks architectural separation.

---

# 16. Serialization Rules

# 16.1 Binary Stability

Once finalized, binary formats should remain stable.

Changing serialization formats later can invalidate persisted data.

---

# 16.2 Explicit Serialization

All serialization logic must be:
- explicit
- documented
- deterministic

Avoid implicit memory dumping.

---

# 16.3 Record Layout

Record layouts must be documented.

Example:

```text
[record_size]
[document_id]
[version]
[field_count]
[field_data]
```

---

# 17. Page System Rules

# 17.1 Fixed Page Size

Use:

```text
4096 bytes
```

unless architectural revision explicitly changes it.

---

# 17.2 Slotted Pages

Page layout must follow:

```text
--------------------------------
| Page Header                 |
| Slot Directory              |
| Free Space                  |
| Serialized Records          |
--------------------------------
```

---

# 17.3 Free Space Tracking

Pages must explicitly track:
- used bytes
- remaining bytes
- slot usage

---

# 18. Query Engine Rules

# 18.1 Query Responsibilities

The QueryEngine handles:
- filtering
- condition evaluation
- execution planning

The QueryEngine must NOT:
- perform raw disk operations
- directly manipulate files

---

# 18.2 Query Features

Initial MVP supports:
- equality
- inequality
- greater than
- less than
- logical AND
- logical OR

No advanced optimization initially.

---

# 19. Indexing Rules

# 19.1 MVP Index Type

Use hash-based indexing initially.

Do NOT implement:
- B+ trees
- LSM trees
- advanced structures

during MVP.

---

# 19.2 Persistent Indexes

Indexes must persist independently on disk.

---

# 20. Versioning Rules

# 20.1 Append-Oriented Updates

Updates must create:
- new versions
- historical preservation

Avoid in-place modification for versioned records.

---

# 20.2 Soft Deletion

Deleted documents should remain recoverable during MVP.

---

# 21. Testing Rules

Every phase implementation must include:
- compilation verification
- targeted tests
- validation examples

No phase is considered complete without tests.

---

# 22. Build System Rules

Use:
- CMake
- modular targets
- organized include directories

Avoid:
- hardcoded compiler-specific behavior

---

# 23. AI Agent Implementation Rules

Every AI coding agent task MUST:

- follow README.md
- follow architecture.md
- follow plan.md
- follow conventions.md

The agent must NOT:
- redesign architecture
- reorder phases
- introduce unrelated features
- modify stable modules unnecessarily

---

# 24. Mandatory Completion Report

Every implementation phase must end with a report containing:

```text
IMPLEMENTATION REPORT

1. Files Created
2. Files Modified
3. Classes Implemented
4. Public APIs Added
5. Dependencies Introduced
6. Tests Added
7. Known Limitations
8. Pending Work
9. Build Status
10. Architectural Decisions
```

This report is mandatory for all coding-agent outputs.

---

# 25. Forbidden Practices

The following are prohibited during MVP development:

- networking
- multithreading
- distributed storage
- transactions
- replication
- query optimizers
- advanced caching
- unrelated frameworks
- GUI integration

unless explicitly approved in future phases.

---

# 26. Architectural Integrity Rules

# Mandatory Rule

Completed stable modules should NOT be rewritten casually.

Refactoring must be:
- justified
- isolated
- architecture-preserving

Unnecessary rewrites increase instability risk.

---

# 27. Development Priority

Priority order:

1. Correctness
2. Stability
3. Architectural clarity
4. Maintainability
5. Performance

Premature optimization is discouraged.

---

# 28. Documentation Rules

All major classes must include:
- purpose
- responsibilities
- usage notes

Complex structures must include:
- diagrams
- layout documentation
- storage explanations

---

# 29. Code Review Checklist

Every implementation should be reviewed for:

- architecture compliance
- module isolation
- clean compilation
- memory safety
- storage correctness
- test coverage
- naming consistency
- serialization correctness

---

# 30. Final Engineering Philosophy

RATA DB is intended to be:
- educational
- modular
- technically meaningful
- architecturally clean

The project should prioritize implementing realistic database-engine concepts over superficial feature quantity.

A smaller but correctly engineered system is preferable to a larger but unstable implementation.
