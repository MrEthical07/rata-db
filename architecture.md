# RATA DB Architecture Documentation

# 1. Introduction

RATA DB is a modular embedded NoSQL document database engine implemented in C++.

The system is designed to simulate the internal working principles of modern database engines while maintaining manageable implementation complexity suitable for academic development.

Unlike simple file-based CRUD applications, RATA DB implements:
- page-based storage
- binary serialization
- indexing
- metadata management
- schema enforcement
- version-controlled persistence

The database exposes a clean API layer while internally managing storage through dedicated subsystems.

---

# 2. Objectives

The primary objectives of RATA DB are:

- implement a modular NoSQL database engine
- demonstrate database storage internals
- provide efficient document persistence
- implement indexed querying
- support schema flexibility
- maintain document version history
- provide extensible architecture for future expansion

---

# 3. Design Philosophy

The system is designed around the following principles:

## Modular Design
Each subsystem handles a specific responsibility independently.

---

## Storage Engine Orientation
The focus is on implementing actual database storage concepts instead of plain file handling.

---

## Extensibility
Subsystems are designed for future enhancements such as:
- concurrency
- networking
- advanced indexing
- query optimization

---

## Educational Transparency
Internal operations remain understandable and demonstrable for academic purposes.

---

# 4. System Architecture

# High-Level Architecture

```text
Application Layer
        ↓
RATA Public API
        ↓
Query & Execution Engine
        ↓
Storage Engine
        ↓
Disk Manager
```

---

# 5. Architectural Layers

# 5.1 Application Layer

The application layer represents external programs using RATA DB.

Applications interact with the database through the public API.

Example responsibilities:
- invoking CRUD operations
- executing queries
- displaying results

The application layer does not directly interact with storage files.

---

# 5.2 Public API Layer

The API layer acts as the primary entry point into the database engine.

Responsibilities:
- collection operations
- CRUD operations
- query submission
- schema configuration
- index management

The API layer coordinates internal subsystems while hiding storage implementation details.

---

# 5.3 Query & Execution Engine

The query engine processes logical database operations.

Responsibilities:
- filter evaluation
- condition processing
- query execution planning
- indexed query handling
- sequential scan execution

Supported operators:
- equality
- inequality
- greater than
- less than
- logical AND
- logical OR

---

# 5.4 Storage Engine

The storage engine is the core subsystem responsible for persistent storage management.

Responsibilities:
- page allocation
- slotted page management
- record insertion
- record updates
- free space tracking
- record deletion

The storage engine operates using fixed-size binary pages.

---

# 5.5 Disk Manager

The disk manager performs low-level filesystem interaction.

Responsibilities:
- binary file reads
- binary file writes
- page retrieval
- page persistence
- file initialization

This layer abstracts raw disk access from higher-level storage logic.

---

# 6. Core Modules

# 6.1 Document Model Module

## Purpose

Represents flexible document-oriented data.

---

## Features

### Dynamic Typed Values

Supported types:
- integer
- double
- boolean
- string

Implemented using:
```cpp
std::variant
```

---

### Flexible Document Structure

Documents are internally represented as:
```cpp
unordered_map<string, Value>
```

---

### Document Metadata

Each document stores:
- document ID
- version number
- deletion status
- timestamps

---

### Serialization Support

Supports:
- binary serialization
- deserialization

---

# 6.2 Query Engine Module

## Purpose

Processes logical queries and filtering operations.

---

## Features

### Query Builder Interface

Supports programmatic query construction.

---

### Sequential Scan Execution

Fallback query execution method.

---

### Indexed Query Execution

Uses indexes when available.

---

### Query Statistics

Provides:
- scanned records
- index usage
- execution metrics

---

# 6.3 Storage Engine Module

## Purpose

Manages physical storage structures.

---

## Features

### Fixed-Size Pages

The database uses fixed-size binary pages.

Example:
```text
4096 bytes
```

---

### Slotted Page Architecture

Page layout:

```text
--------------------------------
| Page Header                 |
| Slot Directory              |
| Free Space                  |
| Serialized Records          |
--------------------------------
```

---

### Record Allocation

Handles:
- free space detection
- slot assignment
- page insertion

---

### Append-Oriented Updates

Updates generate new document versions instead of modifying records in-place.

Advantages:
- simpler versioning
- easier recovery
- historical tracking

---

### Soft Deletion

Deleted records remain recoverable using tombstone markers.

---

# 6.4 Disk Manager Module

## Purpose

Handles low-level persistent storage operations.

---

## Features

### Binary Page Access

Supports:
- page reads
- page writes

---

### File Initialization

Creates:
- collection files
- metadata files
- index files

---

### Metadata Loading

Loads database metadata during startup.

---

# 6.5 Index Manager Module

## Purpose

Provides efficient record lookup.

---

## Features

### Hash-Based Indexing

Initial implementation uses hash indexes.

Structure:
```text
key → page_id + slot_id
```

---

### Secondary Indexes

Supports indexing on non-primary fields.

---

### Persistent Index Files

Indexes stored separately on disk.

Example:
```text
users_email.ridx
```

---

### Automatic Index Updates

Indexes are updated during:
- insert operations
- update operations
- delete operations

---

# 6.6 Schema Manager Module

## Purpose

Handles schema validation and enforcement.

---

## Features

### Flexible Mode

Allows arbitrary document structure.

---

### Strict Mode

Requires:
- mandatory fields
- valid types

---

### Hybrid Mode

Supports:
- required fields
- optional additional fields

---

### Type Validation

Ensures data consistency across documents.

---

# 6.7 Version Manager Module

## Purpose

Maintains historical document versions.

---

## Features

### Version Tracking

Each update creates a new document version.

---

### Historical Retrieval

Allows retrieval of previous document states.

---

### Change History

Maintains update history for documents.

---

### Soft Recovery Support

Deleted documents can be restored.

---

# 6.8 Metadata Manager Module

## Purpose

Tracks database-wide metadata.

---

## Features

### Collection Registry

Tracks existing collections.

---

### Index Registry

Tracks indexes and indexed fields.

---

### Schema Registry

Stores collection schemas and modes.

---

### Page Metadata

Tracks:
- page count
- free space information

---

# 7. Storage Architecture

# 7.1 Database Directory Structure

```text
data/
    users.rcol
    users_meta.rmeta
    users_email.ridx
```

---

# 7.2 Collection File Structure

Each collection file contains multiple pages.

```text
[FILE HEADER]
[PAGE 0]
[PAGE 1]
[PAGE 2]
...
```

---

# 7.3 Page Layout

```text
--------------------------------
| Page Header                 |
| Slot Directory              |
| Free Space                  |
| Serialized Records          |
--------------------------------
```

---

# 7.4 Record Layout

Each record contains:
- record size
- record ID
- version number
- field count
- serialized fields

---

# 8. Query Processing Flow

```text
Application
    ↓
Public API
    ↓
Query Engine
    ↓
Index Lookup / Sequential Scan
    ↓
Storage Engine
    ↓
Disk Manager
```

---

# 9. CRUD Operation Flow

# Insert Operation

```text
API Layer
    ↓
Schema Validation
    ↓
Serialization
    ↓
Page Allocation
    ↓
Disk Write
    ↓
Index Update
```

---

# Update Operation

```text
Query Matching
    ↓
Version Creation
    ↓
Append New Record
    ↓
Mark Old Version Outdated
    ↓
Update Indexes
```

---

# Delete Operation

```text
Query Matching
    ↓
Tombstone Marking
    ↓
Index Cleanup
```

---

# 10. Distinctive Features

# Hybrid Schema Mode

Combines:
- schema enforcement
- flexible attributes

---

# Document Versioning

Preserves historical document states.

---

# Page-Based Storage

Implements actual database page management instead of plain text persistence.

---

# Explainable Query Execution

Provides execution statistics and index usage information.

---

# 11. Advantages of the Architecture

- modular subsystem separation
- realistic storage engine design
- extensibility
- maintainability
- efficient querying
- historical data tracking
- educational clarity

---

# 12. Limitations of MVP

The initial MVP does not include:
- concurrency
- distributed storage
- transactions
- replication
- advanced query optimization
- B+ tree indexing
- networking

---

# 13. Future Scope

Potential future enhancements:
- multithreaded execution
- distributed clustering
- replication
- TCP server support
- advanced indexing
- query optimization
- caching layer
- transaction manager

---

# 14. Conclusion

RATA DB demonstrates the implementation of a modular NoSQL database engine with realistic internal storage concepts.

The project combines:
- document-oriented storage
- binary persistence
- indexing
- schema enforcement
- version control
- modular software engineering principles

to provide an educational yet technically meaningful database management system implementation.