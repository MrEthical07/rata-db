# RATA DB Demo Guide

## Build Instructions
From the `RATA-DB/` directory:

```bash
cmake -S . -B build
cmake --build build --clean-first
```

## Demo Execution
Run:

```bash
./build/rata_demo
```

On Windows:

```powershell
.\build\rata_demo.exe
```

The demo uses `../data/demo_run` as a deterministic runtime directory and recreates it on each run.

## Feature Walkthrough
The demo prints and validates these steps:
1. Collection creation (`users`, `logs`)
2. STRICT schema setup for `users`
3. User document insertion
4. Query execution (`active == true`)
5. Explain diagnostics before and after index registration
6. Document update and version history retrieval
7. Restart/reopen persistence validation
8. Metadata restoration (collections, indexes, schema behavior)

## Example Output (Abbreviated)
```text
RATA DB Final Integration Demo
Step 1 - Collection creation
Step 2 - Schema setup
Step 3 - Document insertion
Step 4 - Queries
Step 5 - Explain diagnostics
Step 6 - Updates + version history
Step 7 - Restart persistence
Step 8 - Metadata restoration
Demo completed successfully.
```

## Expected Behavior
- Demo exits with status `0`.
- Inserted/updated documents remain retrievable after reopen.
- Version history remains available after reopen.
- Metadata registries restore automatically on startup.
- Invalid inserts violating schema are rejected after restart.
