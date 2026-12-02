<div align="center">

# 🗡️ GASP Overlay Playbook

**Weapons, stances and combat on top of Epic's Game Animation Sample — without touching a single GASP graph.**

A field guide, a drop-in plugin and a set of scripts, distilled from building a co-op third-person action RPG in
**Unreal Engine 5.8** with motion matching, twelve weapon classes, creatures and a lot of measuring.

[![Unreal Engine 5.8](https://img.shields.io/badge/Unreal%20Engine-5.8-313131?logo=unrealengine&logoColor=white)](https://www.unrealengine.com/)
[![GASP](https://img.shields.io/badge/Game%20Animation%20Sample-motion%20matching-0E7AFE)](https://dev.epicgames.com/documentation/en-us/unreal-engine/game-animation-sample-project-in-unreal-engine)
[![C++ & Python](https://img.shields.io/badge/C%2B%2B%20%2B%20Python-editor%20scripting-6A4C93)](#-the-plugin-gaspoverlaykit)
[![License: MIT](https://img.shields.io/badge/License-MIT-2EA44F.svg)](LICENSE)
[![Made with Claude Code](https://img.shields.io/badge/built%20with-Claude%20Code-D97757)](docs/10-working-with-an-ai-agent.md)

[**Why**](#-why-this-exists) · [**Architecture**](#-the-architecture-in-one-picture) · [**Quick start**](#-quick-start) · [**The guides**](#-the-guides) · [**Top 25 traps**](#-the-25-traps-that-cost-the-most) · [**Português**](README.pt-BR.md)

</div>

---

## 🎯 Why this exists

The [Game Animation Sample](https://dev.epicgames.com/documentation/en-us/unreal-engine/game-animation-sample-project-in-unreal-engine)
(GASP) gives you the best free locomotion in Unreal: motion matching, pose search databases, choosers, foot
placement, traversal. Then you try to put a sword in the character's hand and everything falls apart:

- you edit GASP's AnimBlueprint, and the next GASP update is a merge nightmare;
- you make one motion-matching database per weapon, and every walk, run, pivot and stop needs a new clip;
- you play the weapon's clips on GASP's slot, and the feet slide, the hips twist, the head snaps;
- a pack's beautiful idle looks broken on your character, and you can't say *why*.

This repository is what came out of solving those, one measured defect at a time. The core idea is the one
ALS, GASPALS and Epic's own animators use — **one locomotion, with the weapon as an overlay on top** — built as a
**post-process AnimBlueprint**, assembled **from C++**, so that GASP stays exactly as Epic ships it.

> **The rule that made it work:** never judge a pose from one screenshot. Film it at a fixed step, write the bones
> down every frame, put the pack's original beside it, and compare numbers. Every guide here says which number
> found which bug.

## 🧭 The architecture in one picture

```mermaid
flowchart LR
    subgraph GASP["GASP (untouched)"]
        I[Input / CharacterInputState] --> MM[Motion Matching<br/>chooser + pose search DBs]
        MM --> DS[DefaultSlot]
        DS --> FP[Foot placement / leg IK]
    end
    FP -->|finished pose| PP

    subgraph PP["Overlay = post-process AnimBlueprint (built from C++)"]
        direction TB
        U[Upper-body slot<br/>spine up, root space] --> C[(cache: Body)]
        C --> A[Carried pose<br/>+ ArmShare × body motion]
        A --> L[Layered blend<br/>from clavicle or spine]
        C --> S{CarryOff}
        L --> S
        S --> F[Fingers replaced<br/>by the carried grip]
    end
    F --> OUT((Final pose))

    CC[Combat component<br/>GAS abilities, traces, data] -. sets .-> PP
    CC -. data-only flags .-> MM
```

| Layer | Owns | Never does |
|---|---|---|
| **GASP** | legs, hips, root, camera, traversal, every walk/run/pivot/stop | gets edited; two *data-only* additions at most (a bool and a chooser row) |
| **Overlay** (post-process ABP) | the weapon pose, the grip, how much of the body's motion the arms keep | moves the capsule or decides gameplay |
| **Combat component** (C++, GAS) | attacks as data, blade traces, reactions, which overlay is on | lives in a base class (GASP's character stays the parent) |

## 🚀 Quick start

**1. Drop the plugin in** — copy `Plugins/GaspOverlayKit` into your project's `Plugins/` folder and build:

```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" MyGameEditor Win64 Development -Project="C:\MyGame\MyGame.uproject" -WaitMutex
```

> Building while *another* project's editor is open? Add `-NoHotReloadFromIDE`, or UBT refuses with
> "Unable to build while Live Coding is active". ([details](docs/09-build-and-machine-traps.md))

**2. Build an overlay from a script** (no editor window needed; runs in an empty project too):

```powershell
& tools\run_python.ps1 -Project C:\MyGame\MyGame.uproject -Script python\example_build_overlay.py
```

```text
OK /Game/OverlayKitExample/ABP_ExampleOverlay: 19 of 19 links, compiled
upper-body slot UpperBody from spine_01
...
```

Point it at your own clips with environment variables (`OVERLAY_CARRY`, `OVERLAY_REST`, `OVERLAY_ARM_ROOT`, ...).

**3. Put it on your GASP character** (C++ or Blueprint):

```cpp
// Restarts ONLY the overlay instance. The engine's default restarts every anim instance on the mesh:
// motion matching starts over and the playing montage is cut (a visible glitch).
UGaspOverlayLibrary::ApplyOverlay(GetMesh(), OverlayClass);
```

**4. Film it, off screen, at a fixed step, with numbers:**

```powershell
& tools\film.ps1 -Project C:\MyGame\MyGame.uproject -Map /Game/Maps/Arena `
    -Commands "Playbook.Move 1 0 3, Playbook.Film 4 walk" -Name walk -Extra "-PlaybookBones=pelvis,hand_r,foot_l,foot_r"
```

You get `Saved/Film/walk.mp4` and `Saved/Film/walk.txt` with one line per frame (numbers below are illustrative):

```text
t 0.033 speed 133 | pelvis 0.4 -1.2 96.8 (96.8 over floor) | hand_r 18.1 -32.6 101.3 (101.3 over floor) | ...
```

## 📚 The guides

| # | Guide | What you get |
|---|---|---|
| 01 | [Architecture](docs/01-architecture.md) | Why a post-process overlay, a combat *component* and data-only GASP additions |
| 02 | [**The overlay recipe**](docs/02-overlay-recipe.md) | Carry pose, body-motion shares, spaces, fingers, second hand, hip drop, moving cycles, stances, breathing |
| 03 | [**GASP traps**](docs/03-gasp-traps.md) | Choosers, databases, interrupt mode, root offset, the jump, foot placement, speeds |
| 04 | [Editor scripting in Python](docs/04-editor-scripting.md) | Commandlets, silent failures, reading what Python can't, idempotent setup scripts |
| 05 | [AnimBlueprint graphs from code](docs/05-anim-graphs-from-code.md) | C++ (`FGraphNodeCreator`) or Python (UE 5.8 `BlueprintGraphEditor`), pins, caches, reading C++ members |
| 06 | [Testing by filming](docs/06-testing-and-filming.md) | Fixed-step films, per-frame notes, side-by-side with the pack's original, flaky tests |
| 07 | [Retargeting & clips](docs/07-retargeting-and-clips.md) | IK bones, fingers, clavicles, root motion, montage blend-out, curves |
| 08 | [Combat notes](docs/08-combat-notes.md) | GAS on a component, prediction, hit-stop, poise, motion warping, hitboxes, creatures |
| 09 | [Build & machine traps](docs/09-build-and-machine-traps.md) | Live Coding lock, engine GUID, zen server hangs, locked DLLs |
| 10 | [Working with an AI agent](docs/10-working-with-an-ai-agent.md) | How this was built with Claude Code, and the method that kept it honest |

## 🧰 The plugin: `GaspOverlayKit`

| Module | Class | What it gives you |
|---|---|---|
| Runtime | `UOverlayAnimInstance` | Parent class of an overlay. Works out `CarryOff` (hold → rise → fall, eased) from the body's curve **and** montage weights; `ArmShare`, `GripAlpha`. |
| Runtime | `UGaspOverlayLibrary` | `ApplyOverlay` (the right way), `NudgeMotionMatching`, `Set*ByPrefix` for Blueprint members with generated suffixes. |
| Runtime | `PlaybookTest` | `IsolateFromDevices` (tests can't be hijacked by a gamepad), `FindFreeSpotNear` (tests never teleport into a bench). |
| Runtime | console | `Playbook.Film <s> [name]`, `Playbook.Move <fwd> <right> <s>` |
| Editor | `UOverlayKitEditorLibrary` | `BuildOverlayAnimBlueprint`, `BuildSpeedBlendSpace`, `Export/ImportPropertyText` (choosers, pose search DBs), `DescribeClass*`, `AddBlueprintComponent`, `AddBlueprintBoolVariable`, `EnsureSkeletonSocket`, Niagara parameter read/write/compile. |

Everything in it was compiled against UE 5.8.4 and run: the example builds its AnimBlueprint (19/19 links, compiles),
the film command records frames and notes. See [`python/`](python) and [`tools/`](tools).

## 🔥 The 25 traps that cost the most

Each one took between an hour and a day. Each is explained, with the number that found it, in the guides.

<details>
<summary><b>GASP & motion matching</b> (click)</summary>

1. **Chooser rows don't shadow each other.** Every matching row's database is searched and motion matching picks
   among them. A "katana guard" row that also matched the shield made the shield *sometimes* guard like a katana.
2. **GASP only leaves its clip when movement state, gait or stance changed since last frame.** Raise a guard
   standing still and the new database is ignored until you move. Nudge it (write the other stance at the end of
   the frame).
3. **Any montage on `DefaultSlot` blocks GASP's jump** (`CanPerformJumpAction` = not `IsSlotActive`).
4. **GASP's foot placement runs *after* its slot** — a sitting/riding pose on the slot gets its feet planted on
   the floor. Put such poses in a post-process graph instead.
5. **A clip in a GASP database needs what GASP's clips have**: root lock on, the curves `movedata_speed`,
   `enable_warping`, `contact_l/r`, and `ik_foot_root` riding the root. Without them it slides.
6. **A clip only matches near the speed it was authored at.** A pack that walks at 67 cm/s played at 200 is a cartoon.
7. **A database of one looping clip must not be re-searched while it plays** — it jumped back and forth inside the
   same sprint clip every 3 frames.
8. **GASP's root bone lags the capsule by up to half a turn in a pivot.** Never take a mesh-space difference from
   GASP's pose, and blend upper-body layers in the *root's* space.

</details>

<details>
<summary><b>The overlay</b></summary>

9. **An additive pose cannot close a hand.** Fingers that hold something are *replaced*, the arm is *added*.
10. **A frozen carry pose looks stiff; a full additive one swings the blade with every stride.** Add back a *share*
    of the body's motion: ~0.1 for two hands on one handle, 0.3–0.5 for a free arm, 1.0 for the trunk.
11. **`SetOverridePostProcessAnimBP(Class)` restarts every anim instance** by default. Pass `false` and init only
    the post-process one.
12. **A carry that follows a curve directly snaps.** Hold 0.15 s, rise over 0.5, fall over 0.3, eased.
13. **Lower the hips in the overlay and you must solve the legs again** — GASP already solved them upstream.
14. **The bones a weapon hangs on must take none of the added motion**, or the weapon leaves the hand in every turn.
15. **A layer's curves overwrite the body's by default** — use `UseBasePose` (or `UseMaxValue` for a clip slot).
16. **A pack's stance is offsets on GASP's feet, changed only while that foot is in the air** — never a swap to the
    pack's idle clip (that is the "legs glitch when I draw the weapon").

</details>

<details>
<summary><b>Editor, scripts & tests</b></summary>

17. **A syntax error in a commandlet script is silent** — the old report stays. `py_compile` first, check the date.
18. **Only `unreal.log_warning` reaches captured output.** Write a report file.
19. **`unreal.Quat()` is all zeros, not the identity.** A "no rotation" written with it is a 180° turn.
20. **A pose output pin takes one link.** A second `TryCreateConnection` silently steals it; the orphan evaluates the
    T-pose. Cache the pose and read it twice.
21. **A graph rebuilt in place keeps what an older builder left.** Wipe it, or version the asset name.
22. **Tests in real time are worthless while you play something else.** Fixed step (`-benchmark -fps=30`).
23. **XInput reaches a window with no focus** — a test character walked by itself when the gamepad was touched.
24. **A live fight is not deterministic**: walk into range before each move, run a flaky move twice.
25. **Compare with the original, in the same frames.** Put the pack's own mannequin next to yours, playing the
    pack's clip: three "fixed" versions passed every number until the two bodies stood side by side.

</details>

## 🗂️ Repository layout

```text
gasp-overlay-playbook/
├── Plugins/GaspOverlayKit/        drop-in plugin (Runtime + Editor modules)
├── python/                        editor scripts: build an overlay, describe classes, dump choosers, clip poses
├── tools/                         PowerShell: run a Python commandlet, film off screen, side-by-side videos
├── docs/                          the ten guides
├── skill/gasp-overlay-playbook/   a Claude Code skill that points an agent at all of the above
└── README.pt-BR.md                resumo em português
```

## 🤝 Contributing

Found a trap that is not here, or a number that is wrong on your engine version? Open an issue or a PR with
**how you measured it**. Guesses are welcome as questions; measurements are welcome as answers.

## ⚖️ License & credits

MIT — see [LICENSE](LICENSE). Use it in anything, commercial included.

Unreal Engine, the Game Animation Sample, MetaHuman and the UEFN mannequin belong to Epic Games. This repository
ships **no** Epic or Marketplace/Fab content — only code and text. The approaches here were cross-checked against
ALS / ALS-Refactored, GASPALS, GASP-DAO and Epic's forum discussions of *Copy Motion*; credit for the general idea
of layering over a single locomotion belongs to them.

<div align="center"><sub>Built by <a href="https://github.com/leviclementino1-creator">Levi Clementino</a> with Claude Code. If it saved you a day, a ⭐ helps others find it.</sub></div>
