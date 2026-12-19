"""Generate the project's vertex material in the installed Unreal Editor."""
import unreal as ue

folder = "/Game/Foundry"
asset = folder + "/M_Tide"
library = ue.EditorAssetLibrary
edit = ue.MaterialEditingLibrary

def forge():
    if library.does_asset_exist(asset):
        ue.log("Found existing M_Tide. Keeping editor changes.")
        return
    library.make_directory(folder)
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_Tide", folder, ue.Material, ue.MaterialFactoryNew())
    if mat is None:
        raise RuntimeError("Creating M_Tide failed")
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("use_material_attributes", False)
    def node(kind, x, y):
        return edit.create_material_expression(mat, kind, x, y)
    def number(value, x, y):
        result = node(ue.MaterialExpressionConstant, x, y)
        result.set_editor_property("r", value)
        return result
    def link(a, output, b, slot):
        if not edit.connect_material_expressions(a, output, b, slot):
            raise RuntimeError("Cannot link " + output + " to " + slot)
    def finish(source, prop):
        if not edit.connect_material_property(source, "", prop):
            raise RuntimeError("Cannot connect material property " + str(prop))

    pigment = node(ue.MaterialExpressionVertexColor, -1200, 0)
    finish(pigment, ue.MaterialProperty.MP_BASE_COLOR)
    finish(number(0.79, -420, 80), ue.MaterialProperty.MP_ROUGHNESS)
    fire = node(ue.MaterialExpressionMultiply, -930, 410)
    link(pigment, "A", fire, "A")
    link(number(4.8, -1180, 550), "", fire, "B")
    fill = node(ue.MaterialExpressionAdd, -670, 360)
    link(fire, "", fill, "A")
    link(number(0.39, -915, 605), "", fill, "B")
    light = node(ue.MaterialExpressionMultiply, -380, 300)
    link(pigment, "", light, "A")
    link(fill, "", light, "B")
    finish(light, ue.MaterialProperty.MP_EMISSIVE_COLOR)
    # Save the expression graph in NullRHI. The cook compiles it for the target RHI.
    if not library.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError("Saving M_Tide failed")
    ue.log("AshTide material created")

forge()
