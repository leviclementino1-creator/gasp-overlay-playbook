# 01 · Architecture

> GASP owns locomotion and the camera. The weapon is an overlay. Combat is a component.

## The three owners

### GASP owns the body below the weapon

The player and the monsters are Blueprint **children** of GASP's `SandboxCharacter_CMC`. GASP's graphs are never
edited. When something has to reach GASP, it is **data**:

1. **A bool on GASP's AnimBlueprint** (added by script with `UOverlayKitEditorLibrary::AddBlueprintBoolVariable`,
   set from C++ by name with `UGaspOverlayLibrary::SetBoolByPrefix`). With it false, GASP behaves as shipped.
2. **A row at the top of GASP's pose-search chooser table** that sends the character to your own table when that bool
   is set (written with `ImportPropertyText`, because Python cannot edit chooser rows).

That is it. Upgrading GASP means re-running the two setup scripts.

### The overlay owns the weapon pose

A **post-process AnimBlueprint** runs *after* GASP's whole graph and gets GASP's finished pose as its input. It is
put on the mesh at run time (`UGaspOverlayLibrary::ApplyOverlay`), so each weapon can have its own and changing weapon
is changing one class. It holds the arms (or the whole upper body) in the weapon's carry pose, adds back a share of
GASP's own motion so it is not stiff, replaces the fingers with the grip, and lets go when a clip that brings its own
arms plays. [The recipe](02-overlay-recipe.md).

Why post-process and not a linked layer inside GASP: a linked layer means editing GASP's graph. Why not a montage
on GASP's slot: GASP's foot placement and leg IK run *after* its slot (they plant whatever you play on the floor),
and its look-at runs *before* it (the head stops following the camera).

### A combat component owns gameplay

`UCombatComponent`-style: attributes and abilities via GAS, the weapon data, attack playback, blade traces, hit
reactions, lock-on, which overlay is on. A **component**, not a base class, precisely so the character can stay a
child of GASP's.

## Data, not notifies

- **A weapon is a data asset**: meshes per hand, the overlay class, every chain of attacks, reactions, effects, the
  carry's numbers (arm share, hip drop, stance offsets). Adding a weapon is a function in a setup script, no C++.
- **Attack timing is data** (seconds of clip time on the step: hit window, combo window, cancel time), not anim
  notifies. Notifies live inside assets you must open by hand; numbers in a data asset can be read from the clip
  by a script (where the blade tip is fastest, where the hand is highest) and checked by a test.
- **Where a weapon sits is a socket** on the skeleton. Scripts *seed* a socket only when it is missing and never
  overwrite it: whoever moved it by hand in the Skeleton editor is right.

## Server authority (if you go multiplayer)

The server traces the blade and applies damage; clients predict their own swing and receive results by multicast.
GAS abilities are local-predicted. Two traps that cost days: the ability system caches the pawn's controller and
`BeginPlay` runs before possession (refresh it when the controller changes, or a client can activate nothing), and
loose gameplay tags do not replicate (anything that gates a predicted ability must be applied on the owning client
too). More in [08 · Combat notes](08-combat-notes.md).

## What this costs

The price of not touching GASP is that some things are done from outside and are a little indirect: nudging motion
matching to search again, keeping GASP's root released while a weapon is out, solving legs a second time after the
overlay lowers the hips. Each of those is written down in [03 · GASP traps](03-gasp-traps.md). It is still far
cheaper than merging your edits into every GASP release.
