"""Creates or updates Eudoria's customizable object CO_Eudoria (plan 2.3, step 4, decision D1), then compiles it and
lists its parameters.

CO_Eudoria is OUR asset, in the repository (Git LFS, lockable): a copy of the Mutable object of Epic's "Mutable Sample"
(allowed by the Fab licence in a private repository, plan 2.3, section 3 ter). The Epic meshes, textures and materials it
uses stay out of the repository (tools/dev/setup-avatars.ps1). Run with the editor closed:
    UnrealEditor-Cmd.exe <repo>/unreal/Eudoria.uproject -run=pythonscript
        -script="<repo>/unreal/Scripts/make_customizable_object.py" -unattended -nullrhi -nosplash
Environment: EUDORIA_CO_REPORT = JSON report file (default: unreal/Saved/make_customizable_object.json).

Steps (a second run changes nothing and saves nothing):
  1. Copy Epic's object to /Game/Avatars/CO_Eudoria if it does not exist yet (never overwritten afterwards).
  2. Real-time morph targets on: needed to blend faces in game (ADR-0009).
  3. Compile, and report the parameters (name, type, values).
"""
import json
import os
import time

import unreal

EPIC_OBJECT = "/Game/Showcase/COs/MetaHuman/CO_MH_Female"
OUR_OBJECT = "/Game/Avatars/CO_Eudoria"
FACE_MESH = "SKM_MH_Female_FaceMesh"

REPORT = os.environ.get("EUDORIA_CO_REPORT") or os.path.join(
    unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "make_customizable_object.json")
report = {"object": OUR_OBJECT, "saved": [], "errors": []}


def save(asset, why):
    if unreal.EditorAssetLibrary.save_loaded_asset(asset, False):
        report["saved"].append(why)
    else:
        report["errors"].append("could not save %s (%s)" % (asset.get_path_name(), why))


def parameters(customizable_object):
    result = []
    for index in range(customizable_object.get_parameter_count()):
        name = customizable_object.get_parameter_name(index)
        kind = customizable_object.get_parameter_type_by_name(name)
        entry = {"name": name, "type": str(kind).split(".")[-1].rstrip(">").split(":")[0]}
        values = customizable_object.get_enum_parameter_num_values(name)
        if values > 0:
            entry["values"] = [customizable_object.get_enum_parameter_value(name, i) for i in range(values)]
        result.append(entry)
    return result


def main():
    if unreal.EditorAssetLibrary.does_asset_exist(OUR_OBJECT):
        report["created"] = False
    else:
        if not unreal.EditorAssetLibrary.duplicate_asset(EPIC_OBJECT, OUR_OBJECT):
            report["errors"].append("could not copy %s to %s" % (EPIC_OBJECT, OUR_OBJECT))
            return
        report["created"] = True
        save(unreal.load_asset(OUR_OBJECT), "copied from " + EPIC_OBJECT)
    customizable_object = unreal.load_asset(OUR_OBJECT)

    changed, morphs = unreal.EudoriaAvatarEditorLibrary.enable_real_time_morphs(customizable_object, FACE_MESH)
    report["real_time_morphs"] = morphs
    if changed < 0:
        report["errors"].append("real-time morphs: " + morphs)
        return
    if changed > 0:
        save(customizable_object, "real-time morphs on (%d setting(s))" % changed)

    params = unreal.CompileParams()
    params.set_editor_property("async_", False)
    params.set_editor_property("skip_if_not_out_of_date", False)
    start = time.time()
    customizable_object.compile(params)
    report["compile_seconds"] = round(time.time() - start, 1)
    report["compiled"] = customizable_object.is_compiled()
    if not report["compiled"]:
        report["errors"].append("compilation failed (see the log)")
        return
    report["parameters"] = parameters(customizable_object)


try:
    main()
except Exception as error:  # reported, never hidden
    report["errors"].append("%s: %s" % (type(error).__name__, error))

with open(REPORT, "w", encoding="utf-8") as stream:
    json.dump(report, stream, indent=1)
unreal.log("make_customizable_object: saved %d, %d error(s) -> %s" % (len(report["saved"]), len(report["errors"]), REPORT))
