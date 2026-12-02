---
name: gasp-overlay-playbook
description: Weapons, stances and combat over Epic's Game Animation Sample (GASP) in Unreal Engine 5 without editing GASP's graphs - a post-process overlay AnimBlueprint built from C++, GASP chooser/database/motion-matching traps, editor Python scripting from commandlets, AnimBlueprint graphs from code, and fixed-step filmed tests with per-frame numbers. Use when adding a weapon or prop pose to a GASP character, when a carried pose looks stiff or the feet slide or the hips twist, when motion matching ignores a new database, when scripting UE assets in Python, or when building a test that films the game off screen.
---

# GASP Overlay Playbook

Repository: https://github.com/leviclementino1-creator/gasp-overlay-playbook

## Rules

- GASP's graphs are never edited. At most two data-only additions: a bool on its AnimBlueprint and a chooser row.
- The weapon is a post-process AnimBlueprint built from C++ (`UOverlayKitEditorLibrary::BuildOverlayAnimBlueprint`),
  put on with `UGaspOverlayLibrary::ApplyOverlay` (never `SetOverridePostProcessAnimBP(Class)` with its default).
- Never call anything done without running it. Film at a fixed step (`-benchmark -fps=30`, off screen) and read the
  per-frame numbers before the pictures. Compare against the pack's original in the same frames.
- Never guess a Blueprint variable's name (`describe_class.py`). Never edit choosers through Python properties
  (`dump_object.py`, then `import_property_text`).

## Where to look

| Question | Guide |
|---|---|
| How the pieces fit | docs/01-architecture.md |
| Stiff carry, swinging blade, fingers, second hand, hip drop, moving cycle, stance, draw/put-away | docs/02-overlay-recipe.md |
| Motion matching ignores a database, sometimes picks the wrong one, slides, no jump | docs/03-gasp-traps.md |
| A commandlet script that does nothing, can't load an asset, can't reach a property | docs/04-editor-scripting.md |
| Building an anim graph in C++, pin names, caches | docs/05-anim-graphs-from-code.md |
| Tests, films, flaky fights, comparing with the original | docs/06-testing-and-filming.md |
| Retargeted fingers, clavicles, IK bones, montages, root motion | docs/07-retargeting-and-clips.md |
| GAS on a component, hits, hit stop, shoves, creatures | docs/08-combat-notes.md |
| Build errors, Live Coding lock, hangs | docs/09-build-and-machine-traps.md |

## Commands

```powershell
& tools\run_python.ps1 -Project <.uproject> -Script <script.py>          # editor Python, no window, report printed
& tools\film.ps1 -Project <.uproject> -Map <map> -Commands "Playbook.Move 1 0 3, Playbook.Film 4 walk" -Name walk
& tools\side_by_side.ps1 -Left original.mp4 -Right overlay.mp4 -Out compare.mp4
```
