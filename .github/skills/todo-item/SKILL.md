---
name: todo-item
description: Implement selected checklist items from docs/Todos.md (one item, several items, a section or a whole phase), verify each, and record a concise completion note per item in the checklist.
---

# Implement dwm TODO items

Use this skill when asked to implement one or more items from `docs/Todos.md`, or the next item when the order is clear.

## Workflow

1. Read the selected items, their surrounding section, and any prerequisites in `docs/Todos.md`. Inspect the relevant sources and `.github/copilot-instructions.md` for conventions.
2. Keep the task limited to the selected items, including nested sub-bullets. Work in checklist (or dependency) order. Each item is verified and checked off on its own; a blocked item never lets another be checked off.
3. If an item is ambiguous or depends on an unresolved decision, ask the user (`ask_user`) before deciding.
4. Edit only files inside `my-configs/` (the submodules are read-only references). `docs/Todos.md` is the one exception: update it only for the checklist steps below. Follow the repository's build layout; the finalized trees have no patch toggles, so port code by hand when needed.
5. Update directly affected documentation (`.github/copilot-instructions.md`, comments in config files) only when behavior, commands or architecture change.
6. Verify with the smallest relevant checks. There is no test suite, so build the touched component (for example `make -C my-configs/dwm-flexipatch clean all`, `make -C my-configs/dwmblocks-async clean all`, `make -C my-configs/c clean all`) and run the smoke checks that apply (`my-configs/c/build/sb cpu`, a nested session via `my-configs/dwm.sh`). Report checks that could not be run, such as ones needing a live session.
7. Only after implementation and verification succeed, update that item in `docs/Todos.md`:
   - Change `[ ]` to `[x]`, keep the item text unchanged, ending it with a period if missing.
   - Add an indented sub-bullet `  - done: ...` after any nested bullets (two-space indent, lowercase, one factual sentence fragment, no trailing whitespace). Never append it to the item line.
   - Do not claim unverified behavior.
8. Review the full diff to confirm each note matches the implementation and no unselected item was checked.

If an item is partial, blocked or fails verification, leave it unchecked, add no `done:` note, and summarize the blocker in the response.

## Example

```markdown
- [x] Alt-Tab includes hidden windows without unhiding them.
  - done: Hidden clients are listed after shown ones and stay hidden until Super+h; dwm builds cleanly.
```
