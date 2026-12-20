"""What the machines are modelled with: paints and a builder over Geometry Script. Used by build_fleet.py and build_craft.py."""
import math
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer'
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
PRIM = unreal.GeometryScript_Primitives
EDIT = unreal.GeometryScript_MeshEdits
MATS = unreal.GeometryScript_Materials
OPTIONS = unreal.GeometryScriptPrimitiveOptions()
CENTER = unreal.GeometryScriptPrimitiveOriginMode.CENTER


def paint(name, color, metallic, roughness):
    path = FOLDER + '/' + name
    made = unreal.load_asset(path) if EAL.does_asset_exist(path) else TOOLS.create_asset(
        name, FOLDER, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(made, unreal.load_asset(FOLDER + '/M_Paint'))
    MEL.set_material_instance_vector_parameter_value(made, 'Color', unreal.LinearColor(*color, 1.0))
    MEL.set_material_instance_scalar_parameter_value(made, 'Metallic', metallic)
    MEL.set_material_instance_scalar_parameter_value(made, 'Roughness', roughness)
    EAL.save_loaded_asset(made)
    return made


def glass():
    path = FOLDER + '/M_FleetGlass'
    if EAL.does_asset_exist(path):
        made = unreal.load_asset(path)
        MEL.delete_all_material_expressions(made)
    else:
        made = TOOLS.create_asset('M_FleetGlass', FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    made.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
    made.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_SURFACE)
    made.set_editor_property('two_sided', True)
    for y, value, prop in ((0, 0.08, unreal.MaterialProperty.MP_ROUGHNESS), (100, 0.0, unreal.MaterialProperty.MP_METALLIC),
                           (200, 0.16, unreal.MaterialProperty.MP_OPACITY)):
        node = MEL.create_material_expression(made, unreal.MaterialExpressionConstant, -300, y)
        node.set_editor_property('r', value)
        MEL.connect_material_property(node, '', prop)
    node = MEL.create_material_expression(made, unreal.MaterialExpressionConstant3Vector, -300, -150)
    node.set_editor_property('constant', unreal.LinearColor(0.03, 0.06, 0.07, 1.0))
    MEL.connect_material_property(node, '', unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.recompile_material(made)
    EAL.save_loaded_asset(made)
    return made


PAINTS = [paint('MI_FleetBody', (0.02, 0.12, 0.3), 0.5, 0.28), paint('MI_FleetAccent', (0.8, 0.5, 0.03), 0.3, 0.35),
          paint('MI_FleetDark', (0.02, 0.02, 0.022), 0.0, 0.75), paint('MI_FleetMetal', (0.5, 0.51, 0.53), 1.0, 0.3),
          paint('MI_FleetSeat', (0.11, 0.055, 0.03), 0.0, 0.6), glass(), paint('MI_FleetLamp', (0.95, 0.93, 0.85), 0.1, 0.1),
          paint('MI_FleetRed', (0.5, 0.01, 0.01), 0.1, 0.2), paint('MI_FleetWhite', (0.78, 0.78, 0.76), 0.0, 0.3),
          paint('MI_FleetOrange', (0.75, 0.17, 0.02), 0.0, 0.3), paint('MI_FleetHull', (0.2, 0.22, 0.24), 0.6, 0.38)]
BODY, ACCENT, DARK, METAL, SEAT, GLASS, LAMP, RED, WHITE, ORANGE, HULL = range(11)


class Builder:
    def __init__(self):
        self.mesh = unreal.DynamicMesh()

    def add(self, material, build, bevel=0.0):
        part = unreal.DynamicMesh()
        build(part)
        if bevel > 0.0:
            options = unreal.GeometryScriptMeshBevelOptions()
            options.set_editor_property('bevel_distance', bevel)
            options.set_editor_property('subdivisions', 2)
            unreal.GeometryScript_MeshModeling.apply_mesh_polygroup_bevel(part, options)
        MATS.enable_material_i_ds(part)
        MATS.clear_material_i_ds(part, material)
        EDIT.append_mesh(self.mesh, part, unreal.Transform())

    @staticmethod
    def at(x, y, z, pitch=0.0, yaw=0.0, roll=0.0, scale=(1, 1, 1)):
        return unreal.Transform(unreal.Vector(x, y, z), unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw), unreal.Vector(*scale))

    def box(self, material, center, size, bevel=1.5, **rotation):
        where = self.at(*center, **rotation)
        self.add(material, lambda m: PRIM.append_box(m, OPTIONS, where, size[0], size[1], size[2], 0, 0, 0, CENTER), min(bevel, min(size) * 0.3))

    def ball(self, material, center, radius, scale=(1, 1, 1)):
        where = self.at(*center, scale=scale)
        self.add(material, lambda m: PRIM.append_sphere_lat_long(m, OPTIONS, where, radius, 24, 36, CENTER))

    def tube(self, material, a, b, radius, end=None, sides=20):
        a, b = unreal.Vector(*a), unreal.Vector(*b)
        way = b - a
        where = unreal.Transform(a, unreal.MathLibrary.make_rot_from_z(way), unreal.Vector(1, 1, 1))
        self.add(material, lambda m: PRIM.append_cone(m, OPTIONS, where, radius, radius if end is None else end, way.length(), sides, 1, True,
                                                      unreal.GeometryScriptPrimitiveOriginMode.BASE))

    def ring(self, material, center, radius, thick, **rotation):
        where = self.at(*center, **rotation)
        turn = unreal.GeometryScriptRevolveOptions()
        self.add(material, lambda m: PRIM.append_torus(m, OPTIONS, where, turn, radius, thick, 48, 14, CENTER))

    def side(self, material, outline, y, thick):
        """A panel cut in the plane of the sides: outline in (x, z), from y to y + thick."""
        points = [unreal.Vector2D(x, z) for x, z in outline]
        where = self.at(0, y + thick, 0, roll=-90.0)
        self.add(material, lambda m: PRIM.append_simple_extrude_polygon(m, OPTIONS, where, points, thick))

    def loft(self, material, rings, loop=False):
        """A skin through rings of points, closed at both ends (or back on the first ring)."""
        n = len(rings[0])
        points = [tuple(p) for ring in rings for p in ring]
        faces = []
        for r in range(len(rings) - (0 if loop else 1)):
            a, b = r * n, (r + 1) % len(rings) * n
            for i in range(n):
                k = (i + 1) % n
                faces += [(a + i, a + k, b + i), (a + k, b + k, b + i)]
        if not loop:
            for r in (0, len(rings) - 1):
                middle = len(points)
                ring = rings[r]
                points.append(tuple(sum(p[c] for p in ring) / n for c in range(3)))
                for i in range(n):
                    k = (i + 1) % n
                    faces.append((r * n + k, r * n + i, middle) if r == 0 else (r * n + i, r * n + k, middle))
        o = points[0]
        sub = lambda p: (p[0] - o[0], p[1] - o[1], p[2] - o[2])
        volume = 0.0
        for f in faces:
            a, b, c = (sub(points[i]) for i in f)
            volume += a[0] * (b[1] * c[2] - b[2] * c[1]) - a[1] * (b[0] * c[2] - b[2] * c[0]) + a[2] * (b[0] * c[1] - b[1] * c[0])
        if volume > 0.0:   # clockwise seen from outside
            faces = [(a, c, b) for a, b, c in faces]
        buffers = unreal.GeometryScriptSimpleMeshBuffers()
        buffers.set_editor_property('vertices', [unreal.Vector(*p) for p in points])
        buffers.set_editor_property('uv0', [unreal.Vector2D(p[0] / 100.0, (p[1] + p[2]) / 100.0) for p in points])
        buffers.set_editor_property('triangles', [unreal.IntVector(*f) for f in faces])
        self.add(material, lambda m: EDIT.append_buffers_to_mesh(m, buffers, 0))

    def pipe(self, material, points, radius, sides=12):
        for a, b in zip(points, points[1:]):
            self.tube(material, a, b, radius, sides=sides)
        for p in points[1:-1]:
            self.ball(material, p, radius)

    def save(self, name, collision=(), pivot=(0, 0, 0)):
        """pivot: the point drawn there becomes the origin of the mesh (the hinge of a moving part)."""
        path = FOLDER + '/' + name
        if pivot != (0, 0, 0):
            unreal.GeometryScript_MeshTransforms.translate_mesh(self.mesh, unreal.Vector(-pivot[0], -pivot[1], -pivot[2]))
        split = unreal.GeometryScriptSplitNormalsOptions()
        split.set_editor_property('opening_angle_deg', 32.0)
        unreal.GeometryScript_Normals.compute_split_normals(self.mesh, split, unreal.GeometryScriptCalculateNormalsOptions())
        if EAL.does_asset_exist(path):
            EAL.delete_asset(path)
        options = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
        options.set_editor_property('enable_recompute_normals', False)
        unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(self.mesh, path, options)
        asset = unreal.load_asset(path)
        for i, material in enumerate(PAINTS):
            if i < len(asset.get_editor_property('static_materials')):
                asset.set_material(i, material)
            else:
                asset.add_material(material)
        setup = asset.get_editor_property('body_setup')
        geometry = setup.get_editor_property('agg_geom')
        boxes = []
        for center, size in collision:
            box = unreal.KBoxElem()
            box.set_editor_property('center', unreal.Vector(*center))
            for axis, value in zip('xyz', size):
                box.set_editor_property(axis, value)
            boxes.append(box)
        geometry.set_editor_property('box_elems', boxes)
        setup.set_editor_property('agg_geom', geometry)
        asset.set_editor_property('body_setup', setup)
        EAL.save_loaded_asset(asset)
        unreal.log('FLEET %s saved, extent %s' % (name, asset.get_bounds().box_extent))


def both(build):
    for s in (-1.0, 1.0):
        build(s)


def seat(b, x, y, z, width=46.0):
    """A car seat whose cushion top is at z."""
    b.box(SEAT, (x, y, z - 7), (50, width, 14), bevel=4)
    b.box(SEAT, (x - 30, y, z + 24), (13, width, 62), bevel=4, pitch=12.0)
    b.box(SEAT, (x - 39, y, z + 64), (9, 24, 16), bevel=3, pitch=12.0)


def oval(x, y, z, half_y, half_z, square=2.0, count=48):
    """A ring across X: an ellipse, or a rounder and rounder box as square grows."""
    ring = []
    for i in range(count):
        c, s = math.cos(2 * math.pi * (i + 0.5) / count), math.sin(2 * math.pi * (i + 0.5) / count)
        ring.append((x, y + half_y * math.copysign(abs(c) ** (2 / square), c), z + half_z * math.copysign(abs(s) ** (2 / square), s)))
    return ring


def piece(front, y, z, chord, thick, start=0.0, end=1.0, upright=False, count=14):
    """The part of a wing section between two shares of its chord: what is ahead of a hinge, or behind it."""
    ring = []
    for side in (1, -1):
        for i in range(count):
            t = i / (count - 1)
            t = start + (end - start) * (t if side > 0 else 1 - t)
            h = thick * 5 * (0.2969 * math.sqrt(t) - 0.126 * t - 0.3516 * t * t + 0.2843 * t ** 3 - 0.1015 * t ** 4) * side
            ring.append((front - chord * t, y + h, z) if upright else (front - chord * t, y, z + h))
    return ring


def foil(front, y, z, chord, thick, upright=False, count=14):
    """The section of a wing, its nose at front; upright for a fin."""
    ring = []
    for side in (1, -1):
        for i in range(count):
            t = i / count if side > 0 else 1 - i / count
            h = thick * 5 * (0.2969 * math.sqrt(t) - 0.126 * t - 0.3516 * t * t + 0.2843 * t ** 3 - 0.1015 * t ** 4) * side
            ring.append((front - chord * t, y + h, z) if upright else (front - chord * t, y, z + h))
    return ring
