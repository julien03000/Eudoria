"""Captures for the avatar boards of plan 2.3 (workshop tool: nothing it makes goes into the repository).

Two modes (EUDORIA_BOARD_MODE):
  "morphs"  the identity morphs (make_identity_morphs.py) on the avatar's head, next to the faces as Epic made them:
            for each face, "<Name>_made" (the built MetaHuman) and "<Name>_morph" (Epic's sample head + body, morph
            ID_<Name> at 100 %), plus "base" (no morph) and mixes in the style of the 2.1 prototype board. A side view
            ("_profil") shows the neck seam.
  "bodies"  the built MetaHumans in full, front and side ("<Name>_corps_face", "<Name>_corps_profil"), to compare bodies.
Shots: PNG files in EUDORIA_BOARD_OUT (default unreal/Saved/AvatarBoards/<mode>), assembled by
tools/avatars/compose-board.ps1. The level is a throwaway in /Game/AvatarFaces/Boards (git-ignored workshop folder).

Needs the FULL editor and a play-in-editor session (morph weights are applied by the running game):
    UnrealEditor.exe <repo>/unreal/Eudoria.uproject -ExecCmds="py <repo>/unreal/Scripts/capture_avatar_boards.py"
Environment: EUDORIA_BOARD_MODE, EUDORIA_BOARD_FACES (comma-separated, default: every face made),
EUDORIA_BOARD_MIXES ("Ada:40+Vivian:30+Kelvin:30;..." morph mixes, "morphs" mode), EUDORIA_BOARD_OUT,
EUDORIA_BOARD_QUIT ("1": close the editor at the end). Report: <out>/capture.json.
"""
import glob
import json
import os
import re
import shutil
import time

import unreal

ROOT = "/Game/AvatarFaces"
HEAD = ROOT + "/Morphs/SKM_FaceIdentity"
BODY = "/Game/MetaHumans/Body/SKM_MH_Female_BodyMesh"
LEVEL = ROOT + "/Boards/L_Boards"
MODE = os.environ.get("EUDORIA_BOARD_MODE", "morphs")
SAVED = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir())
OUT = os.environ.get("EUDORIA_BOARD_OUT") or os.path.join(SAVED, "AvatarBoards", MODE)
SHOT_DIR = os.path.join(SAVED, "Screenshots", "WindowsEditor")
SPACING = 400.0
assets = unreal.EditorAssetLibrary
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
log = {"mode": MODE, "out": OUT, "shots": [], "missed": [], "errors": []}
os.makedirs(OUT, exist_ok=True)
for old in glob.glob(os.path.join(OUT, "*.png")):
    os.remove(old)


def flush():
    with open(os.path.join(OUT, "capture.json"), "w", encoding="utf-8") as stream:
        json.dump(log, stream, indent=1, default=str)


def morph_name(face):
    return "ID_" + re.sub(r"[^A-Za-z0-9]", "", face)


def blueprint(face):
    return "%s/Built/%s/MHC_%s/BP_MHC_%s" % (ROOT, face, face, face)


def made_faces():
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    registry.search_all_assets(True)
    return sorted(m.group(1) for d in registry.get_assets_by_path(ROOT + "/Built", True)
                  for m in [re.fullmatch(r"BP_MHC_(.+)", str(d.asset_name))] if m)


faces = [n.strip() for n in os.environ.get("EUDORIA_BOARD_FACES", "").split(",") if n.strip()] or made_faces()
mixes = []
for text in [t for t in os.environ.get("EUDORIA_BOARD_MIXES", "").split(";") if t.strip()]:
    parts = [p.split(":") for p in text.split("+")]
    if all(name in faces for name, _ in parts):
        mixes.append([(name, float(weight) / 100.0) for name, weight in parts])
log["faces"] = faces
log["mixes"] = [[list(p) for p in mix] for mix in mixes]

# Throwaway level: the default template (sky, sun, floor), a game mode that only spawns a hidden default pawn.
try:
    perf = unreal.get_default_object(unreal.EditorPerformanceSettings)
    perf.set_editor_property("throttle_cpu_when_not_foreground", False)   # keep rendering when not in front
except Exception as error:
    log["errors"].append("throttle: %s" % error)
if assets.does_asset_exist(LEVEL):
    assets.delete_asset(LEVEL)
levels.new_level_from_template(LEVEL, "/Engine/Maps/Templates/Template_Default")
unreal.EditorLevelLibrary.get_editor_world().get_world_settings().set_editor_property("default_game_mode", unreal.GameModeBase)


def spawn(cls, location):
    return actors_sub.spawn_actor_from_class(cls, location, unreal.Rotator(0, 0, 0))


def spawn_mesh(mesh_path, location):
    actor = spawn(unreal.SkeletalMeshActor, location)
    actor.skeletal_mesh_component.set_skeletal_mesh_asset(unreal.load_asset(mesh_path))
    return actor


# Row of subjects along Y; each subject: (key, editor actor names, kind).
subjects = []
x = 0
if MODE == "morphs":
    head = spawn_mesh(HEAD, unreal.Vector(0, 0, 0))
    body = spawn_mesh(BODY, unreal.Vector(0, 0, 0))
    subjects.append(("head", [head.get_name(), body.get_name()], "head"))
    for face in faces:
        x += 1
        made = spawn(assets.load_blueprint_class(blueprint(face)), unreal.Vector(0, x * SPACING, 0))
        subjects.append((face, [made.get_name()], "made"))
else:
    for face in faces:
        made = spawn(assets.load_blueprint_class(blueprint(face)), unreal.Vector(0, x * SPACING, 0))
        subjects.append((face, [made.get_name()], "made"))
        x += 1
camera = spawn(unreal.CameraActor, unreal.Vector(300, 0, 160))
camera.camera_component.set_editor_property("constrain_aspect_ratio", False)
light = spawn(unreal.RectLight, unreal.Vector(0, 0, 300))
light.rect_light_component.set_editor_property("intensity", 40.0)
light.rect_light_component.set_editor_property("source_width", 80.0)
light.rect_light_component.set_editor_property("source_height", 80.0)
light.rect_light_component.set_editor_property("attenuation_radius", 1000.0)
names = {"camera": camera.get_name(), "light": light.get_name()}
levels.save_current_level()

# Shot list: (file name, subject key, morph weights {morph: weight}, view)
shots = []
if MODE == "morphs":
    for view in ("face", "profil"):
        shots.append(("base_%s" % view, "head", {}, view))
        for face in faces:
            shots.append(("%s_made_%s" % (face, view), face, None, view))
            shots.append(("%s_morph_%s" % (face, view), "head", {morph_name(face): 1.0}, view))
        for index, mix in enumerate(mixes):
            label = "-".join("%s%d" % (name, round(weight * 100)) for name, weight in mix)
            shots.append(("mix%d_%s_%s" % (index, label, view), "head", {morph_name(n): w for n, w in mix}, view))
else:
    for face in faces:
        for view in ("corps_face", "corps_profil"):
            shots.append(("%s_%s" % (face, view), face, None, view))
log["planned"] = len(shots)
flush()

all_morphs = [morph_name(face) for face in faces]
state = {"index": -1, "wait": 150, "phase": "bind", "start": time.time(), "world": None, "before": set()}
bound = {}


def bind():
    world = editor.get_game_world()
    if world is None:
        return False
    by_name = {a.get_name(): a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)}
    for key, actor_names, kind in subjects:
        components = []
        for actor_name in actor_names:
            actor = by_name.get(actor_name)
            if actor:
                components += list(actor.get_components_by_class(unreal.SkeletalMeshComponent))
        bound[key] = components
    controller = unreal.GameplayStatics.get_player_controller(world, 0)
    controller.set_view_target_with_blend(by_name[names["camera"]], 0.0)
    pawn = controller.get_controlled_pawn()
    if pawn:
        pawn.set_actor_hidden_in_game(True)
    for command in ("DisableAllScreenMessages", "r.SkinCache.Mode 1"):
        unreal.SystemLibrary.execute_console_command(world, command)
    state.update(world=world, camera=by_name[names["camera"]], light=by_name[names["light"]])
    return True


def face_component(key):
    for component in bound.get(key, []):
        mesh = component.get_skeletal_mesh_asset()
        if mesh and "Face" in mesh.get_name():
            return component
    return None


def aim(key, view):
    components = bound[key]
    face = face_component(key)
    owner = components[0].get_owner()
    facing = owner.get_actor_right_vector()      # MetaHumans face the actor's +Y
    side = owner.get_actor_forward_vector()
    if view.startswith("corps"):
        target = owner.get_actor_location() + unreal.Vector(0, 0, 95)
        distance, fov = 420.0, 30.0
    else:
        head = face.get_socket_location("head")
        target = unreal.Vector(head.x, head.y, head.z + 2.0) + facing * 4.0
        distance, fov = 165.0, 22.0
    direction = side if view.endswith("profil") else facing
    location = target + direction * distance
    state["camera"].camera_component.set_editor_property("field_of_view", fov)
    state["camera"].set_actor_location_and_rotation(location, unreal.MathLibrary.find_look_at_rotation(location, target), False, False)
    other = facing if view.endswith("profil") else side
    lamp = target + (direction * 0.85 + other * 0.5) * 120 + unreal.Vector(0, 0, 45)
    state["light"].set_actor_location_and_rotation(lamp, unreal.MathLibrary.find_look_at_rotation(lamp, target), False, False)


def set_morphs(key, morphs):
    face = face_component(key)
    if face is None or morphs is None:
        return
    for name in all_morphs:
        face.set_morph_target(name, morphs.get(name, 0.0), False)


def finish():
    log["seconds"] = round(time.time() - state["start"], 1)
    flush()
    unreal.unregister_slate_post_tick_callback(handle)
    try:
        levels.editor_request_end_play()
    except Exception:
        pass
    if os.environ.get("EUDORIA_BOARD_QUIT") == "1":
        unreal.SystemLibrary.quit_editor()


def pngs():
    return set(glob.glob(os.path.join(SHOT_DIR, "*.png")))


def tick(delta):
    try:
        if state["wait"] > 0:
            state["wait"] -= 1
            return
        if state["phase"] == "bind":
            if not bind():
                state["wait"] = 10
                return
            log["bound"] = {k: len(v) for k, v in bound.items()}
            flush()
            state["phase"], state["wait"] = "next", 120
        elif state["phase"] == "next":
            state["index"] += 1
            if state["index"] >= len(shots):
                finish()
                return
            name, key, morphs, view = shots[state["index"]]
            set_morphs(key, morphs)
            aim(key, view)
            state["phase"], state["wait"] = "shoot", 40
        elif state["phase"] == "shoot":
            state["before"] = pngs()
            unreal.SystemLibrary.execute_console_command(state["world"], "HighResShot 900x900")
            state["phase"], state["wait"], state["tries"] = "collect", 5, 0
        elif state["phase"] == "collect":
            new = pngs() - state["before"]
            if new:
                time.sleep(0.2)
                shutil.move(max(new, key=os.path.getmtime), os.path.join(OUT, shots[state["index"]][0] + ".png"))
                log["shots"].append(shots[state["index"]][0])
                state["phase"], state["wait"] = "next", 2
            else:
                state["tries"] += 1
                state["wait"] = 5
                if state["tries"] > 60:
                    log["missed"].append(shots[state["index"]][0])
                    state["phase"] = "next"
    except Exception as error:
        log["errors"].append("%s: %s" % (type(error).__name__, error))
        flush()
        state["phase"], state["wait"] = "next", 2
        if len(log["errors"]) > 20:
            finish()


handle = unreal.register_slate_post_tick_callback(tick)
levels.editor_request_begin_play()
