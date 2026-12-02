# 06 · Testing by filming

> "It looks fine" is not a test. A film at a fixed step with the bones written down every frame is.

## The setup

- **Tests are console commands** in a Runtime module (`FAutoConsoleCommandWithWorldAndArgs`), started with
  `-ExecCmds="My.Test args"` and driven by an `FTSTicker` that runs every frame until it writes a report and quits.
- **Off screen**: `-game -RenderOffScreen -ResX=1280 -ResY=720`, the process started hidden. A windowed run asserted in
  the D3D12 code when it took a screenshot while the window was covered, and you want to keep using the PC.
- **At a fixed step**: `-benchmark -fps=30`. Every frame is 1/30 s of game time however slow the PC is, so the film is
  exact and two runs compare line by line. A real-time test is **worthless while another game or a video render runs**
  (one run gave 207/220, the next 188/220 with different failures; the log's "longest step 0.111 s" said why).
- **One screenshot per frame**: `FScreenshotRequest::RequestScreenshot(Folder / "f_00001.png", false, false)`, then
  ffmpeg joins them. [`Playbook.Film`](../Plugins/GaspOverlayKit/Source/GaspOverlayKit/Private/PlaybookCommands.cpp) and
  [`tools/film.ps1`](../tools/film.ps1) do exactly that.
- **One line of numbers per frame** beside the frames: speed, the bones you care about in component space and over
  the floor, the montage and its position, the curves, which clip motion matching is playing, the flags your chooser
  reads. *Read the numbers before the pictures.* "Which clip is playing" settled in one run what four films had not.

## Make tests that cannot lie

| Problem | Fix |
|---|---|
| A gamepad on the desk drives the test's character (XInput reaches unfocused windows) | `PlaybookTest::IsolateFromDevices`: clear every input mapping of the local player |
| A teleport lands inside a bench, on a ledge, behind a wall | `PlaybookTest::FindFreeSpotNear`: free capsule, same floor, line of sight — or don't move |
| A live fight is not deterministic; a swing "from wherever it stands" flakes | walk into range before each move; run a move at the edge of its reach twice before calling it a regression |
| A monster that strikes on its own clock refuses the next press half the time | wait for the gap after its blow before pressing |
| The character falls off the map and every later check fails | log the body ten times a second after every blow; keep tests on level floor; kill bodies that fall 25 m |
| A state decides the look (in a fight / out of one), and the film is in the other state | film both: a flag that forces "in a fight" for the whole film |
| A camera behind a wall for three days of films | place the camera at the first spot with a clear line to the body, by traces against *static objects* (some walls let Visibility traces through) |
| A test that calls the ability directly says nothing about the key | a separate test of the input path (respawn, input contexts) — and say which one you ran |
| A value used as "not yet" (`-1`) is tested as a time | test for it explicitly |

## Comparing with the original

The single most useful thing in this repository:

1. **Film the pack's original through the game** — its own loops played in motion matching, whole body — and **your
   overlay** on GASP, on the same path, with the same camera, at the same step.
2. **Compare the two note files part by part**: trunk lean and tilt, head, the shoulders' line, each upper arm and
   forearm, each hand from the pelvis, the weapon's direction, the pelvis height, and how many frames each part
   trails the stride.
3. **Put the two films side by side**, labelled
   ([`tools/side_by_side.ps1`](../tools/side_by_side.ps1)), and send *that*, not one of them.
4. **For a clip, spawn the pack's own mannequin next to yours** playing the pack's clip of the same name. Three
   mendings of things that measured wrong were each real, and none was what the person saw; with the author's body
   in the same frames it was plain in one look (the hips lurched 0.17 s in, where the pack's turn and an offset
   running out were added together).
5. **Set the game against the clip itself, frame by frame**: dump the clip's pose at 30 Hz in the same format as the
   film's notes, find where the clip starts in the film, and print per frame the bone furthest from where the clip
   has it, and where that *difference jumps*. Where game and clip differ, it is the game's doing, not the author's.

## Reading frames

- **Look for a jump in ten consecutive frames**, cropped large, never a strip of every third frame or a full-speed
  video: a one-frame pop is invisible at speed.
- **A frame number someone reads off a film is the number the film shows** — check which game time that is before
  touching anything. A slow-motion film whose counter showed source frames sent three rounds of work to the wrong
  third of a clip.
- **After a teleport and a turn GASP pivots for a couple of seconds**: a pose screenshot taken sooner shows the pivot.
- **Two bodies 170 cm apart are seen 30° apart by the camera**: judge shapes, not which way each seems to face.
- **Measure locomotion at the pelvis and the feet relative to the capsule**, and the stride period, with GASP's own set
  as the yardstick. Measuring the hand, or one screenshot, says nothing about the legs.
- **A foot's travel in the component's space is no measure of a slide while the capsule moves**: write each ball's
  place in the world and count the frames in which a planted one moved.

## A test report that is read

```text
PASS light combo lands (3 of 3 blows, 31 cm from the blade to the body)   [frame 214]
FAIL heavy in a jump: blade passed 66 cm over the body (limit 30)          [frame 401]
RESULT 17 of 18
```

One line per check, the measured number in it, and the frame it ended on — so the film can be cut there and the
check's name drawn over those frames.
