# 07 · Retargeting & clips

> Most animation packs on the marketplace are on the UE4 mannequin. GASP's character is the UEFN/UE5 one. Every
> defect below was invisible in the retarget editor and obvious in the game.

## What a plain retarget gets wrong

| Defect | How it shows | Fix |
|---|---|---|
| **IK bones left at the reference pose** (`ik_foot_l/r`, `ik_hand_*`) | GASP's leg IK points the legs at the floor under the root; the second hand IK grabs air | a retargeter with IK goals for the IK bones; then put `ik_foot_root` on the root with the feet relative to it |
| **Fingers closed 40–50° too far**, the same in every pose (the two skeletons' retarget poses disagree on the fingers) | fists that sink into the handle, a thumb in the air | correct the retargeter's finger rest pose; after retargeting, write the source clip's own finger rotations onto the result; *place* the thumb (its bones are other lengths: copied rotations leave its tip 2 cm off) |
| **Clavicles 20–25° further back**, upper arm and forearm 8–9° off (the UE4 clavicles rest forward of the chest line) | crossed arms (a boxer's guard) look dislocated at the shoulder and elbow | per frame, point clavicle, upper arm and forearm in the hero's chest frame the way the author's point in his |
| **The second hand on a two-handed weapon** | the retargeter carries each arm on its own: the left hand ends up to 15 cm off the handle | per frame, rebuild the pack's left fist *relative to the weapon* on the hero's weapon socket and solve the left arm to it |
| **Fingers short of the handle** (the hero's fingers are a fifth shorter) | tips a centimetre inside the handle, or a gap at the pommel | close each finger's last two joints to the handle's surface, measured from the pack |
| **The pack's grip computed from a mirror or a fist** | 15–25° off, every time | a pack's grip is the *author's*: read the weapon bone relative to the hand in a clip where it is rigid, and carry it to your hero by the fist, not the wrist (hands are different shapes) |

## Root motion and in-place clips

- **Reactions (flinch, roll, death) imported in place**, root locked: gameplay owns their movement (a shove of set
  length and duration, not an impulse that skates for three metres).
- **A clip that travels on the ground keeps its root motion** — played in place, its feet slide under the landing.
  Only clips played in the air are in place.
- **A clip must not carry the body about inside the capsule.** Some packs' "Root" clips move the hips 20 cm with a
  still root; the "Inplace" twin keeps the hips over the root. Measure hips against the root, not in the world.
- **A pack's leap kept in the pelvis** (2 m) on a game jump of 1 m: hold the clip at a time while airborne and hand
  over to the impact a set time before the capsule lands (predicted from speed, gravity and a sweep to the floor).

## Montages

- **A dynamic montage's default blend-out ends with the clip.** On a half-second swing that removes the second half.
  Pass a blend-out trigger of 0 and test `Montage_IsActive`, not `Montage_IsPlaying` (which is false from the moment
  the montage *starts* to blend out).
- **No blend-in on a hit reaction**, started 0.05 s in: the struck pose must be there on the frame of the blow, and
  a hit stop then freezes *that* pose (with a blend it froze the pose from before the hit).
- **A flinch from the spine up**: as a full-body clip with no blend, the feet jumped to the clip's stance on every
  light blow. Staggers and falls stay full body.
- **A combo is the author's chain, cut where the author cuts it.** A pack's sample montages say which attack follows
  which and at what clip time; read them (`export_property_text(montage, "SlotAnimTracks")`). Attacks in file order,
  open to the next press right after the hit, made the body jump between blows that were never meant to follow.
- **The component lets go of its montage pointer as the motion ends**, with the clip still blending out: remember the
  montage yourself if you read its time.

## Curves

- A curve that gameplay reads (`overlay_off`, a "show the arrow" curve) must be **stripped from posture copies**.
- **A layered blend's curves are by default the blend pose's over the base's**: decide per layer (see 05).
- The engine's **blended** curve stays high long after a clip has nearly left: combine it with the montage's weight.

## Inspecting a pack

Write these once, each twenty lines on top of `AnimPoseExtensions`:

- per clip, the root's travel and speed (what speed it was authored at);
- which hand has the weapon when (the weapon bone's distance from each hand per frame);
- where the blade tip is fastest, and where it is ahead of the hips (for hit windows);
- the pelvis and feet relative to the root (does it leap, does it travel inside the capsule);
- the head, pelvis and feet per frame, to tell a hiccup of the author's from one of the game's.

**List a pack skeleton's bones that are not the mannequin's before deciding how its weapon rides.** One pack's weapon
bone had a different name from its sibling pack's; it was missed and the class was built "rigid in the hand" on a
bone that said nothing.
