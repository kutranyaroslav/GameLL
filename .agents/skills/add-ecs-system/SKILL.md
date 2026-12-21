---
name: add-ecs-system
description: Add a new S_* system to the GameLL ECS. Use when new behaviour must run each frame or react to entity messages. Not for adding data to entities (see add-ecs-component).
---

A system is registered in three places and must implement four pure virtuals.

1. **`GameLL/src/ECS_Types.h`** — add the name to the `System` enum.
2. **`GameLL/src/S_<Name>.h` / `.cpp`** — derive from `S_Base` and implement all
   of `Update(float)`, `HandleEvent(const EntityId&, const EntityEvent&)`,
   `Notify(const Message&)`, `LoadMaterial(const std::string&)` and
   `LoadMaterials()`. The last two are pure virtual on `S_Base`; leave them empty
   if the system has no materials.
   In the constructor, build a `Bitmask` of the components the system requires and
   push it into `m_requiredComponents`, then subscribe to the messages it needs
   via `m_systemMgr->GetMessageHandler()->Subscribe(...)`.
3. **`GameLL/src/SystemManager.cpp`** — add
   `m_systems[System::<Name>] = new S_<Name>(this);` in the constructor.

Rules that are easy to get wrong here:

- Systems talk through messages and entity events, not by calling each other.
- Update order is **not** the order in the `SystemManager` constructor: `m_systems`
  is a `std::unordered_map`, so iteration is hash order. Never rely on another
  system having already run this frame.
- `GetComponent` returns `nullptr` for an entity that lacks the component, and for
  a stale entity id. Check it before dereferencing, even when the requirement
  bitmask says the component must be there.
- Anything reached through `m_systemMgr->GetSharedContext()` can be null early in
  startup; guard it rather than chaining through it.

Before reporting the change as done, build and run `GameLLUnitTests`, and run the
game far enough that the new system's `Update` actually executes.
