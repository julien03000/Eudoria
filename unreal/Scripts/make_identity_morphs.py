"""Identity morphs without the neck (plan 2.3, ADR-0009): one morph target "ID_<Name>" per face made by build_faces.py.

A morph moves the vertices of the avatar's face mesh (Epic's SKM_MH_Female_FaceMesh, the "Head" of the Mutable object)
to the shape of a made face, so that faces can be blended in game. The NECK must not move: it is shared with the body,
and a moved neck opens a seam. Per vertex, the move is scaled by (1 - its skin weight on the neck / spine / clavicle
bones), and by a smooth ramp from 0 on the SEAM (the open edge at the bottom of the neck, where the body joins) to 1 at
SEAM_RAMP_CM from it: the seam does not move at all, nor a vertex skinned (>= 99.9 %) to those bones. (The 2.1 prototype
only had the weight factor; measured on 2026-12-05, the seam's weights are 0.63 to 1.0, so the seam moved.) The made face
is first aligned on the neck vertices (made faces sit a few cm apart from the base).

Output (OUT of the repository, git-ignored): the morphs are written to a COPY of Epic's face mesh in the workshop folder,
/Game/AvatarFaces/Morphs/SKM_FaceIdentity; Epic's own file is never modified here (where the morphs finally go is a
decision of the owner, plan 2.3 section 9.13).

Proof: after saving, every morph is measured on the saved asset by C++ (EudoriaAvatarEditorLibrary.MeasureMorphTarget,
from the deltas actually stored): largest move of the seam and of the pure-neck vertices (both must be 0), of the band, of the
face. A control morph that moves EVERY vertex by 1 cm is measured first on a throwaway copy: the measure must see the
neck move (test of the test), and the copy is deleted.

Replayable: a second run rewrites the same morphs (same measures). Run in the editor (no PIE needed), editor closed:
    UnrealEditor-Cmd.exe <repo>/unreal/Eudoria.uproject -run=pythonscript
        -script="<repo>/unreal/Scripts/make_identity_morphs.py" -unattended -nosplash
Environment:
    EUDORIA_MORPHS_FACES   faces, comma-separated (default: every face made in /Game/AvatarFaces/Built)
    EUDORIA_MORPHS_REPORT  JSON report (default unreal/Saved/make_identity_morphs.json)
"""
import json
import math
import os
import re
import time

import unreal

FACES_ROOT = "/Game/AvatarFaces"
SOURCE = "/Game/MetaHumans/Head/SKM_MH_Female_FaceMesh"
TARGET = FACES_ROOT + "/Morphs/SKM_FaceIdentity"
CHECK = FACES_ROOT + "/Morphs/_MeasureCheck"
PINNED_BONES = ["neck", "spine", "clavicle", "pelvis", "root"]
PINNED_WEIGHT = 0.999       # "pure neck" for the measure
ALIGN_WEIGHT = 0.95         # vertices used to align a made face on the base
PINNED_LIMIT_MM = 0.0       # largest move allowed for a pure-neck vertex or a seam vertex: none
SEAM_HEIGHT_CM = 15.0       # the seam = open-edge vertices less than this above the lowest point of the head
SEAM_RAMP_CM = 5.0          # distance from the seam over which the morph fades in
REPORT = os.environ.get("EUDORIA_MORPHS_REPORT") or os.path.join(
    unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "make_identity_morphs.json")

assets = unreal.EditorAssetLibrary
mesh_assets = unreal.GeometryScript_AssetUtils
queries = unreal.GeometryScript_MeshQueries
lists = unreal.GeometryScript_List
weights = unreal.GeometryScript_BoneWeights
measure_lib = unreal.EudoriaAvatarEditorLibrary
report = {"source": SOURCE, "target": TARGET, "pinned_bones": PINNED_BONES, "faces": {}, "errors": []}


def first(result, kind):
    """GeometryScript returns tuples whose order varies: pick the first item of the wanted type."""
    items = result if isinstance(result, tuple) else (result,)
    return next(item for item in items if isinstance(item, kind))


def read_lod(mesh, lod):
    dynamic = unreal.DynamicMesh()
    request = unreal.GeometryScriptMeshReadLOD()
    request.lod_index = lod
    result = mesh_assets.copy_mesh_from_skeletal_mesh(mesh, dynamic, unreal.GeometryScriptCopyMeshFromAssetOptions(), request)
    if "FAILURE" in str(result).upper():
        raise RuntimeError("cannot read LOD %d of %s" % (lod, mesh.get_path_name()))
    dynamic = first(result, unreal.DynamicMesh) if isinstance(result, tuple) else dynamic
    positions = list(lists.convert_vector_list_to_array(first(queries.get_all_vertex_positions(dynamic, True), unreal.GeometryScriptVectorList)))
    return dynamic, positions


def lod_count(mesh):
    return unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem).get_lod_count(mesh)


def pinned_share(dynamic, count):
    bones = first(weights.get_all_bones_info(dynamic), (list, unreal.Array))
    pinned = {info.index for info in bones if str(info.name).lower().startswith(tuple(PINNED_BONES))}
    shares = []
    for vertex in range(count):
        found = first(weights.get_vertex_bone_weights(dynamic, vertex), (list, unreal.Array))
        total = sum(w.weight for w in found) or 1.0
        shares.append(min(1.0, sum(w.weight for w in found if w.bone_index in pinned) / total))
    return shares


def find_seam(dynamic, positions):
    """Vertices of the open edge at the bottom of the neck (the head's other open edges are much higher: eyes, mouth)."""
    selection = first(unreal.GeometryScript_MeshSelection.select_mesh_boundary_edges(dynamic), unreal.GeometryScriptMeshSelection)
    converted = unreal.GeometryScript_MeshSelection.convert_mesh_selection_to_index_list(
        dynamic, selection, convert_to_type=unreal.GeometryScriptIndexType.VERTEX)
    boundary = list(lists.convert_index_list_to_array(first(converted, unreal.GeometryScriptIndexList)))
    lowest = min(p.z for p in positions)
    return [i for i in boundary if positions[i].z < lowest + SEAM_HEIGHT_CM]


def seam_ramp(positions, seam):
    """0 on the seam, 1 from SEAM_RAMP_CM away, smooth in between."""
    points = [(positions[i].x, positions[i].y, positions[i].z) for i in seam]
    ramp = []
    for p in positions:
        distance = math.sqrt(min((p.x - a) ** 2 + (p.y - b) ** 2 + (p.z - c) ** 2 for a, b, c in points))
        t = min(1.0, distance / SEAM_RAMP_CM)
        ramp.append(t * t * (3.0 - 2.0 * t))
    return ramp


def write_morph(dynamic, mesh, name, positions, lod):
    unreal.GeometryScript_MeshEdits.set_all_mesh_vertex_positions(dynamic, lists.convert_array_to_vector_list(positions))
    options = unreal.GeometryScriptCopyMorphTargetToAssetOptions()
    options.overwrite_existing_target = True
    options.emit_transaction = False
    target_lod = unreal.GeometryScriptMeshWriteLOD()
    target_lod.lod_index = lod
    result = mesh_assets.copy_morph_target_to_skeletal_mesh(dynamic, mesh, name, options, target_lod)
    return "SUCCESS" in str(result).upper()


def measure(mesh, name, lod, seam_positions):
    ok, result, error = None, unreal.EudoriaMorphMeasure(), ""
    out = measure_lib.measure_morph_target(mesh, name, lod, PINNED_BONES, PINNED_WEIGHT, seam_positions)
    if isinstance(out, tuple):
        ok = out[0]
        result = next((x for x in out if isinstance(x, unreal.EudoriaMorphMeasure)), result)
        error = next((x for x in out if isinstance(x, str)), "")
    else:
        ok = out
    if not ok:
        raise RuntimeError("measure %s LOD %d: %s" % (name, lod, error))
    mm = lambda cm: round(10.0 * cm, 3)
    return {"vertices": result.vertices, "moved": result.moved_vertices, "max_mm": mm(result.max_delta),
            "pinned_vertices": result.pinned_vertices, "pinned_max_mm": mm(result.pinned_max_delta),
            "band_vertices": result.band_vertices, "band_max_mm": mm(result.band_max_delta),
            "seam_vertices": result.watched_vertices, "seam_max_mm": mm(result.watched_max_delta)}


def morph_name(face):
    return "ID_" + re.sub(r"[^A-Za-z0-9]", "", face)


def made_faces():
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    registry.search_all_assets(True)
    found = []
    for data in registry.get_assets_by_path(FACES_ROOT + "/Built", True):
        match = re.fullmatch(r"SKM_MHC_(.+)_FaceMesh", str(data.asset_name))
        if match:
            found.append(match.group(1))
    return sorted(found)


def control_check():
    """Test of the test: a morph moving every vertex by 1 cm must show a 10 mm move on the pinned neck vertices."""
    if assets.does_asset_exist(CHECK):
        assets.delete_asset(CHECK)
    copy = assets.duplicate_asset(SOURCE, CHECK)
    try:
        dynamic, positions = read_lod(copy, 0)
        seam = [positions[i] for i in find_seam(dynamic, positions)]
        moved = [unreal.Vector(p.x, p.y, p.z + 1.0) for p in positions]
        if not write_morph(dynamic, copy, "Check_AllUp1cm", moved, 0):
            raise RuntimeError("control morph not written")
        result = measure(copy, "Check_AllUp1cm", 0, seam)
        report["control_check"] = result
        if not (result["pinned_vertices"] > 0 and abs(result["pinned_max_mm"] - 10.0) < 0.05 and result["moved"] == result["vertices"]
                and result["seam_vertices"] > 0 and abs(result["seam_max_mm"] - 10.0) < 0.05):
            raise RuntimeError("the measure does not see a moved neck: %s" % result)
    finally:
        assets.delete_asset(CHECK)


def main():
    start = time.time()
    names = [n.strip() for n in os.environ.get("EUDORIA_MORPHS_FACES", "").split(",") if n.strip()] or made_faces()
    report["requested"] = names
    if not names:
        raise RuntimeError("no face made in %s/Built (run build_faces.py first)" % FACES_ROOT)
    control_check()

    target = assets.load_asset(TARGET) if assets.does_asset_exist(TARGET) else assets.duplicate_asset(SOURCE, TARGET)
    base_lods = []
    for lod in range(lod_count(target)):
        dynamic, positions = read_lod(target, lod)
        seam = find_seam(dynamic, positions)
        if not seam:
            raise RuntimeError("no seam found on LOD %d of %s" % (lod, TARGET))
        base_lods.append({"dynamic": dynamic, "positions": positions, "shares": pinned_share(dynamic, len(positions)),
                          "seam": [positions[i] for i in seam], "ramp": seam_ramp(positions, seam)})
    report["base_lod_vertices"] = [len(b["positions"]) for b in base_lods]
    report["pure_neck_vertices_lod0"] = sum(1 for s in base_lods[0]["shares"] if s >= PINNED_WEIGHT)
    report["seam_vertices"] = [len(b["seam"]) for b in base_lods]

    written = []
    for face in names:
        entry = report["faces"].setdefault(face, {"morph": morph_name(face)})
        try:
            made = assets.load_asset("%s/Built/%s/MHC_%s/Face/SKM_MHC_%s_FaceMesh" % (FACES_ROOT, face, face, face))
            if not made:
                raise RuntimeError("face mesh not found (face not made?)")
            made_lods = {}
            for lod in range(lod_count(made)):
                made_lods[lod] = read_lod(made, lod)[1]
            offset = None
            entry["lods"] = {}
            for lod, base in enumerate(base_lods):
                count = len(base["positions"])
                # The base's LODs are a subset of the made face's (Epic's sample mesh drops some): match by vertex count.
                candidates = [l for l, p in sorted(made_lods.items()) if len(p) == count]
                if not candidates:
                    raise RuntimeError("no LOD of the made face has %d vertices (base LOD %d)" % (count, lod))
                made_positions = made_lods[candidates[0]]
                shares = base["shares"]
                if offset is None:
                    pure = [i for i in range(count) if shares[i] >= ALIGN_WEIGHT]
                    offset = [sum(getattr(made_positions[i], c) - getattr(base["positions"][i], c) for i in pure) / max(1, len(pure)) for c in "xyz"]
                    entry["offset_cm"] = [round(v, 2) for v in offset]
                new_positions = []
                for i in range(count):
                    free = 0.0 if shares[i] >= PINNED_WEIGHT else (1.0 - shares[i]) * base["ramp"][i]  # seam, pure neck: 0
                    b = base["positions"][i]
                    m = made_positions[i]
                    new_positions.append(unreal.Vector(b.x + free * (m.x - offset[0] - b.x), b.y + free * (m.y - offset[1] - b.y),
                                                       b.z + free * (m.z - offset[2] - b.z)))
                if not write_morph(base["dynamic"], target, entry["morph"], new_positions, lod):
                    raise RuntimeError("morph not written on LOD %d" % lod)
                entry["lods"][lod] = {"made_lod": candidates[0]}
            written.append(face)
        except Exception as error:  # reported, never hidden; the next faces still run
            entry["error"] = "%s: %s" % (type(error).__name__, error)
            report["errors"].append(face)

    report["saved"] = assets.save_loaded_asset(target, False)
    for face in written:
        entry = report["faces"][face]
        for lod in entry["lods"]:
            found = measure(target, entry["morph"], lod, base_lods[lod]["seam"])
            entry["lods"][lod].update(found)
            if found["pinned_max_mm"] > PINNED_LIMIT_MM or found["seam_max_mm"] > PINNED_LIMIT_MM or not found["seam_vertices"]:
                report["errors"].append("%s LOD %d: neck moves (pure neck %.3f mm, seam %.3f mm on %d vertices)" % (
                    face, lod, found["pinned_max_mm"], found["seam_max_mm"], found["seam_vertices"]))
    report["morphs_in_target"] = sorted(str(m) for m in target.get_all_morph_target_names())
    report["seconds"] = round(time.time() - start, 1)


try:
    main()
except Exception as error:
    report["errors"].append("%s: %s" % (type(error).__name__, error))
with open(REPORT, "w", encoding="utf-8") as stream:
    json.dump(report, stream, indent=1)
unreal.log("make_identity_morphs: %d error(s) -> %s" % (len(report["errors"]), REPORT))
