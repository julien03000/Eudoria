"""Retouches the Epic avatar content after tools/dev/setup-avatars.ps1 copied it (plan 2.3, step 3, decision D3).

The Epic files stay out of git (ADR-0009): their retouches are redone by this script at every set-up, never committed.
Run by tools/dev/setup-avatars.ps1, or by hand with the editor's Python commandlet (editor closed):
    UnrealEditor-Cmd.exe <repo>/unreal/Eudoria.uproject -run=pythonscript
        -script="<repo>/unreal/Scripts/retouch_avatar_content.py" -unattended -nullrhi -nosplash
Environment: EUDORIA_RETOUCH_REPORT = JSON report file (default: unreal/Saved/retouch_avatar_content.json).

Retouches (a second run changes nothing and saves nothing):
  1. Hair: every group of every groom of the avatar content uses the "Angular Springs" solver. "Cosserat Rods", the
     solver of Epic's afro, explodes in 5.8 (ADR-0009, condition C7).
  2. Skeletons: the MetaHuman body skeleton accepts the animations of the mannequin skeleton (locomotion of 1.7). Its
     preview mesh is pinned to the body: left to the engine, it is "the first compatible mesh found", which changes
     from one run to the next, and so would the saved file (setup-avatars.ps1 checks its SHA-1).
Not here yet: the identity morphs without the neck, which need the faces made with MetaHuman Creator (plan 2.3).
"""
import json
import os

import unreal

GROOM_ROOTS = ["/Game/MetaHumans"]
ALLOWED_SOLVER = unreal.GroomNiagaraSolvers.ANGULAR_SPRINGS
COMPATIBLE_SKELETONS = {
    # skeleton that plays the animations -> skeletons whose animations it accepts
    "/Game/MetaHumans/Common/Female/Medium/NormalWeight/Body/metahuman_base_skel": [
        "/Game/Characters/Mannequins/Meshes/SK_Mannequin",
    ],
}
PREVIEW_MESHES = {
    "/Game/MetaHumans/Common/Female/Medium/NormalWeight/Body/metahuman_base_skel": "/Game/MetaHumans/Body/SKM_MH_Female_BodyMesh",
}

REPORT = os.environ.get("EUDORIA_RETOUCH_REPORT") or os.path.join(
    unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "retouch_avatar_content.json")

report = {"changed": [], "unchanged": [], "errors": []}


def save(asset, what):
    if unreal.EditorAssetLibrary.save_loaded_asset(asset, False):
        report["changed"].append(what)
    else:
        report["errors"].append("could not save " + asset.get_path_name())


def retouch_grooms():
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    registry.search_all_assets(True)
    groom_filter = unreal.ARFilter(class_paths=[unreal.TopLevelAssetPath("/Script/HairStrandsCore", "GroomAsset")],
                                   package_paths=GROOM_ROOTS, recursive_paths=True)
    for data in sorted(registry.get_assets(groom_filter), key=lambda d: str(d.package_name)):
        groom = data.get_asset()
        groups = list(groom.get_editor_property("hair_groups_physics"))
        changed = []
        for index, group in enumerate(groups):
            settings = group.get_editor_property("solver_settings")
            solver = settings.get_editor_property("niagara_solver")
            if solver != ALLOWED_SOLVER:
                settings.set_editor_property("niagara_solver", ALLOWED_SOLVER)
                group.set_editor_property("solver_settings", settings)
                groups[index] = group
                changed.append("group %d: %s -> %s" % (index, solver.name, ALLOWED_SOLVER.name))
        name = str(data.package_name)
        if changed:
            groom.set_editor_property("hair_groups_physics", groups)
            save(groom, "%s (%s)" % (name, "; ".join(changed)))
        else:
            report["unchanged"].append("%s (%d group(s), all %s)" % (name, len(groups), ALLOWED_SOLVER.name))


def retouch_skeletons():
    for skeleton_path, accepted_paths in sorted(COMPATIBLE_SKELETONS.items()):
        skeleton = unreal.load_asset(skeleton_path)
        if not skeleton:
            report["errors"].append("skeleton not found: " + skeleton_path)
            continue
        compatible = list(skeleton.get_editor_property("compatible_skeletons"))
        known = {c.get_path_name() for c in compatible if c}
        added = []
        for accepted_path in accepted_paths:
            accepted = unreal.load_asset(accepted_path)
            if not accepted:
                report["errors"].append("skeleton not found: " + accepted_path)
            elif accepted.get_path_name() not in known:
                compatible.append(accepted)
                added.append(accepted_path)
        if added:
            skeleton.set_editor_property("compatible_skeletons", compatible)
        changes = ["compatible + " + ", ".join(added)] if added else []
        preview_path = PREVIEW_MESHES.get(skeleton_path)
        if preview_path:
            preview = unreal.load_asset(preview_path)
            current = unreal.EudoriaAvatarEditorLibrary.get_skeleton_preview_mesh(skeleton)
            if not preview:
                report["errors"].append("preview mesh not found: " + preview_path)
            elif not current or current.get_path_name() != preview.get_path_name():
                if unreal.EudoriaAvatarEditorLibrary.set_skeleton_preview_mesh(skeleton, preview):
                    changes.append("preview mesh %s -> %s" % (current.get_path_name() if current else "none", preview_path))
                else:
                    report["errors"].append("could not set the preview mesh %s of %s" % (preview_path, skeleton_path))
        if changes:
            save(skeleton, "%s (%s)" % (skeleton_path, "; ".join(changes)))
        else:
            report["unchanged"].append("%s (already compatible with %s, preview mesh %s)"
                                       % (skeleton_path, ", ".join(accepted_paths), preview_path))


try:
    retouch_grooms()
    retouch_skeletons()
except Exception as error:  # reported, never hidden: the caller fails on any error
    report["errors"].append("%s: %s" % (type(error).__name__, error))

with open(REPORT, "w", encoding="utf-8") as stream:
    json.dump(report, stream, indent=1)
unreal.log("retouch_avatar_content: %d changed, %d unchanged, %d error(s) -> %s"
           % (len(report["changed"]), len(report["unchanged"]), len(report["errors"]), REPORT))
