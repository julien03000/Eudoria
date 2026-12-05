"""Makes MetaHuman faces from Epic's presets with MetaHuman Creator (plan 2.3, decision D4: the 29 presets).

Output OUT of the repository (ADR-0009): /Game/AvatarFaces/ (git-ignored), on this PC only.
For each preset: copy to /Game/AvatarFaces/Characters/MHC_<Name>, automatic rig "joints only" and 2K textures from
Epic's online service (the owner's Epic account must be signed in: the first request opens Epic's sign-in portal,
where the OWNER types his credentials himself), then build ("Cinematic" pipeline, "Medium" quality) to
/Game/AvatarFaces/Built/<Name> (shared files in /Game/AvatarFaces/Built/Common).

The build needs the FULL editor (in a commandlet the Texture Graph cannot bake the textures, plan 2.1 section 13.7):
    UnrealEditor.exe <repo>/unreal/Eudoria.uproject -ExecCmds="py <repo>/unreal/Scripts/build_faces.py"
Environment:
    EUDORIA_FACES         presets to make, comma-separated (required, e.g. "Ada" or "Ada,Vivian")
    EUDORIA_FACES_STEPS   "rig" (copy + rig only: used to sign in) or "all" (default)
    EUDORIA_FACES_ROOT    content folder (default /Game/AvatarFaces)
    EUDORIA_FACES_REPORT  JSON report (default unreal/Saved/build_faces.json)
    EUDORIA_FACES_QUIT    "1": close the editor at the end
A face already built is skipped (a second run changes nothing); delete its folders to make it again.
"""
import json
import os
import time

import unreal

PRESETS = "/MetaHumanCharacter/Optional/Presets"
ROOT = os.environ.get("EUDORIA_FACES_ROOT", "/Game/AvatarFaces").rstrip("/")
STEPS = os.environ.get("EUDORIA_FACES_STEPS", "all")
REPORT = os.environ.get("EUDORIA_FACES_REPORT") or os.path.join(
    unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "build_faces.json")

assets = unreal.EditorAssetLibrary
subsystem = unreal.get_editor_subsystem(unreal.MetaHumanCharacterEditorSubsystem)
report = {"steps": STEPS, "root": ROOT, "faces": {}, "errors": []}


def built_folder(name):
    return "%s/Built/%s" % (ROOT, name)


def make_face(name):
    entry = report["faces"].setdefault(name, {})
    start = time.time()
    source = "%s/%s" % (PRESETS, name)
    target = "%s/Characters/MHC_%s" % (ROOT, name)
    if STEPS == "all" and assets.does_directory_have_assets(built_folder(name), True):
        entry["skipped"] = "already built (delete %s and %s to make it again)" % (built_folder(name), target)
        return
    character = assets.load_asset(target) if assets.does_asset_exist(target) else assets.duplicate_asset(source, target)
    if not character:
        raise RuntimeError("could not copy " + source)
    if not subsystem.try_add_object_to_edit(character):
        raise RuntimeError("MetaHuman Creator cannot edit " + target)
    try:
        # The rig state is not readable from Python: "can build" (rig AND textures) is checked before the build.
        if not subsystem.can_build_meta_human(character, False):
            rig = unreal.MetaHumanCharacterAutoRiggingRequestParams()
            rig.blocking = True
            rig.report_progress = False
            rig.rig_type = unreal.MetaHumanRigType.JOINTS_ONLY
            t = time.time()
            subsystem.request_auto_rigging(character, rig)
            entry["rig_seconds"] = round(time.time() - t, 1)
        if STEPS == "all":
            textures = unreal.MetaHumanCharacterTextureRequestParams()
            textures.blocking = True
            textures.report_progress = False
            t = time.time()
            subsystem.request_texture_sources(character, textures)
            entry["textures_seconds"] = round(time.time() - t, 1)
            entry["ready_to_build"] = subsystem.can_build_meta_human(character, True)
            if not entry["ready_to_build"]:
                raise RuntimeError("rig or textures missing (Epic sign-in refused or service unavailable? see the log)")
            build = unreal.MetaHumanCharacterEditorBuildParameters()
            build.pipeline_type = unreal.MetaHumanDefaultPipelineType.CINEMATIC
            build.pipeline_quality = unreal.MetaHumanQualityLevel.MEDIUM
            build.absolute_build_path = built_folder(name)
            build.common_folder_path = "%s/Built/Common" % ROOT
            build.enable_wardrobe_item_validation = False
            t = time.time()
            try:
                subsystem.build_meta_human(character=character, params=build)
            except RuntimeError as messages:
                # Epic's build logs errors while copying its Control Rigs ("Cannot break link ...") and Python turns
                # them into an exception, although the build succeeds (2026-12-05). Kept as warnings; the real
                # check is the built folder below.
                entry["build_warnings"] = str(messages).count("RuntimeError") + 1
                entry["build_warning_first"] = str(messages).splitlines()[0][:300]
            entry["build_seconds"] = round(time.time() - t, 1)
    finally:
        if subsystem.is_object_added_for_editing(character):
            subsystem.remove_object_to_edit(character)
        # Always save: unsaved assets are lost, and the editor then waits on a "save changes?" question at exit.
        assets.save_loaded_asset(character, False)
        unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    if STEPS == "all":
        entry["built"] = assets.does_directory_have_assets(built_folder(name), True)
        if not entry["built"]:
            raise RuntimeError("build produced nothing in " + built_folder(name))
    entry["seconds"] = round(time.time() - start, 1)


names = [n.strip() for n in os.environ.get("EUDORIA_FACES", "").split(",") if n.strip()]
if not names:
    report["errors"].append("EUDORIA_FACES is empty")
for face in names:
    try:
        make_face(face)
    except Exception as error:  # reported, never hidden; the next faces still run
        report["faces"].setdefault(face, {})["error"] = "%s: %s" % (type(error).__name__, error)
        report["errors"].append(face)

with open(REPORT, "w", encoding="utf-8") as stream:
    json.dump(report, stream, indent=1)
unreal.log("build_faces: %d face(s), %d error(s) -> %s" % (len(names), len(report["errors"]), REPORT))
if os.environ.get("EUDORIA_FACES_QUIT") == "1":
    unreal.SystemLibrary.quit_editor()
