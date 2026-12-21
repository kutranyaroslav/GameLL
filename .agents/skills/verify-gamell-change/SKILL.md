---
name: verify-gamell-change
description: Check a GameLL change before calling it finished or opening a pull request. Use after editing engine code, and before reporting any change as done.
---

Run these in order and report the real outcome of each. If a step cannot be run,
say so explicitly instead of describing the change as verified.

1. **Build.** CLion/CMake: configure `GameLL/CMakeLists.txt` and build the
   `GameLL` and `GameLLUnitTests` targets. Visual Studio: `GameLL.sln`, x64.
2. **Unit tests.** Run `GameLLUnitTests` (or `ctest`). All tests pass, not "the
   ones related to my change".
3. **Run the game** when the change touches gameplay, rendering, input, audio or
   map loading. The executable must sit exactly one directory below `GameLL/`, or
   every asset path resolves wrongly — see AGENTS.md.
4. **Re-read the diff** against this checklist:
   - Does any new member get read before something assigns it?
   - Any `unsigned` compared against `< 0`, or a loop counter unused in its body?
   - Does the change expect data in a `.entity`, `.material`, `.sound`, `.map` or
     `nav/*.cfg` file that is not in the same commit? Does every asset it names
     actually exist in the repository?
   - Does it add a full-screen render pass or render target? Say what that costs
     per frame; this engine's frame budget goes on passes, not object count.
   - Is a new `C_*` or `S_*` registered everywhere (see add-ecs-component,
     add-ecs-system)?
   - Did an include get added only where this compiler complained? MSVC is more
     lenient than other toolchains.
5. **Keep the diff minimal.** No reformatting, renaming or tidying that the task
   did not ask for.

Report: what was built, what was run, what passed, and anything left unverified.
