---
name: implement-from-plan
description: Implement an approved plan from specs/, one task at a time, verifying each. Use once a spec and plan are approved. Not for work that has no spec, and not for writing the spec or the plan.
---

Work through `specs/NNN-*/plan.md` in order, one task per turn.

For each task:

1. State which task you are on.
2. Make the smallest change that completes it. Nothing the task did not call for
   — no reformatting, no renames, no drive-by fixes. Note anything else you spot
   and move on.
3. Build and run `GameLLUnitTests`. Run the game when the task could affect it.
   Follow `verify-gamell-change`.
4. Report what you built, what you ran, and what passed. If something could not
   be verified, say which part and why.
5. Tick the acceptance criteria in `spec.md` that are now genuinely true. Do not
   tick one on the strength of reading the code.

If the plan turns out to be wrong — the code does not work the way it assumed, or
a task cannot be done as written — stop and say so. Update the plan with a person
rather than improvising a different design mid-implementation.

When every task is done: all acceptance criteria ticked, the full test suite
passing, the diff containing only what the plan called for. Set the spec's status
to `implemented` and open the pull request, with the spec linked in the body and
an honest account of what was verified.
