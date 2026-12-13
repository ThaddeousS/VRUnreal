"""Builds /Game/Maps/VRTestLevel. Run by Setup.ps1 inside the Unreal editor.

Also makes the template's game mode a child of the C++ AVRUnrealGameMode,
which spawns a keyboard-and-mouse pawn when no headset is active.

Starts from the VR template's own map, so lighting, player start, teleport
navigation and grabbable objects are kept, then adds a stack of physics blocks.
"""
import os
import unreal

DEST = "/Game/Maps/VRTestLevel"
GAME_MODE = "/Game/XRFramework/Blueprints/BP_XRGameMode"
BLOCK_CM = 25.0
assets = unreal.EditorAssetLibrary


def build():
    maps = [
        str(a.package_name)
        for a in unreal.AssetRegistryHelpers.get_asset_registry().get_assets_by_path("/Game/XRFramework", True)
        if str(a.asset_class_path.asset_name) == "World"
    ]
    if not maps:
        raise RuntimeError("No map found under /Game/XRFramework")
    source = next((m for m in maps if m.endswith("/L_XRTemplate")), maps[0])

    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not levels.new_level_from_template(DEST, source):
        raise RuntimeError(f"Could not create {DEST} from {source}")

    start = next((a for a in actors.get_all_level_actors() if isinstance(a, unreal.PlayerStart)), None)
    if start is None:
        raise RuntimeError("Template map has no PlayerStart")
    origin = start.get_actor_location()
    forward, right = start.get_actor_forward_vector(), start.get_actor_right_vector()
    # The player start pivot may be above the floor, so trace down to find it.
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    # Front right of the player: clear floor, away from the template's table.
    center = origin + forward * 150.0 + right * 250.0
    hit = unreal.SystemLibrary.line_trace_single(
        world, center + unreal.Vector(0, 0, 100), center - unreal.Vector(0, 0, 500),
        unreal.TraceTypeQuery.ECC_VISIBILITY, False, [], unreal.DrawDebugTrace.NONE, True)
    floor = hit.to_tuple()[4].z if hit else origin.z

    cube = assets.load_asset("/Engine/BasicShapes/Cube")
    for row in range(3):
        count = 3 - row
        for i in range(count):
            spot = center + right * ((i - (count - 1) / 2) * (BLOCK_CM + 2))
            spot.z = floor + BLOCK_CM * (row + 0.5)
            block = actors.spawn_actor_from_object(cube, spot, start.get_actor_rotation())
            block.set_actor_label(f"PhysicsBlock_{row}_{i}")
            block.set_actor_scale3d(unreal.Vector(1, 1, 1) * (BLOCK_CM / 100))
            mesh = block.static_mesh_component
            mesh.set_mobility(unreal.ComponentMobility.MOVABLE)
            mesh.set_collision_profile_name("PhysicsActor")
            mesh.set_simulate_physics(True)

    if not levels.save_current_level():
        raise RuntimeError("Could not save the test level")


def use_cpp_game_mode():
    native = getattr(unreal, "VRUnrealGameMode", None)
    if native is None:
        raise RuntimeError("C++ module not loaded: build the VRUnrealEditor target first")
    bp = assets.load_asset(GAME_MODE)
    parent = unreal.AssetRegistryHelpers.get_asset_registry().get_asset_by_object_path(
        f"{GAME_MODE}.{GAME_MODE.rsplit('/', 1)[1]}").get_tag_value("ParentClass")
    if "VRUnrealGameMode" in str(parent):
        return
    unreal.BlueprintEditorLibrary.reparent_blueprint(bp, native.static_class())
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    if not assets.save_loaded_asset(bp, False):
        raise RuntimeError(f"Could not save {GAME_MODE}")
    unreal.log(f"{GAME_MODE} now derives from VRUnrealGameMode")


use_cpp_game_mode()

if assets.does_asset_exist(DEST):
    unreal.log("VRTestLevel already exists; keeping it.")
else:
    build()

with open(os.path.join(unreal.Paths.project_saved_dir(), "TestLevelBuilt.txt"), "w") as f:
    f.write(DEST)
