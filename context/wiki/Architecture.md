[[English|Architecture]] | [[Русский|Architecture-RU]]

# Architecture

Current system structure. Accepted decisions and constraints are recorded in
[[Engineering Decisions|Engineering-Decisions]]; plans belong in [[Research]].

- [[Event Pool|Event-Pool]] — execution of explicit task steps.
- [[HTTP Pipeline|HTTP-Pipeline]] — client connection processing.

Accepted next integration: [[ADR-0014 — Asynchronous File I/O in the Event Pool|ADR-0014-Asynchronous-File-IO-Event-Pool]].
This is a decision, not a description of working file I/O.

## Earlier material (Russian; translation pending)

- [[Core architecture: original description|kernel]] — a historical document;
  its memory and parser descriptions are not the current contract.
- [[Single-Pass Streaming Core: migration plan|Next Architecture Stage — Single-Pass Streaming Core]]
  — the original plan, not a claim that all listed tasks have been implemented.
