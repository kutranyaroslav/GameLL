# Examine screen

Inventory: select an item, press Enter, choose **Examine**. Escape or Return
(the on-screen button) returns to the inventory without using/removing the item.

The shared `State_Examine` has two layouts:

- Items: icon from `ItemDef::m_icon`, name, category and description. Q/E rotate
  the 2D image; Up/Down zoom; R resets it. The same controls are clickable.
- Documents: title and paginated text only. No image, category or image controls.
  Left/Right or the page buttons turn pages; Enter advances; Escape returns.

`StateManager::ExamineItem(itemId)` and `StateManager::ReadNote(textId)` queue
opening until input dispatch has finished. They remember the originating state.
The game stays paused while the viewer is open. Closing removes the viewer so
it cannot remain underneath a transparent inventory screen.

## Text documents

`InteractionType::ReadNote` is 4 and `Component::Interactable` is 10. For an
entity that already has the required Position, State and Interactable components:

```text
Component 10 4 maintenance_record
```

Create `Assets/Notes/maintenance_record.txt` as UTF-8. Its first line is the title;
all remaining lines are the body (blank lines are preserved):

```text
MAINTENANCE RECORD

The east corridor has been sealed.
Do not open the bunker door until backup power is restored.
```

Successful reads add the text ID to the existing in-memory `m_readNotes` list
once. In Field Terminal's Notes page, Up/Down scroll and Enter reopens the first
visible record. This does not add disk persistence for the notes archive.

`InteractionType::Examine` (6) can reference an item string ID, or fall back to
an `Assets/Notes/<textId>.txt` document. For example:

```text
Component 10 6 AidKit
```

For already available text, use `State_Examine::ShowText(title, body, returnState)`
after opening the state. It selects the text-only layout.

## Item descriptions

The existing optional quoted description in `nav/Items.cfg` supplies the text:

```text
AidKit "First aid kit" AidKit 3 Consumable 0 1 "A sealed emergency medical kit."
```

Missing descriptions and missing images have visible fallbacks. No new artwork
or changes to the existing item/map files are required.

The interface uses `GUI_Manager`, `GUI_Interface`, `GUI_Label`, and a registered
`GUI_ItemPreview` element. Colors and reference layout coordinates are in
`State_Examine.cpp`; the image remains a 2D texture, not a 3D model.
