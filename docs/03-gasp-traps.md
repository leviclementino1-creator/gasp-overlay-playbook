# 03 · GASP traps

> Read GASP before you reason about it. Most of these were found by dumping a Blueprint's nodes or a chooser's rows
> as text, not by looking at the graph.

## Reading GASP

- **Variable names**: never guess. `UOverlayKitEditorLibrary::DescribeClassProperties(GaspAnimBlueprintClass)` lists
  every member with its type. GASP's `CharacterInputState` struct members carry **generated suffixes**
  (`WantsToStrafe_12_...`): match by prefix.
- **Chooser tables and pose search databases cannot be edited through Python properties.** Read them with
  `ExportObjectText` / `ExportPropertyText`, edit the text, write with `ImportPropertyText`.
  Chooser enum rows use the user-enum's *internal* names (`E_Gait::NewEnumerator1` is Run).
- **Blueprint logic**: an `ExportObjectText` of a graph, filtered for node names and pin defaults, is enough to find
  a condition like the one in trap 6 below.

## Choosers and databases

1. **Rows do not shadow one another.** Every matching row's database is searched; motion matching picks the best pose
   among all of them. A guard row meant to be borrowed by other weapons also matched them standing, so *sometimes*
   a shield was held like a katana, depending on the pose of the moment. Make rows mutually exclusive.
2. **GASP's Dense table is the fallback only when no row of your table matches.** Your table's rows win even when a
   GASP clip would fit better — in the air and during a landing, take the character out of your table, or it jumps
   from the jump start straight into a pack's run loop with no landing.
3. **A clip that goes into a GASP database needs what GASP's own clips have**, or it slides:
   `bForceRootLock` (GASP's AnimBP does not extract root motion the standard way); the curves `movedata_speed`,
   `enable_warping`, `contact_l`, `contact_r`; and `ik_foot_root` riding the root with the IK feet relative to it (a
   retargeter leaves it at the origin).
4. **Loop databases hold loops only**, and one-stride loops need reselection allowed plus a continuing-pose bias.
5. **A database of ONE looping clip must not be re-searched while it plays** (`bDisableReselection`): a sprint clip
   was re-picked at another time of itself every 2–5 frames — a stride every 0.3 s from a clip of 0.6 s.
6. **A clip is used only near the speed it was authored at.** Read each pack's walk/run/sprint speed from its root and
   set the character's GASP speed vectors per weapon (`WalkSpeeds`, `RunSpeeds`, `SprintSpeeds` on the character);
   put the hero's own back when the weapon is away.
7. **Pack start clips don't fit GASP**: their root already moves at 140–155 cm/s on frame one, and a body leaves a
   standstill side-on to its capsule (GASP's root lags). The loops stay; starts are GASP's.

## When GASP re-searches

8. **GASP leaves its current clip only when movement state, gait or stance changed since the last frame**
   (`Get_MMInterruptMode`; `Update_States` does `X_LastFrame = X; X = <character's>`). Raising a guard standing still
   changes none of them: the chooser offers the guard database and nothing happens until the body moves.
   **Nudge**: at the *end* of the frame (`TG_PostUpdateWork`), write the other value into the AnimBP's own `Stance`
   and `Stance_LastFrame` (`UGaspOverlayLibrary::NudgeMotionMatching`). Once a frame (two flags flipping on one frame
   cancelled out); when moving, nudge two frames running, and write a value that is not the character's own (a guard
   at a run also sets the walk gait, and a nudge to "walk" hid the real change).
9. **The nudge has a side effect when no row matches**: GASP answers a change of stance with its
   *stand-to-crouch transition*. One frame of it appeared at the end of every put-away. Keep your flag up a few more
   frames with a "settle" row that matches only GASP's standing idles, then drop it with no nudge.

## The root, the slot and the jump

10. **GASP's root lags the capsule** (Offset Root Bone, rotation mode Accumulate) and GASP mends that with its own turn
    and pivot clips. A pack has none: after a 180° turn at a run, the body played backward and sideways loops for two
    seconds. GASP itself *releases* the root while a montage on `DefaultSlot` is active (`Get_OffsetRootRotationMode`);
    keeping a montage there at weight 0.0005 while a weapon is out gets you that release. Then ease the turn yourself
    in the overlay (a root node holding the body back by what the capsule turned, half-life ~0.055 s).
11. **That montage blocks GASP's jump**: `CanPerformJumpAction` is `not IsSlotActive("DefaultSlot")`. Listen to GASP's
    `IA_Jump` yourself and, when your montage is the only thing in the way, do GASP's two steps (traversal if any,
    else `Jump()`). *A test that calls `Character->Jump()` says nothing about the key.*
12. **GASP's foot placement runs after its slot, its look-at before it.** A seated or riding pose played on the slot
    gets its feet planted on the floor and its head stops following the camera.
13. **GASP shows retargeted characters through a mesh in a child actor**; the animated mesh is hidden. Put overlays
    and sockets where the pose is evaluated, and read bones from the mesh that is shown.
14. **GASP's capsule ignores the Pawn channel**: set it to Block if bodies must not pass through each other.
15. **GASP's traversal accepts only its own `LevelBlock_Traversable`** (a cast, then the block's ledge function). To
    vault your own level's geometry, lay hidden traversable blocks over it that answer only the traversal channel.

## Gaits and input

16. **GASP's walk/sprint/strafe requests live in `CharacterInputState`**, replicated by `UpdateInputState_Server`.
    Clear `WantsToWalk`, `WantsToSprint`, `WantsToCrouch`, `WantsToAim` at the start of every film/test: a pad held
    while a test started left the character crouched at a walk.
17. **A guard or an aim should hold a walk whatever the sprint key says** (cap the speed and clear the sprint flag
    each tick), or the character "walks sliding" at sprint speed.
18. **GASP's own dead blending node sits before its slot**: a montage's inertial blend-out has no node to answer it.
    For a smooth exit from a whole-body clip use GASP's blend: 0.5 s, HermiteCubic, the blend profile
    `FastFeet+Root_Weight`.
