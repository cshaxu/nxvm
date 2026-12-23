# Windows test fixture races

Owner-approved priority from two T608 follow-ups. Eliminate false link
reports caused by unrelated directory changes. Maintain rejection of
links, junctions and unknown reparse points on selected paths, including
ancestors and recursive targets. Preserve the all-target preflight.
Publish complete descendant identifiers before signaling readiness.
Retain timeout, direct exit and supervisor termination coverage.
Keep parallel execution and existing deadlines. No App changes.
