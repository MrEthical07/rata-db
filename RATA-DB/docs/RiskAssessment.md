# RATA DB Risk Assessment

Date: 2026-05-08  
Scope: Post-audit corrective state

## Corrected Risk Areas

### Update Ordering Integrity
- Previous risk: old active record could be removed before new write succeeded.
- Current status: mitigated.
- Control: update flow now writes/indexes new record first, then deletes/removes old.
- Residual risk: without WAL/transactions, multi-step failures can still leave duplicate active versions, but not active-record loss.

### Index Execution Correctness
- Previous risk: index metadata existed without actual execution usage.
- Current status: mitigated.
- Control: equality predicates now execute through persisted hash index lookups with candidate verification.
- Residual risk: equality-only support (by design for this scope).

### Explain Diagnostic Trustworthiness
- Previous risk: `usedIndex` could report true even on sequential scans.
- Current status: mitigated.
- Control: explain now reflects actual execution path and path-accurate scan metrics.

### Index File Lifecycle Drift
- Previous risk: `.ridx` files could become orphaned after collection drop.
- Current status: mitigated.
- Control: collection drop now removes in-memory index state, metadata entries, and physical index files.

### Free Space Leakage / Fragmentation
- Previous risk: deleted records never reclaimed contiguous free bytes.
- Current status: reduced.
- Control: page-level lightweight reclamation now supports:
  - tail-space reclamation
  - deleted-slot reuse when size fits
- Residual risk: no full compaction for long-lived heavy-churn datasets.

## Current Risk Profile

### Corruption Risks
- Low-Medium: Page bounds/header validation remains strong.
- Low-Medium: Index file parsing now validates magic/version/trailing bytes and rejects malformed payloads.

### Persistence Risks
- Medium: No WAL/transaction model, so multi-step operations are still best-effort atomic.
- Low: Index metadata and physical index artifact lifecycle are now synchronized.

### Query/Performance Risks
- Medium: Equality index acceleration exists, but non-equality predicates still use sequential scan fallback.
- Medium: No optimizer/planner framework (explicitly out of scope).

### Storage Efficiency Risks
- Medium: Lightweight reclamation helps, but long-term fragmentation can still accumulate without full compaction.

## Recommended Next Steps (Out of Current Scope)
1. Add optional maintenance compaction tooling for long-lived high-churn collections.
2. Add transactional/WAL guarantees if stronger atomicity is required.
3. Extend indexing beyond equality-only predicates when scope permits.
