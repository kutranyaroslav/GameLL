---
name: add-ecs-component
description: Add a new C_* component to the GameLL ECS. Use whenever an entity needs to carry new data. Not for changing an existing component's fields, and not for systems (see add-ecs-system).
---

A component is registered in four places. Miss one and the code compiles but the
component is never created, which looks like "my field is always zero".

1. **`GameLL/src/ECS_Types.h`** — add the name to the `Component` enum and raise
   `N_COMPONENT_TYPES` to match the new count.
2. **`GameLL/src/C_<Name>.h` / `.cpp`** — derive from `C_Base`, pass
   `Component::<Name>` to the base constructor, and implement
   `void ReadIn(std::stringstream& i_stream) override` — it is pure virtual.
   `ReadIn` parses this component's fields from one `.entity` line, positionally,
   in the order the file writes them. Initialise every member in the constructor:
   a member left unset is read as garbage, which has caused real crashes here.
3. **`GameLL/src/EntityManagerNew.cpp`** — add
   `AddComponentType<C_<Name>>(Component::<Name>);` in the constructor.
4. **`GameLL/Assets/Entities/*.entity`** — add the component's line to every
   entity that should carry it, matching the field order `ReadIn` expects, and
   update the `|Component|...|` comment line above it.

Then check whether any system should require it: a system only sees entities whose
bitmask satisfies the requirement set in that system's constructor.

Before reporting the change as done, build and run `GameLLUnitTests`, and load a
map so an entity with the new component is actually constructed from its
`.entity` file — a parsing mistake only shows up at load time.
