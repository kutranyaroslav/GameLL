# How we work

The process both people and AI agents follow on this repository.

## Branches and pull requests

- `main` is the maintainer's branch. Nobody pushes to it directly.
- Work happens on a branch named for the change: `fix/footstep-material-sounds`,
  `feat/inventory-stacking`, `docs/agents-md`.
- One change per branch. A fix and a refactor are two branches.
- Pull requests target `kutranyaroslav/gamell:main`. Contributors open them from
  their fork.
- The pull request body says what was broken, why the fix is the right one, and
  **what was actually built and run**. "Not built, not run" is a valid and useful
  thing to write; claiming verification that did not happen is not.

## Reviews

- `@codex review` in a pull request comment gets an automated review pass, and
  reviews run automatically where that is switched on. It follows the
  `## Code Review Rules` section of `AGENTS.md` — add a rule there when the same
  mistake shows up twice.
- An automated review is a second opinion, not an approval. A person merges.

## What we expect from an agent, every time

1. **Read `AGENTS.md` first.** It carries the build commands, the
   working-directory rule, and the traps this codebase has already hit.
2. **Scope.** Do what was asked. Do not reformat, rename, or "improve" code the
   task did not name. If something else is wrong, say so and leave it alone.
3. **Verify.** Build, run the unit tests, and run the game when the change could
   affect it — then report what was actually run. Use the
   `verify-gamell-change` skill.
4. **Be honest about limits.** No access to a Windows toolchain, a missing
   dependency, a test that cannot run: say it plainly rather than describing the
   change as working.
5. **Small diffs.** Easier to review, easier to revert, easier to blame when
   something breaks three weeks later.
6. **Data and code travel together.** A change that expects a new field in an
   `.entity`, `.material` or `.cfg` file includes that file in the same commit.

## Specs come first for anything non-trivial

A new system or component, a file-format change, or a feature touching more than
two or three files starts with a one-page spec in `specs/`, approved before any
code is written. A one-line fix does not. See `docs/SPEC_DRIVEN_DEVELOPMENT.md`.
When a change has a spec, link it in the pull request body.

## What to hand to an agent, and what not to

Good: a bug with a reproduction, a self-contained feature in one system, a test
to write, a refactor confined to one file, a review pass over a diff.

Hand to a person first: anything that changes the engine's architecture, the
save format, the map file format, or the way ownership works. Decide the shape
with a person, then let an agent implement it.

## Definition of done

- Builds in both Visual Studio and CMake/CLion.
- `GameLLUnitTests` passes in full.
- The game runs and the change is visible in it, where that applies.
- The diff contains nothing the task did not call for.
- The pull request says what was verified and what was not.
