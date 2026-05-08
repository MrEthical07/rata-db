# RATA DB

RATA DB is a modular embedded NoSQL document database engine implemented in C++.

The project focuses on implementing core database internals such as:
- page-based storage
- binary serialization
- indexing
- schema validation
- version-controlled documents
- query execution
- modular subsystem architecture

Unlike simple file-based CRUD systems, RATA DB is designed as a miniature database engine with a dedicated storage layer and internal persistence mechanisms.

---

# Project Goals

The primary objective of RATA DB is to demonstrate practical implementation of database management system concepts through a modular NoSQL engine.

The project aims to provide:
- a real storage-engine-oriented architecture
- efficient document persistence
- indexed querying
- schema flexibility
- document version history
- extensible subsystem design

---

# Key Features

## Document-Oriented Storage
RATA DB stores data as flexible key-value documents similar to modern NoSQL systems.

---

## Page-Based Binary Storage
Data is stored in fixed-size binary pages instead of plain text or JSON files.

---

## Slotted Page Architecture
Each storage page maintains:
- page metadata
- slot directory
- serialized records
- free space tracking

---

## Hash Indexing
Supports fast indexed lookup using persistent secondary indexes.

---

## Schema Modes
Collections can operate in:
- STRICT mode
- FLEXIBLE mode
- HYBRID mode

---

## Document Versioning
Every document update creates a new version while preserving historical states.

---

## Query Engine
Supports:
- filtering
- comparison operators
- logical operators
- indexed query execution

---

## Modular Architecture
The engine is divided into independent subsystems for:
- storage
- indexing
- query execution
- schema management
- metadata management

---

# Technology Stack

| Component | Technology |
|---|---|
| Language | C++17 |
| Build System | CMake |
| Data Storage | Custom Binary Format |
| Architecture Style | Modular Layered Architecture |

---

# System Architecture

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

# Project Structure

```text
RATA-DB/
│
├── src/
│   ├── api/
│   ├── document/
│   ├── query/
│   ├── storage/
│   ├── disk/
│   ├── indexing/
│   ├── schema/
│   ├── versioning/
│   ├── metadata/
│   └── utils/
│
├── include/
│
├── tests/
│
├── docs/
│
├── data/
│
├── CMakeLists.txt
│
└── README.md
```

---

# Core Modules

## Public API Layer
Provides database operations for applications.

---

## Document Model
Handles document representation and typed values.

---

## Query Engine
Processes filters and query execution.

---

## Storage Engine
Manages pages, records, and persistence.

---

## Disk Manager
Performs low-level binary file I/O.

---

## Index Manager
Maintains secondary indexes.

---

## Schema Manager
Handles schema validation and enforcement.

---

## Version Manager
Tracks document history and versions.

---

# Supported Operations

## Collection Operations
- create collection
- delete collection
- list collections

---

## Document Operations
- insert document
- update document
- delete document
- retrieve document

---

## Query Operations
- equality filters
- comparison filters
- logical conditions
- indexed queries

---

# Storage Design

Each collection is stored using:
- binary collection files
- metadata files
- index files

Example:

```text
data/
    users.rcol
    users_meta.rmeta
    users_email.ridx
```

---

# Future Scope

Future versions may include:
- command-line shell
- TCP server support
- concurrent execution
- advanced indexing
- query optimization
- distributed storage
- replication
- transactions

---

# Educational Value

RATA DB demonstrates implementation of:
- storage engines
- serialization
- indexing
- page management
- query execution
- schema enforcement
- version control systems
- modular software architecture

---

# License

This project is developed for educational and academic purposes.