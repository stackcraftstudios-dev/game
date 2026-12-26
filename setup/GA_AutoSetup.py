# THE GREEN AFTER — in-editor asset bootstrap.
# Run inside UE 5.4 via:  Tools -> Execute Python Script  (pick this file),
# or automatically by setup/Setup-GreenAfter.ps1 -AutoSetup (uses the pythonscript commandlet).
#
# What it creates (idempotent — safe to re-run):
#   /Game/Input/            IA_* (9) + IMC_IM_Default with all key mappings
#   /Game/Materials/Surfaces/  PM_Asphalt..PM_Grass (8 physical materials, GDD 4.3 frictions)
#   /Game/Materials/MPC_GA     (Material Parameter Collection skeleton)
#   /Game/Characters/Juno/BP_GACharacter   (input assets auto-assigned)
#   /Game/Vehicles/Ro/BP_GAVehicle_Ro      (BP shell; tuning via docs/06 step 8)
#   /Game/Blueprints/BP_WBP_HUD shell       (parent GAHUDWidget)
#
# Anything this script cannot automate is REPORTED at the end with the exact
# manual step in docs/06_Editor_Assembly_Guide.md.

import unreal

AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary

CREATED, SKIPPED, FAILED = [], [], []


def log(section, msg):
    unreal.log(f"[GA-Setup] {section}: {msg}")


def ensure_dir(path):
    if not EAL.does_directory_exist(path):
        EAL.make_directory(path)


def create_asset(name, package_path, asset_class, factory=None):
    full = f"{package_path}/{name}"
    if EAL.does_asset_exist(full):
        SKIPPED.append(full)
        return EAL.load_asset(full)
    try:
        asset = AT.create_asset(name, package_path, asset_class, factory)
        if asset:
            CREATED.append(full)
            return asset
        FAILED.append(f"{full} (create_asset returned None)")
    except Exception as exc:  # noqa: BLE001 — report, never crash the bootstrap
        FAILED.append(f"{full} ({exc})")
    return None


# ----------------------------------------------------------- Enhanced Input --
def make_inputs():
    ensure_dir("/Game/Input")
    spec = [
        ("IA_Move", unreal.InputActionValueType.AXIS2D),
        ("IA_Look", unreal.InputActionValueType.AXIS2D),
        ("IA_Sprint", unreal.InputActionValueType.BOOLEAN),
        ("IA_Traversal", unreal.InputActionValueType.BOOLEAN),
        ("IA_Crouch", unreal.InputActionValueType.BOOLEAN),
        ("IA_Interact", unreal.InputActionValueType.BOOLEAN),
        ("IA_Survey", unreal.InputActionValueType.BOOLEAN),
        ("IA_Flashlight", unreal.InputActionValueType.BOOLEAN),
        ("IA_Map", unreal.InputActionValueType.BOOLEAN),
    ]
    actions = {}
    for name, value_type in spec:
        ia = create_asset(name, "/Game/Input", unreal.InputAction)
        if ia:
            try:
                ia.set_editor_property("value_type", value_type)
                actions[name] = ia
            except Exception as exc:  # noqa: BLE001
                FAILED.append(f"{name}.value_type ({exc})")

    imc = create_asset("IMC_IM_Default", "/Game/Input", unreal.InputMappingContext)
    if imc and len(actions) == len(spec):
        keys = {
            "IA_Move": [unreal.KeyboardKeys.W, unreal.KeyboardKeys.S, unreal.KeyboardKeys.A, unreal.KeyboardKeys.D],
            "IA_Look": [unreal.Mouse2D.MOUSE_XY],
            "IA_Sprint": [unreal.KeyboardKeys.LEFT_SHIFT],
            "IA_Traversal": [unreal.KeyboardKeys.SPACE_BAR],
            "IA_Crouch": [unreal.KeyboardKeys.C],
            "IA_Interact": [unreal.KeyboardKeys.E],
            "IA_Survey": [unreal.Mouse2D.MOUSE_RIGHT],
            "IA_Flashlight": [unreal.KeyboardKeys.F],
            "IA_Map": [unreal.KeyboardKeys.M],
        }
        mappings = []
        try:
            for action_name, key_list in keys.items():
                for key in key_list:
                    m = unreal.EnhancedActionKeyMapping()
                    m.set_editor_property("action", actions[action_name])
                    m.set_editor_property("key", key)
                    mappings.append(m)
            imc.set_editor_property("mappings", mappings)
            log("Input", f"IMC mappings written: {len(mappings)}")
        except Exception as exc:  # noqa: BLE001
            FAILED.append(f"IMC mappings ({exc}) — map keys manually, docs/06 step 4")
    elif imc:
        FAILED.append("IMC mappings (some IA assets failed; see report)")
    return actions


# ------------------------------------------------- Physical materials (GDD) --
def make_surfaces():
    ensure_dir("/Game/Materials/Surfaces")
    spec = [
        ("PM_Asphalt", 1.05), ("PM_AsphaltWet", 0.72), ("PM_Concrete", 0.95),
        ("PM_Gravel", 0.78), ("PM_Dirt", 0.70), ("PM_Mud", 0.50),
        ("PM_Snow", 0.32), ("PM_Grass", 0.62),
    ]
    for name, friction in spec:
        pm = create_asset(name, "/Game/Materials/Surfaces", unreal.PhysicalMaterial)
        if pm:
            try:
                pm.set_editor_property("friction", friction)
            except Exception as exc:  # noqa: BLE001
                FAILED.append(f"{name}.friction ({exc})")


# ------------------------------------------------------ MPC + blueprints ----
def make_mpc():
    ensure_dir("/Game/Materials")
    try:
        create_asset("MPC_GA", "/Game/Materials", unreal.MaterialParameterCollection,
                     unreal.MaterialParameterCollectionFactoryNew())
    except Exception as exc:  # noqa: BLE001
        FAILED.append(f"MPC_GA ({exc}) — add params SunDirection/SunElevation/NightFactor/"
                      "Wetness/CloudCoverage/WindIntensity manually, docs/06 step 12")


def make_character_bp(actions):
    ensure_dir("/Game/Characters/Juno")
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", unreal.GACharacter)
    bp = create_asset("BP_GACharacter", "/Game/Characters/Juno", None, factory)
    if bp:
        try:
            gen = bp.generated_class()
            cdo = unreal.get_default_object(gen)
            for prop, asset_name in [("default_mapping_context", "IMC_IM_Default"),
                                     ("ia_move", "IA_Move"), ("ia_look", "IA_Look"),
                                     ("ia_sprint", "IA_Sprint"), ("ia_traversal", "IA_Traversal"),
                                     ("ia_crouch", "IA_Crouch"), ("ia_interact", "IA_Interact"),
                                     ("ia_survey", "IA_Survey"), ("ia_flashlight", "IA_Flashlight"),
                                     ("ia_map", "IA_Map")]:
                path = f"/Game/Input/{asset_name}"
                if EAL.does_asset_exist(path):
                    cdo.set_editor_property(prop, EAL.load_asset(path))
            log("Character", "BP_GACharacter input assets assigned")
        except Exception as exc:  # noqa: BLE001
            FAILED.append(f"BP_GACharacter input assignment ({exc}) — docs/06 step 5")
    return bp


def make_vehicle_bp():
    ensure_dir("/Game/Vehicles/Ro")
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", unreal.GAWheeledVehiclePawn)
    create_asset("BP_GAVehicle_Ro", "/Game/Vehicles/Ro", None, factory)


def make_hud_bp():
    ensure_dir("/Game/Blueprints")
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", unreal.GAHUDWidget)
    create_asset("BP_WBP_HUD", "/Game/Blueprints", None, factory)


# -------------------------------------------------------------- main --------
def main():
    unreal.log("[GA-Setup] THE GREEN AFTER asset bootstrap — starting")
    actions = make_inputs()
    make_surfaces()
    make_mpc()
    make_character_bp(actions)
    make_vehicle_bp()
    make_hud_bp()

    EAL.save_directory("/Game/Input", only_dirty=True)
    EAL.save_directory("/Game/Materials", only_dirty=True)
    EAL.save_directory("/Game/Characters", only_dirty=True)
    EAL.save_directory("/Game/Vehicles", only_dirty=True)
    EAL.save_directory("/Game/Blueprints", only_dirty=True)

    unreal.log("[GA-Setup] ================= REPORT =================")
    unreal.log(f"[GA-Setup] created: {len(CREATED)}  skipped(existing): {len(SKIPPED)}  failed: {len(FAILED)}")
    for item in FAILED:
        unreal.log_warning(f"[GA-Setup] NEEDS MANUAL: {item}")
    if not FAILED:
        unreal.log("[GA-Setup] All automated steps succeeded. Manual remainder:")
        unreal.log("[GA-Setup]  1. docs/06 step 2  — create/keep your Open World level + World Partition")
        unreal.log("[GA-Setup]  3  — paint landscape layers with the PM_* surfaces (or import")
        unreal.log("[GA-Setup]     Content/Heightmaps/HM_Ch1_Valley.png — settings in PLAY-QUICKSTART.md)")
        unreal.log("[GA-Setup]  6  — physics asset + get-up montages (ragdoll works grey-box without)")
        unreal.log("[GA-Setup]  7  — build WBP_HUD layout (BP_WBP_HUD shell exists; assign to HUDClass)")
        unreal.log("[GA-Setup]  8  — vehicle wheel setups/tire configs/geometry collection")
        unreal.log("[GA-Setup] 12 — assign MPC_GA + Niagara rain/snow to the managers you place in-level")


main()
