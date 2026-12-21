---
name: write-spec
description: Turn a feature request or bug report into a written spec in specs/ before any code is planned or written. Use at the start of anything bigger than a one-file fix. Skip for a typo, a one-line fix, or work that already has an approved spec.
---

Write the spec. Do not write code, and do not design the implementation.

1. Pick the next free number and create `specs/NNN-short-slug/spec.md` from
   `specs/TEMPLATE.md`.
2. Fill every section. The **Problem** section describes the situation, not the
   fix — if it names a class or a file, rewrite it.
3. **Acceptance criteria** are the heart of the document. Each one must be
   checkable by running the game or the tests, not by reading the diff. "Footsteps
   on a wooden floor play the wooden footstep sound" is a criterion; "GetMaterialSound
   returns the declared name" is an implementation detail.
4. Read the code enough to know whether the behaviour already exists, partly
   exists, or conflicts with something. Say so in the spec.
5. Put anything you had to assume under **Open questions** instead of deciding it.
   A spec with three open questions is more useful than one with three guesses.
6. Keep it to one page. If it does not fit, it is more than one spec.

Stop after writing the spec and ask for it to be reviewed. Do not continue into
planning or implementation in the same turn: the point of the spec is that a
person reads it before work starts.
