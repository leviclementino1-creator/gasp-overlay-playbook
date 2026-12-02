# 02 · The overlay recipe

> The weapon is a pose held on top of GASP's motion. Everything below is about **how much** of which pose shows, on
> which bones, in which space, and **when**.

`UOverlayKitEditorLibrary::BuildOverlayAnimBlueprint` builds the core of this graph. The sections after "The core"
are what a full game grew on top of it, in the order the defects appeared.

## The core

```text
GASP's finished pose ──► [upper-body slot layer] ──► cache "Body"
carried   = CarryPose (one frame)  +  ArmShare × (Body − RestPose)      bone-local additive
arm       = Layered Blend Per Bone from ArmRootBone: base Body, blend carried
switch    = TwoWayBlend(arm, Body) by CarryOff                           C++ decides, eased
fingers   = Layered Blend Per Bone of the finger roots: CarryPose's fingers, by GripAlpha
```

### The carry pose

One frame of a clip in which the weapon is **rigid in the hand** — usually the pack's armed idle. Two traps:

- A pack's `Common_*` / relaxed idles often have the weapon **put away** (the weapon bone 50–90 cm from the wrist).
  Check the weapon bone's distance from the hand through the clip before choosing it.
- **A posture clip must not carry any curve that gameplay reads.** Attack clips carry `overlay_off = 1`; a carry made
  from an attack's first frame switched itself off on the move, and three rounds went to "the grip is wrong" before a
  running photo showed the arms were GASP's own. Strip those curves from the copy.

### Adding back the body's motion (the shares)

A pose held frozen on the chest looks **stiff** — the most common complaint. The fix (the same one ALS's
`Layering_*_Add` curves, Epic's *Copy Motion* and the Ascent Combat Framework use) is to add back a **share** of what
GASP's body does *relative to its own idle*:

```text
motion  = MakeDynamicAdditive(Base = GASP idle, Additive = Body)   bone-local
carried = ApplyAdditive(Base = CarryPose, Additive = motion, Alpha = share)
```

| Part | Share that worked | Why |
|---|---|---|
| Trunk (when the carry is held from the spine) | 1.0 | the held posture rides on GASP's own trunk: breathing, sway, lean |
| One free arm (one-handed sword, katana) | 0.3–0.5 | the arm breathes; at 1.0 the blade swings with every stride |
| Two hands on one handle (great sword, staff) | 0.0–0.1 | more and the hands part on the handle |

Two rules from measurements:

- **Bone-local, never mesh space.** GASP's root lags the capsule by up to half a turn during a pivot; a mesh-space
  difference from GASP's pose puts that turn into every bone.
- **The bones a weapon hangs on take none of it.** GASP's clips move the bones near the hand (turns most of all): add
  the motion to the arm, then lay `weapon_r`/`weapon_l` back from the plain carry, or the weapon leaves the hand in
  every turn.

### Which bones: from the shoulder, or from the spine

- **From `clavicle_r`** — one arm held, the rest of the body is GASP's. Right for a one-handed weapon held loosely.
- **From `spine_01`** — the trunk and both arms are the pack's posture over GASP's legs. Needed when the pack's whole
  upper body is the stance (great sword held two-handed, twin daggers, a boxer's guard). From the shoulder alone a
  great sword looked like a katana with an empty left fist.

Bone-local vs mesh space for that layer: from the shoulder, **bone-local** (mesh-space rotation made the shoulder look
wrong); from the spine, **mesh space in the root bone's space** (`bRootSpaceRotationBlend`): in the component's space
the trunk faced the capsule while the legs faced GASP's lagging root, and a turn at a walk broke the body in two.

### Fingers are replaced, not added

An additive pose cannot close a hand. The grip is its own Layered Blend Per Bone on the finger roots (`index_01_r`,
`middle_01_r`, ... `thumb_01_r`) taking the carry pose's fingers at full weight, **under every clip** — so be careful
what you put in that list: a weapon bone put there "to keep the blades in the hands during a jump" held the blade 56 cm
from the fist during a weapon-transform move.

### `CarryOff`: letting go for a clip that brings its own arms

Attacks, draws and reactions carry a curve (`overlay_off = 1`). The overlay's parent class reads it from the **main**
anim instance and decides how much of the carry shows. What did not work, and why:

| Tried | What happened |
|---|---|
| The curve straight into the blend alpha | the carry came back as slowly as the clip left (the curve is still 0.7 with a tenth of the clip left), arms passed through the body's loose pose |
| Gone in 0.13 s, back in 0.2 s | the weapon was thrown between poses in 2–4 frames |
| Back in 0.55 s | a great sword's second hand came off the handle on the way |
| **Hold 0.15 s → rise 0.5 s → fall 0.3 s, eased; a leaving clip counts by its montage weight; a clip on the overlay's own slot counts only while *active*** | what shipped (`UOverlayAnimInstance`) |

## What grew on top

### Lower hips need a second leg solve

Packs stand lower than GASP (4–18 cm). Lowering the pelvis in the overlay pushes the feet into the floor, because GASP
solved its legs **upstream**. After the pelvis offset, run your own Leg IK to the IK foot bones. Also:

- switch the drop off under clips that bring their own legs (attack clips have garbage IK feet);
- measure the drop the pack **stands** at against GASP's idle, and keep only a share of it when moving (the pack's run
  pelvis is not its idle's: holding the idle's drop at a run ran the hips 14 cm under the pack's).

### The second hand

Two-bone IK on `hand_l` whose effector is given **in `hand_r`'s space**, read from the carry when it stands whole —
and its rotation too: holding only the wrist's *place* left the fist beside the handle while the note said "6 cm, fine".
A place measured at the wrist says nothing about the fist. The pack's left hand also *turns round the handle* between
idle, walk, run and sprint; blend that hold with the moving cycle, or the wrist bends.

### On the move: the pack's own cycle from the spine up

One carry pose held at a run kept the arms' place and lost their motion (the pack's left hand goes 25 cm to and fro;
the held pose 8). What worked:

1. Copy the pack's walk, run and sprint loops; read them with **Sequence Evaluators**, not players.
2. Drive each one's time **from GASP's legs**: the left foot's lead over the right along the body's way, as a share of
   the stride, matched against a table of the same read from each loop. The arms then stay in step with legs they
   did not come with.
3. Blend walk ↔ run by speed and **sprint by the gait requested** (`MaxWalkSpeed`), not by the speed reached — by
   speed, the run's arms showed over sprinting legs for over a second.
4. Put the cycle on **from the spine, in root space**, and keep a *tenth* of GASP's own trunk motion on top (at 0.3 the
   trunk leaned 8° more than the pack's).

### Stances: offsets on GASP's feet, never the pack's clip

The tempting shortcut is to play the pack's fighting idle as a motion-matching database. It works standing — and every
draw, put-away and stop glitches the legs, because two different standing poses meet. What shipped instead:

- **Stance deltas**: each foot and the pelvis of the pack's idle *against GASP's idle*, as additive offsets on
  `ik_foot_l/r` and the pelvis (with the inverse turn on `spine_01`), followed by the leg solve.
- **A foot's share changes only while GASP has that foot in the air.** A planted foot never moves; setting off, each
  foot leaves the stance as it lifts; stopping, the last steps come down in it. Standing with a foot still elsewhere
  for 0.3 s, it is *stepped* across (lifted 7 cm, 0.26 s a foot).
- **Offsets are in the body's space, turned by the root bone's yaw** — GASP leaves the root off the capsule after a
  turn on the spot, and unturned offsets put the feet 21 cm from the pack's.
- The trunk's share of body motion is **shut while any clip owns the body**, then reopened over 0.35 s: half the
  share of half the difference between a draw's pose and GASP's idle is an 8° chest wobble after the clip.

### Draw and put-away clips

The approved logic, after many rounds:

1. play the clip whole at the author's pace, with the clip's own feet;
2. **bake its end into the clip**: over its last 0.45 s every bone goes to the exact pose the body then stands in;
3. nothing turns the clip at run time;
4. the stance's offsets fade under the clip, so by its end the body is GASP's own;
5. check: the clip's last frame against the body a second later (within 1 cm), and the hips' and chest's turn per
   frame after it (0.0–0.1°).

And: **play it to its END** (blend-out trigger 0 — the default blend-out on a short clip removes its second half);
let the carry come in *under* the clip over its last stretch so the arms never pass through the body's loose ones; a
clip whose first frame is the pose the body is in comes in within a frame.

### Breathing under a whole-body clip

A clip that owns the whole body shows nothing of the idle beneath it, and the put-away came to rest in one still
frame. Two Sequence Evaluators on GASP's idle (now, and the frame the clip was baked to), a Make Dynamic Additive of
one over the other, applied by an alpha that grows toward the clip's idle end. Under a clip at full weight the slot
does not update what is beneath it, so the breath's time runs on by itself there.

## Measuring an overlay

Two films on the same path with the same camera — the **pack's original** (its own loops, whole body) and **your
overlay** on GASP — then compare, part by part: trunk lean, the shoulders' line (turn and roll), each upper arm and
forearm, each hand from the pelvis, the weapon's direction, the pelvis height, and how many frames each trails the
stride. The first such comparison found in one run what three versions judged by eye had missed: the arms were within
12°, and **the trunk was the difference** (the pack runs side-on, 40°; GASP square). See
[06 · Testing by filming](06-testing-and-filming.md).
