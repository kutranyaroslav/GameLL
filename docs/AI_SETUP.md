# Setting up Codex for this repository

A one-time setup, about 20 minutes. Everything the agent needs to know about the
project is already in this repository — the steps below just point Codex at it.

You need a ChatGPT Plus subscription. No API key, no extra billing.

**Reading this from inside the repository?** Then step 2 is already done — go to
step 3. Nothing in this file gets pasted into a chat; it is a checklist for you.
The only text you paste anywhere is the block in step 4, and it goes into the
project's instructions field.

---

## 1. Install the ChatGPT desktop app

Download from **chatgpt.com/download**, install, and sign in with your ChatGPT
account. In the sidebar, choose **Codex** — that is the coding surface.

## 2. Get these files into your clone

Everything after this depends on `AGENTS.md`, `docs/` and `.agents/skills/`
being on disk. Check:

```bash
ls AGENTS.md docs .agents/skills
```

If they are there, go to step 3.

**If they are not,** the simplest route is to merge the pull request that adds
them, then:

```bash
git checkout main
git pull
```

Or, to try them before merging, take the branch straight from the fork:

```bash
git remote add bohdan https://github.com/bpidlisnyy/GameLL.git
git fetch bohdan docs/agents-md
git checkout -b docs/agents-md bohdan/docs/agents-md
```

Merging is better once you are happy with it: on `main` the files are there for
everyone, on every branch, and you stop thinking about them.

## 3. Create a project and attach the folder

1. In Codex, create a **new project** — call it `GameLL`.
2. Open the project's menu and choose **Edit project**.
3. Choose **Add folder** and select your GameLL checkout (the folder containing
   `GameLL.sln`).
4. With that folder selected, choose **Make primary**.

The primary folder matters: new chats start there, and it is the folder Codex
scans for `AGENTS.md`, skills, and configuration. Attaching the folder is what
turns a chat into something that can read and change your code.

## 4. Paste the project instructions

In the project's instructions field, paste this exactly:

```text
This project is the GameLL engine: C++17 on SFML 2.6.1, Windows, Visual Studio 2022 and CLion.

Before doing anything, read AGENTS.md in the repository root, then docs/PROJECT_BRIEF.md
and docs/WORKING_AGREEMENT.md.

Anything bigger than a small fix starts with a spec. Use $write-spec and stop for my
review before planning or writing any code. See docs/SPEC_DRIVEN_DEVELOPMENT.md.

Always build and run GameLLUnitTests before telling me a change is done, and tell me
exactly what you built and what you ran. If you could not verify something, say so
plainly instead of describing it as working.

Keep diffs minimal: no reformatting, renaming or tidying I did not ask for. Ask me
before changing architecture, file formats, or how memory ownership works.
```

Keep it short like this on purpose. The detail lives in the repository, where
both of us can review changes to it.

## 5. Check that it worked

Start a chat in the project and ask:

```text
Which instruction files and skills did you load? Then tell me how to build this project and run its tests.
```

It should name `AGENTS.md` and the files under `.agents/skills/`, and it should
describe the Visual Studio and CMake builds and `GameLLUnitTests`. If it does
not, the folder is not attached or not primary — go back to step 3.

Type `/skills` to see the available skills, or `$` to pick one by name.

---

## Your first three tasks

Do these in order. They build trust before anything is at stake.

1. `Read AGENTS.md and docs/, then explain this project back to me: what it is, how it is built, and what you would be careful about.`
2. `Build the project and run GameLLUnitTests. Show me the output.`
3. `Map::GetTile compares unsigned parameters against < 0, which is always false, so those guards are dead. Fix it without changing behaviour, then build and run the tests.`

The third is a real fix from the known-traps list in `AGENTS.md` — small, safe,
and it shows you what a verified change looks like.

## Day to day

For a small fix, just ask for it.

For anything bigger, use the loop:

1. `$write-spec` — it writes `specs/NNN-slug/spec.md` and stops. **You read it.**
   This is the cheapest place to catch a misunderstanding.
2. `$plan-from-spec` — it writes the technical plan and an ordered task list,
   and stops. **You read it.**
3. `$implement-from-plan` — it works one task at a time, building and running
   the tests at each step.

Review the diff before committing. Commit before handing over a task, so you can
always get back with `git checkout .`.

## Reviews on pull requests

At **chatgpt.com/settings/code-review**, connect this repository and turn on
**Automatic review**. After that Codex reviews every pull request, and you can
also ask for one by commenting `@codex review`. It follows the
`## Code Review Rules` section of `AGENTS.md`, so when the same mistake appears
twice, add a rule there.

## Optional: the terminal

Useful when you are working in Visual Studio, which has no Codex extension.
In a new PowerShell window:

```powershell
powershell -ExecutionPolicy ByPass -c "irm https://chatgpt.com/codex/install.ps1 | iex"
```

Then `cd` to the repository and run `codex`. Choose **Sign in with ChatGPT**.
It reads the same `AGENTS.md` and the same skills.

In CLion, Codex is available through JetBrains AI Assistant: open AI Chat and
select Codex.

## When something is off

- **It ignores the instructions.** The folder is not primary, or the files are
  not on disk. Ask it which instruction files it loaded.
- **A skill does not appear.** Restart Codex; it picks up skill changes
  automatically but not always instantly.
- **Assets fail to load when it runs the game.** The executable must sit exactly
  one directory below `GameLL/`. See the working-directory rule in `AGENTS.md`.
- **You run out of messages.** Limits are per five-hour window and shared with
  ChatGPT. Check **chatgpt.com/codex/settings/usage** for the reset time.
