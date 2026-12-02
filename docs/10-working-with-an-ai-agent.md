# 10 · Working with an AI agent

This project was built by one person directing [Claude Code](https://claude.com/claude-code): the agent wrote the C++,
the Python setup scripts, the tests and the films; the person played, watched the films and said what was wrong. These
are the habits that made that work, for anyone doing the same.

## Rules the person set, and why they mattered

- **Never call anything done without having run it.** Every report says IMPLEMENTED, TESTED or NOT DONE. "It should
  work" was the most expensive sentence in the project.
- **Feel first.** Responsiveness is never traded for a nicer animation.
- **Validate the small slice before expanding.** One weapon first, until approved, then the others.
- **Prefer professional systems** (GASP, GAS, the engine's animation tools) to hand-rolled ones.
- **Ask only for permissions, purchases, credentials or decisions that cannot be inferred.**

## A lab notebook, not a memory

`CLAUDE.md` at the project's root (read by the agent every session) grew into a list of **traps**, each with the number
that found it and the fix. It is the source of every guide in this repository. Write a trap down the moment it is
found, in the words of what happened ("the shield lowered the hips twice; the second node was left by an old build"),
not in the words of a rule ("be careful with rebuilds").

## Measure, then look, then ask

- The person sees things numbers miss ("it looks stiff", "the wrist is very bent"). The agent finds things eyes miss
  (a hip 3 cm low, a foot sliding 2 cm a frame). Use both: **every pose change goes out as two videos side by side**,
  the original and yours, *and* a table of the numbers.
- **When the person says a picture shows something, believe the picture before the films.** Twice, every film said
  the pose was right and the picture was of a state no film reached (a chooser row matching *sometimes*).
- **Ask what a word means before mending it.** "Travado" (stuck) meant *stiff to look at*, not *input locked*; a day
  went to un-locking input that was never locked.
- **When a pose is rejected twice, change the clip**, not the patch.
- **Read every use of a member when its meaning changes.** A line left behind is worse than a wrong one.

## Keep the agent's work checkable

- Scripts, not clicks: every asset can be rebuilt and every change re-run.
- Fixed-step films and report files: the agent can read its own results and so can you.
- Commits at checkpoints, tags for approved versions.
- Long jobs in the background, the PC still usable: hidden windows, off-screen rendering, no keyboard focus stolen.
- The agent never closes the person's open editor or game, never commits paid packs, never types passwords.
