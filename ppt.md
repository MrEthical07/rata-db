# Slide 1 — Title Slide

# RATA DB

### A Modular Embedded NoSQL Database Engine in C++

#### Team Members

* Member 1
* Member 2
* Member 3
* Member 4

#### Technology Stack

* C++17
* CMake
* Custom Binary Storage Engine

---

# Slide 2 — Motive & Introduction

# Motive

Traditional lightweight storage systems suffer from:

* inefficient querying
* lack of indexing
* no schema validation
* poor modularity

---

# Introduction

RATA DB is a:

* modular embedded NoSQL database engine
* document-oriented storage system
* page-based binary persistence engine

Designed to implement:

* realistic DBMS internals
* indexing
* schema management
* document versioning

---

# Slide 3 — Project Objectives

# Project Objectives

* Build a modular NoSQL database engine
* Implement realistic DBMS internals
* Support page-based binary storage
* Implement indexed querying
* Provide schema validation
* Support document versioning
* Maintain layered architecture

---

# Slide 4 — System Overview

# System Overview

## RATA DB Features

* Document-oriented storage
* Binary persistence
* Slotted pages
* Query engine
* Secondary indexing
* Schema modes
* Version tracking

---

## Distinctive Features

* Hybrid Schema Mode
* Explainable Query Execution
* Append-Based Versioning
* Layered Modular Architecture

---

# Slide 5 — High-Level Architecture

# High-Level Architecture

```text id="v1ovbx"
Application Layer
        ↓
Public API Layer
        ↓
Execution Engine Layer
        ↓
Storage Management Layer
        ↓
Disk Management Layer
```

---

## Architectural Goals

* modularity
* subsystem isolation
* maintainability
* extensibility

---

# Slide 6 — Public API Layer

# Public API Layer

## Modules

* Public API Module
* Document Model
* Query Builder

---

## Responsibilities

* CRUD operations
* Collection management
* Query submission
* Document abstraction

---

## Features

* Clean API abstraction
* Developer-friendly interface
* Type-safe document handling

---

# Slide 7 — Execution Engine Layer

# Execution Engine Layer

## Modules

* Query Engine
* Index Manager
* Schema Manager
* Version Manager
* Explain Engine

---

## Responsibilities

* Query execution
* Filter evaluation
* Schema validation
* Indexed querying
* Version tracking

---

## Supported Operators

* =
* !=
* >
* <
* > =
* <=
* AND
* OR

---

# Slide 8 — Storage Management Layer

# Storage Management Layer

## Modules

* Storage Engine
* Page Manager
* Serialization Module
* Metadata Manager

---

## Responsibilities

* Page allocation
* Record management
* Serialization
* Free space tracking
* Metadata handling

---

## Features

* Slotted pages
* Append-oriented updates
* Tombstone deletion
* Binary storage

---

# Slide 9 — Disk Management Layer

# Disk Management Layer

## Modules

* Disk Manager
* File Manager
* Page I/O System

---

## Responsibilities

* Binary file access
* Page reads/writes
* Persistent storage
* File initialization

---

## Features

* Page-level persistence
* Centralized file handling
* Low-level storage abstraction

---

# Slide 10 — Slotted Page Architecture

# Slotted Page Architecture

## Page Size

```text id="eyq78o"
4096 bytes
```

---

## Page Layout

```text id="j1by5w"
--------------------------------
| Page Header                 |
| Slot Directory              |
| Free Space                  |
| Serialized Records          |
--------------------------------
```

---

## Features

* Efficient record organization
* Free space management
* Fast record lookup
* Compact storage layout

---

# Slide 11 — Query & CRUD Workflow

# Insert Operation Flow

```text id="qldn4s"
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

# Query Execution Flow

```text id="d9h90o"
Application
    ↓
Query Builder
    ↓
Query Engine
    ↓
Index Lookup / Sequential Scan
    ↓
Storage Engine
```

---

# Update Operation Flow

```text id="tn4nmp"
Query Matching
    ↓
Version Creation
    ↓
Append New Record
    ↓
Update Indexes
```

---

# Slide 12 — Distinctive Features

# Distinctive Features

## Hybrid Schema Mode

* Required fields
* Flexible attributes
* Type validation

---

## Document Versioning

* Historical retrieval
* Rollback support
* Append-based updates

---

## Explainable Queries

* Index usage
* Execution statistics
* Query analysis

---

## Page-Based Storage

* Fixed-size pages
* Binary persistence
* Slotted page structure

---

# Slide 13 — Performance & Results

# Performance Improvements

## Indexed Querying

* Reduced page scanning
* Faster record retrieval
* Efficient lookups

---

## Binary Storage

* Compact persistence
* Faster read/write operations

---

## Slotted Pages

* Efficient space management
* Organized record placement

---

## Comparison

| Operation        | Sequential Scan | Indexed Lookup |
| ---------------- | --------------- | -------------- |
| Record Search    | Slower          | Faster         |
| Page Access      | High            | Reduced        |
| Query Efficiency | Moderate        | Improved       |

---

# Slide 14 — Team Contributions

# Team Contributions

| Member   | Responsibility           |
| -------- | ------------------------ |
| Member 1 | Public API Layer         |
| Member 2 | Execution Engine Layer   |
| Member 3 | Storage Management Layer |
| Member 4 | Disk Management Layer    |

---

## Contribution Model

* modular ownership
* layered development
* subsystem integration

---

# Slide 15 — Future Scope

# Future Scope

## Planned Enhancements

* Multithreading
* Transaction Manager
* TCP Server Support
* Advanced Indexing
* Distributed Storage
* Query Optimization
* Replication Support

---

# Current MVP Limitations

* No concurrency
* No transactions
* No networking
* No distributed architecture

---

# Slide 16 — Conclusion

# Conclusion

RATA DB demonstrates:

* modular database architecture
* realistic DBMS internals
* page-based storage
* indexed querying
* schema validation
* document version tracking

The project combines:

* storage engine concepts
* NoSQL architecture
* modular system design
* database engineering principles

into a functional educational database engine.

---

# Slide 17 — Thank You

# Thank You

## Questions & Discussion

### RATA DB

A Modular Embedded NoSQL Database Engine in C++
