# 08 · Combat notes

> Feel first. Responsiveness is never traded for a nicer animation.

## GAS on a component

- Attributes and abilities via the Gameplay Ability System, owned by a **combat component** on a GASP child
  character. Input maps to an ability *tag*; no ability references a key.
- **The ability system caches the pawn's controller, and `BeginPlay` runs before possession.** Refresh the actor info
  when the controller changes, or a client can activate nothing.
- **Loose gameplay tags do not replicate.** Anything that gates a predicted ability (a stagger) must be applied on the
  owning client too, or the client predicts and is rolled back.
- **What a hero puts on its controller it takes off before it is unpossessed** (input contexts, holds on the stick).
  `EndPlay` is too late — the pawn has no controller by then. A dead hero's context stayed above the new one and
  swallowed every combat key: after the first death the player could only walk. No test that calls abilities
  directly can see this; one that counts the input contexts across two deaths can.

## Hits

- **The server traces the blade** between frames (the outer half of the blade, along its travel), applies damage, and
  multicasts the result with the blow's *direction of travel*. A flinch is chosen by where the blow came from, not
  by where the attacker stands.
- **A body behind the attacker** is struck only by a blade that travels level and fast (a sweep, a spin). A wind-up
  passes behind the back at 6–11 m/s; a real cut is 30–80 m/s.
- **A limb with no weapon** (fists, knees, a creature's bite) is swept from the joint above the bone, with a radius of
  ~24 cm: at a limb's own 13 cm nothing short reached. A creature's bite is its *muzzle*, not a ball half a metre past
  its head bone (log the limb's distance from the struck body's skin on every hit, and look at the numbers).
- **Poise decides the reaction**, not the single blow: the weapon says the most a blow can do and how much poise it
  takes; only the blow that empties the poise staggers. Three light cuts stagger where one heavy cut does.

## Feel

- **Hit stop is the mesh's `GlobalAnimRateScale`** (0.04 for the stop, then 1.25 for four times as long so the clip
  ends on time), local to each machine. Not `CustomTimeDilation`: that froze movement and timers on the server.
- **A shove is a root-motion source of set length and duration** (`FRootMotionSource_ConstantForce`, ~0.16 s), then a
  standstill. As an impulse the body skated three metres from a light blow. **But the character movement ignores
  root-motion sources while a montage's own root motion plays** — for a body in a swing, move it yourself.
- **The trunk takes the blow through the overlay** (a damped spring tipping the trunk the way the blow travelled,
  passing its rest once), cheaper and more controllable than a physical jolt.
- Shake, rumble, sparks at the contact and a streak drawn from the blade trace's own points (a centripetal
  Catmull-Rom curve through the frames' blade positions, narrowing at both ends, fed at the very *end* of the frame:
  fed from the component's tick it was one frame behind the blade).

## Moving a body to its target

- **Motion warping** (`URootMotionModifier_SkewWarp`, the component made at run time) for paired executions and for a
  blow that must step in to the body ahead: from too far it steps further, from too near it does not push through.
- **Scaling root motion** (`SetAnimRootMotionTranslationScale`) does nothing for a blow thrown on the spot and never
  turns the body.

## Creatures (four legs)

- A plain character with the same components and AI, its anim blueprint built from code: a blend space by **speed ×
  turn** using the pack's bent gaits and turn-on-the-spot clips, a slot, paw IK.
- **Speed along the facing**: the body went sideways while the paws went forward. Hold the velocity to the facing and
  turn the body at the pace of the pack's own turn clip.
- **It goes round its target instead of to it**: a body turning at W at speed V circles at V/W. Hold the speed to
  what can still reach the target at that turn rate.
- **Each gait has a band of speeds** (bands end at the geometric mean, with hysteresis) and plays at body speed over
  its own: blending a trot and a gallop looked like neither.
- **Paws on uneven floor**: trace under each paw against world geometry only (a bench beside the wolf counted as
  floor and tipped it 27°), tilt the body by fore pair against hind pair, lower it by the lowest paw, FABRIK each leg.
- **A partial navmesh says nothing**: `MoveToLocation` with partial paths walked to the navmesh's edge and reported
  success. After 0.8 s of no progress, steer directly (and round obstacles by sweeps).
- **Slide measure**: the *slowest* paw's travel per frame as a share of the body's, against the same read from the
  pack's own clip (a trot has both pairs in the air: 40% is the pack's own).
