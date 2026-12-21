# Spec-driven development

The loop we use for anything bigger than a small fix. The point is that the
thinking happens in a document a person reads, before an agent writes code —
reviewing a one-page spec costs a minute, reviewing a wrong 800-line diff costs
an afternoon.

## The loop

| Step | Who | Skill | Output |
| :--- | :--- | :--- | :--- |
| 1. Spec | agent writes, person approves | `$write-spec` | `specs/NNN-slug/spec.md` |
| 2. Plan | agent writes, person approves | `$plan-from-spec` | `specs/NNN-slug/plan.md` |
| 3. Build | agent, one task at a time | `$implement-from-plan` | code, tests, a pull request |

Each step stops and waits. An agent that writes the spec, the plan and the code
in one turn has skipped the two places where a person is cheap to involve.

## When to use it

Use it for: a new system or component, anything that changes a file format, a
feature that touches more than two or three files, anything where "what should
this actually do" is not already settled.

Skip it for: a one-line fix, a crash with an obvious cause, a typo, a test to
add. Write those directly — a spec for a two-line change is theatre.

## Why the spec has no implementation in it

A spec says what is true when the work is done; a plan says how. Keeping them
apart means the spec can be reviewed by someone who has not read the code, and
the plan can be thrown away and rewritten without touching the agreed goal.

The acceptance criteria are the contract. They are written so they can be checked
by running the game or the test suite — not by reading the diff and agreeing with
it. That is what stops "it compiles" from being mistaken for "it works".

## Specs live in the repository

`specs/` is versioned alongside the code and reviewed in the same pull request.
A spec whose status is `implemented` is a record of why the code looks the way it
does — the question that is otherwise impossible to answer six months later.

Start from `specs/TEMPLATE.md`.

## Off-the-shelf alternative

GitHub's Spec Kit packages this same loop as a tool, with its own templates and
commands, and supports Codex among other agents. It would replace the three
skills above rather than complement them. I could not check its current state
from where this was written, so read its README before adopting it; the skills
here need no installation and work with a plain ChatGPT Plus subscription.
