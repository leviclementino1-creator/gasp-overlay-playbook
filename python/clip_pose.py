"""Writes bones of clips, frame by frame, to Saved/clip_pose.txt (component space, cm), plus each clip's curves.

    $env:CLIP_PATHS = "/Game/Packs/Sword/Idle,/Game/Characters/Anims/MM_Idle"   # asset paths, comma separated
    $env:CLIP_BONES = "root,pelvis,head,hand_r,foot_l,foot_r"
    $env:CLIP_RATE = "30"                                                       # samples a second
    & tools\run_python.ps1 -Project <.uproject> -Script python\clip_pose.py

The start of most questions about a pack: how fast it walks (root travel), which hand holds the weapon when, whether
the hips travel inside the capsule, where a blade is at its fastest.
"""
import os
import unreal

ext = unreal.AnimPoseExtensions
SPACE = unreal.AnimPoseSpaces.WORLD   # the clip's own component space (no actor)
paths = [p for p in os.environ.get("CLIP_PATHS", "").split(",") if p]
bones = [b for b in os.environ.get("CLIP_BONES", "root,pelvis,head,foot_l,foot_r").split(",") if b]
rate = float(os.environ.get("CLIP_RATE", "30"))
registry = unreal.AssetRegistryHelpers.get_asset_registry()
out = []
for path in paths:
    registry.scan_paths_synchronous([path.rsplit("/", 1)[0]], True)
    clip = unreal.EditorAssetLibrary.load_asset(path)
    if not clip:
        out.append("NOT FOUND " + path)
        continue
    length = clip.get_play_length()
    out.append("==== %s (%.2f s, root lock %s)" % (path, length, clip.get_editor_property("force_root_lock")))
    options = unreal.AnimPoseEvaluationOptions()
    frames = int(length * rate) + 1
    for i in range(frames):
        t = min(i / rate, max(0.0, length - 0.001))
        pose = ext.get_anim_pose_at_time(clip, t, options)
        line = "t %.3f" % t
        for bone in bones:
            p = ext.get_bone_pose(pose, bone, SPACE).translation
            line += " | %s %.1f %.1f %.1f" % (bone, p.x, p.y, p.z)
        out.append(line)
    curves = unreal.AnimationLibrary.get_animation_curve_names(clip, unreal.RawCurveTrackTypes.RCT_FLOAT)
    out.append("curves: " + ", ".join(str(c) for c in curves))

open(os.path.join(unreal.Paths.project_saved_dir(), "clip_pose.txt"), "w", encoding="utf-8").write("\n".join(out) + "\n")
unreal.log_warning("clip_pose: %d lines" % len(out))
