[[English|Engineering-Decisions]] | [[Русский|Engineering-Decisions-RU]]

# Engineering Decisions

Architecture Decision Records (ADRs) document accepted decisions, rationale
and constraints. Their numbering continues the sequence in the repository's
`doc/adr/` directory.

- [[ADR-0010 — Cooperative Event Pool|ADR-0010-Cooperative-Event-Pool]]:
  the existing cooperative mechanism, documented retrospectively.
- [[ADR-0011 — Deadline & Timers|ADR-0011-Deadline-and-Timers]]:
  accepted for implementation; timestamps alone do not implement a timeout.

- [[ADR-0012 — Native Asynchronous I/O|ADR-0012-Native-Asynchronous-IO]]: accepted; C23 and Linux UAPI, independent of Python.

- [[ADR-0014 — Asynchronous File I/O in the Event Pool|ADR-0014-Asynchronous-File-IO-Event-Pool]]: accepted; child I/O tasks, CTX and demand-driven reading; integration is not implemented yet.

Earlier ADRs 0001–0009 are in `doc/adr/` in the main repository (Russian).
Verification methodology (Russian; translation pending):
[[Model, Proof, Conformance|Rigorous Engineering Methodology — Model, Proof, Conformance]].

[[Architecture]] · [[Research]]

## Bilingual documentation

Update both language versions of a decision in the same Wiki commit.
If a translation falls behind, mark it explicitly at the top of that page
and link to the current version.
