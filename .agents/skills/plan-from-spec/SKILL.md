---
name: plan-from-spec
description: Turn an approved spec in specs/ into a technical plan and an ordered task list. Use after a spec is approved and before implementation starts. Not for writing the spec itself, and not for implementing.
---

Read the spec at `specs/NNN-*/spec.md`, read `AGENTS.md`, then read the code the
change touches. Write `specs/NNN-*/plan.md` with:

1. **Approach** — how the change works, in a paragraph. If there was a real
   choice between two designs, name both and say why this one.
2. **Files to change** — each file and what happens in it. Include the
   registration points: a new component or system touches `ECS_Types.h`,
   `EntityManagerNew.cpp` or `SystemManager.cpp` as well (see `add-ecs-component`,
   `add-ecs-system`).
3. **Data files** — every `.entity`, `.material`, `.sound`, `.map` or `nav/*.cfg`
   change, and the asset files that must exist for it.
4. **Tests** — which cases go in `GameLL/tests/Unit`, and what is only verifiable
   by running the game. Say both; do not pretend the second kind is covered.
5. **Risks** — frame cost in full-screen passes, system update order, the
   working-directory rule, save or map compatibility.
6. **Tasks** — an ordered list, each one small enough to build and test on its
   own, each with the acceptance criterion or test it moves forward. The first
   task should produce something that compiles and runs.

If the spec cannot be planned without deciding one of its open questions, stop
and ask. Do not resolve it in the plan.

Stop after the plan and ask for it to be reviewed.
