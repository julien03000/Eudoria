"""Measures the made MetaHumans, to compare bodies (plan 2.3, choice of the male body: the OWNER decides).

For each MetaHuman made by build_faces.py: total height (feet to top of the head), width with the arms (the A pose is the
same for every MetaHuman body), the NECK SHIFT (how far the seam of the made head, where its own body joins, is from the
seam of Epic's sample head that carries the identity morphs and never moves: same topology, vertex by vertex, after
taking out the mean offset that the skeleton absorbs; the
avatar's body must join the sample head there, so a large shift means a large refit of that body at the neck), and the
body mesh's vertex count next to the one of the body of Epic's sample
(SKM_MH_Female_BodyMesh, the body the garments of CO_Eudoria were made for).
Found on 2026-12-05: the made bodies have FEWER vertices (23,780 against 30,455) and stop at the collar, because the build
removes the parts of the body hidden under the default garment (shirt and shorts): a made body cannot be measured as a
bare body, nor used as the avatar body as it is (see plan 2.3, section 9.13).
Workshop tool, reads only. Run with the editor's Python commandlet (editor closed):
    UnrealEditor-Cmd.exe <repo>/unreal/Eudoria.uproject -run=pythonscript
        -script="<repo>/unreal/Scripts/measure_bodies.py" -unattended -nullrhi -nosplash
Environment: EUDORIA_BODIES_REPORT (default unreal/Saved/measure_bodies.json).
"""
import json
import os
import re

import unreal

ROOT = "/Game/AvatarFaces"
REFERENCE = "/Game/MetaHumans/Body/SKM_MH_Female_BodyMesh"
REFERENCE_HEAD = "/Game/MetaHumans/Head/SKM_MH_Female_FaceMesh"
SEAM_HEIGHT_CM = 15.0   # same rule as make_identity_morphs.py: open-edge vertices near the bottom of the head
REPORT = os.environ.get("EUDORIA_BODIES_REPORT") or os.path.join(
    unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "measure_bodies.json")


def read(mesh):
    dynamic = unreal.DynamicMesh()
    request = unreal.GeometryScriptMeshReadLOD()
    request.lod_index = 0
    result = unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(
        mesh, dynamic, unreal.GeometryScriptCopyMeshFromAssetOptions(), request)
    dynamic = next((x for x in (result if isinstance(result, tuple) else (result,)) if isinstance(x, unreal.DynamicMesh)), dynamic)
    found = unreal.GeometryScript_MeshQueries.get_all_vertex_positions(dynamic, True)
    vectors = next(x for x in (found if isinstance(found, tuple) else (found,)) if isinstance(x, unreal.GeometryScriptVectorList))
    return dynamic, [(p.x, p.y, p.z) for p in unreal.GeometryScript_List.convert_vector_list_to_array(vectors)]


def box(mesh):
    """(min, max, vertex count) of the mesh's LOD 0, in the mesh's space (Z up, the MetaHuman faces +Y)."""
    dynamic, points = read(mesh)
    bounds = unreal.GeometryScript_MeshQueries.get_mesh_bounding_box(dynamic)
    return bounds.min, bounds.max, len(points)


def head_seam():
    """Indices and positions of the seam vertices of the sample head (LOD 0)."""
    dynamic, points = read(unreal.load_asset(REFERENCE_HEAD))
    selection = next(x for x in unreal.GeometryScript_MeshSelection.select_mesh_boundary_edges(dynamic)
                     if isinstance(x, unreal.GeometryScriptMeshSelection))
    converted = unreal.GeometryScript_MeshSelection.convert_mesh_selection_to_index_list(
        dynamic, selection, convert_to_type=unreal.GeometryScriptIndexType.VERTEX)
    boundary = unreal.GeometryScript_List.convert_index_list_to_array(next(x for x in converted if isinstance(x, unreal.GeometryScriptIndexList)))
    lowest = min(p[2] for p in points)
    return {i: points[i] for i in boundary if points[i][2] < lowest + SEAM_HEIGHT_CM}, len(points)


def neck_shift(head):
    """Seam of the made head (its LOD with the sample head's vertex count) against the sample's: mean and largest, mm."""
    lods = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem).get_lod_count(head)
    for lod in range(lods):
        dynamic = unreal.DynamicMesh()
        request = unreal.GeometryScriptMeshReadLOD()
        request.lod_index = lod
        result = unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(
            head, dynamic, unreal.GeometryScriptCopyMeshFromAssetOptions(), request)
        dynamic = next(x for x in result if isinstance(x, unreal.DynamicMesh))
        if unreal.GeometryScript_MeshQueries.get_vertex_count(dynamic) != SEAM_COUNT:
            continue
        found = unreal.GeometryScript_MeshQueries.get_all_vertex_positions(dynamic, True)
        points = unreal.GeometryScript_List.convert_vector_list_to_array(next(x for x in found if isinstance(x, unreal.GeometryScriptVectorList)))
        # The skeleton moves the head with the body (height, posture): only the change of SHAPE of the seam needs a
        # refit, so the seam's mean offset is taken out first (and reported).
        offset = [sum(getattr(points[i], c) - SEAM[i][k] for i in SEAM) / len(SEAM) for k, c in enumerate("xyz")]
        shifts = [sum((getattr(points[i], c) - offset[k] - SEAM[i][k]) ** 2 for k, c in enumerate("xyz")) ** 0.5 for i in SEAM]
        return round(10.0 * sum(shifts) / len(shifts), 1), round(10.0 * max(shifts), 1), [round(v, 1) for v in offset]
    return None, None, None


def describe(body_path, head_path):
    body, head = unreal.load_asset(body_path), unreal.load_asset(head_path)
    if not body or not head:
        raise RuntimeError("missing " + (body_path if not body else head_path))
    body_min, body_max, vertices = box(body)
    _, head_max, _ = box(head)
    shift_mean, shift_max, offset = neck_shift(head)
    return {"height_cm": round(head_max.z - body_min.z, 1), "width_with_arms_cm": round(body_max.x - body_min.x, 1),
            "neck_shift_mean_mm": shift_mean, "neck_shift_max_mm": shift_max, "neck_offset_cm": offset, "body_vertices": vertices,
            "body_top_cm": round(body_max.z, 1)}


registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
faces = sorted(m.group(1) for d in registry.get_assets_by_path(ROOT + "/Built", True)
               for m in [re.fullmatch(r"SKM_MHC_(.+)_BodyMesh", str(d.asset_name))] if m)
SEAM, SEAM_COUNT = head_seam()
report = {"head_seam_vertices": len(SEAM), "reference": describe(REFERENCE, REFERENCE_HEAD), "bodies": {}, "errors": []}
for face in faces:
    try:
        folder = "%s/Built/%s/MHC_%s" % (ROOT, face, face)
        report["bodies"][face] = describe("%s/Body/SKM_MHC_%s_BodyMesh" % (folder, face), "%s/Face/SKM_MHC_%s_FaceMesh" % (folder, face))
    except Exception as error:
        report["errors"].append("%s: %s: %s" % (face, type(error).__name__, error))
with open(REPORT, "w", encoding="utf-8") as stream:
    json.dump(report, stream, indent=1)
unreal.log("measure_bodies: %d bodies, %d error(s) -> %s" % (len(report["bodies"]), len(report["errors"]), REPORT))
