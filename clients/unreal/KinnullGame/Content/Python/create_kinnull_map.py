"""Create and validate the actual UE 5.8 Awakening launch map.

This editor-authored PlayerStart makes PIE and the packaged build spawn at the
first playable scene. Gameplay facility geometry, controls, events and cameras
are owned by AKinnullNativeGameMode at runtime, not a second gameplay system.

Idempotent: never delete or overwrite an existing authored level/actor.
Requires the Unreal Editor PythonScriptPlugin and a UE 5.8 editor process.
"""
import unreal

LEVEL = "/Game/Kinnull/Maps/Awakening"
SPAWN_POSITION = unreal.Vector(440.0, 440.0, 145.0)
LABEL = "KINNULL_AWAKENING_PLAYER_START"


def main():
    library = unreal.EditorAssetLibrary
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    if library.does_asset_exist(LEVEL):
        if not levels.load_level(LEVEL):
            raise RuntimeError("Could not reopen existing Awakening level: " + LEVEL)
        unreal.log("KINNULL: preserving existing Awakening map")
    else:
        if not levels.new_level(LEVEL):
            raise RuntimeError("Could not create Awakening map: " + LEVEL)
        unreal.log("KINNULL: created native Awakening map")

    starts = [
        actor for actor in actors.get_all_level_actors()
        if isinstance(actor, unreal.PlayerStart)
    ]
    if not starts:
        start = actors.spawn_actor_from_class(
            unreal.PlayerStart, SPAWN_POSITION, unreal.Rotator(0, 0, 0)
        )
        if start is None:
            raise RuntimeError("Unreal could not place the Kinnull player spawn")
        start.set_actor_label(LABEL)
        unreal.log("KINNULL: added player start at first playable encounter")
    elif len(starts) > 1:
        unreal.log_warning(
            "KINNULL: multiple PlayerStart actors exist; preserving authored positions"
        )
    else:
        unreal.log("KINNULL: preserved existing PlayerStart")

    if not unreal.EditorLoadingAndSavingUtils.save_current_level():
        raise RuntimeError("Failed to save authored Awakening UMAP")
    if not library.does_asset_exist(LEVEL):
        raise RuntimeError("Saved Awakening UMAP cannot be loaded as an asset")
    unreal.log("KINNULL_NATIVE_ENTRY_OK: " + LEVEL)


main()
