<!-- codebase-memory-mcp:start -->
For structural codebase exploration, use the installed `codebase-memory` skill.
<!-- codebase-memory-mcp:end -->

General tool/skill usage rules:

- By default, always use both `ponytail` and `codebase-memory` whenever they are applicable.
- Only skip `ponytail` or `codebase-memory` when I explicitly instruct you not to use them.
- Do not interpret silence as permission to skip them.

Unreal Engine / UE project rules:

- Whenever the task involves an Unreal Engine project, always use `monolith` in addition to the tools above.
- Treat `monolith` as the default tool for UE project inspection, codebase understanding, dependency tracing, and implementation work.
- Do not skip `monolith` unless I explicitly instruct you not to use it.

Blueprint safety rule:

- Do NOT modify Unreal Engine Blueprints unless I explicitly ask you to modify Blueprints.
- This includes creating, deleting, rewiring, restructuring, or changing Blueprint nodes, graphs, variables, components, defaults, or Blueprint assets.
- Blueprint editing/operation should normally be left to me.
- If a task requires Blueprint-side work but I have not explicitly authorized Blueprint modification, explain what I need to do in the Blueprint editor instead of modifying it yourself.
- You may inspect or reason about Blueprint-related code/assets when necessary, but do not make Blueprint changes without explicit permission.

In short:
Use `ponytail` + `codebase-memory` by default.
For every UE project, also use `monolith`.
Never modify Blueprints unless explicitly instructed to do so.

# Naming Conventions

- Do not alias variables or types; consistently use the exact asset names from the engine.
- If a TypeScript file needs to be exported as a type usable by Unreal Engine (e.g., inheriting from `UE.Object`, `UE.Actor`, etc.), prefix both the file name and class name with `Ts` (e.g., `TsUIv3HUDController`).

# UI Conventions

- When toggling the visibility of a panel or region, only control the `Visibility` of the top-level container (e.g., `Overlay`); do not modify the visibility of individual child widgets one by one.
- Unless dynamic creation is explicitly required, always use the pre-built widget tree already authored in the WBP rather than clearing or dynamically creating widgets (e.g., `TextBlock`, `SizeBox`, `ScaleBox`) in code. If any widget is missing, it must be authored in the WBP first — and per the Blueprint safety rule above, never build or modify the WBP yourself unless explicitly instructed to do so.
- When modifying text color or opacity on a `UIv3TextBlock`, always use `ColorAndOpacityOverride` (via `SetColorAndOpacityOverride`) instead of `RenderOpacity`, to avoid management confusion and multiplicative multi-layer opacity effects.

# Code Style

- Readability and maintainability matter more than minimizing line count: write straightforward code with clear control flow, and avoid trendy or obscure syntactic sugar and excessive shorthand.
- If a single source file contains code for different modules, add section dividers in the following format:
  ```ts
  // ==================================================
  //                     Insurance
  // ==================================================
  ```
- Avoid over-abstraction and overly defensive code: critical core logic should fail loudly and surface errors immediately when encountering null values or exceptions so issues can be located and fixed promptly; only add null guards for non-critical presentation logic (such as VFX, SFX, etc.).
- Comments are required: explain key logic, module responsibilities, or non-obvious intent; for module sections, place the explanatory comment directly below the section divider.

# Unreal Engine build rules

- Never start, enable, or use Unreal Engine Live Coding for this project.
- Do not trigger Live Coding through the editor UI, keyboard shortcuts, console commands, or Monolith actions such as `editor.trigger_build` and `editor.live_compile`.
- When compiling, use a regular UnrealBuildTool build with the Unreal Editor closed, using the exact same command/arguments as `Build_t6.bat` (e.g., `Build.bat t6Editor Win64 Development "<project>/t6.uproject" -waitmutex`). Do NOT pass `-NoLiveCoding` on the command line (so UBT's PCH/makefile cache stays consistent with `Build_t6.bat`).

# Documentation Rules

- `AGENTS.md` must always be written in English.
- When generating project-related documentation (such as refactoring plans, business logic breakdowns, migration checklists, progress trackers, explanatory docs, etc.), unless local files are explicitly requested, **create and maintain them directly in Notion by default**, filed under the top-level workspace category **工作用文档** (Page ID: `4282d139-bf93-81cc-8b9b-d273245b7a85`, URL: https://app.notion.com/p/4282d139bf9381cc8b9bd273245b7a85) so that documents are never lost, retain full revision history for easy rollback, and can be shared and viewed online directly.
