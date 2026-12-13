"""Builds /Game/ProceduralPlanet/PlanetExplorer from scratch: planet, vegetation, sky, game mode."""
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer'
MAP = '/Game/ProceduralPlanet/PlanetExplorer'
EAL = unreal.EditorAssetLibrary
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

BROAD = '/Game/MWBroadleafForest/Meshes/'
NORDIC = '/Game/NordicForest/Meshes/SM_'
MEADOW = '/Game/Meadow_Environment_Set/Environment/Foliage/Meshes/SM_'


def species(path, tier, biomes, density, scale=(0.8, 1.2), sink=3.0, align=0.5, collision=False):
    mesh = unreal.load_asset(path)
    if not mesh:
        print('MISSING', path)
        return None
    entry = unreal.PlanetSpecies()
    entry.set_editor_property('mesh', mesh)
    entry.set_editor_property('tier', tier)
    entry.set_editor_property('biomes', biomes)
    entry.set_editor_property('density', density)
    entry.set_editor_property('min_scale', scale[0])
    entry.set_editor_property('max_scale', scale[1])
    entry.set_editor_property('sink', sink)
    entry.set_editor_property('normal_align', align)
    entry.set_editor_property('collision', collision)
    return entry


def vegetation():
    out = []
    # Ground cover (tier 0).
    for i in (1, 2, 3, 4):
        out.append(species(MEADOW + 'grass_meadow_0%d' % i, 0, 'Grassland', 14.0, (0.7, 1.15)))
    for name in ('flower_common_poppy_01', 'flower_cornflower_01', 'flower_chamomile_01', 'flower_goldenrod_01'):
        out.append(species(MEADOW + name, 0, 'Grassland', 1.0, (0.7, 1.1)))
    for name in ('A1', 'B1'):
        out.append(species(BROAD + 'Plants/SM_BF_PlantsGrass' + name, 0, 'Forest', 12.0))
        out.append(species(BROAD + 'Plants/SM_BF_PlantsGround' + name, 0, 'Forest', 8.0))
    for i in (1, 2):
        out.append(species(MEADOW + 'dead_grass_0%d' % i, 0, 'Desert,Beach', 1.5, (0.6, 1.0)))
    out.append(species(NORDIC + 'Grass_A', 0, 'Rock', 3.0, (0.6, 1.0)))
    # Dense carpet (tier 3): small light tufts, about 8 per square metre.
    for i, density in ((1, 380.0), (3, 380.0), (2, 60.0)):
        out.append(species(MEADOW + 'grass_meadow_0%d' % i, 3, 'Grassland', density, (0.35, 0.6), 2.0, 0.8))
    out.append(species(BROAD + 'Plants/SM_BF_PlantsGrassA1', 3, 'Forest', 450.0, (0.4, 0.7), 2.0, 0.8))
    # Far grass (tier 4): broad clumps to 150 m, the ground colour takes over beyond.
    for i, density, scale in ((1, 65.0, (1.0, 1.6)), (3, 45.0, (1.4, 2.2))):
        out.append(species(MEADOW + 'grass_meadow_0%d' % i, 4, 'Grassland', density, scale, 6.0, 0.8))
    out.append(species(BROAD + 'Plants/SM_BF_PlantsGrassA1', 4, 'Forest', 50.0, (1.0, 1.6), 4.0, 0.8))

    # Shrubs and stones (tier 1).
    for name in ('Fern_A', 'Fern_B'):
        out.append(species(NORDIC + name, 1, 'Forest', 2.2))
    for name in ('Juniper_A', 'Juniper_B'):
        out.append(species(NORDIC + name, 1, 'Grassland,Rock', 0.25, (0.7, 1.2)))
    out.append(species(NORDIC + 'Bilberry_A', 1, 'Forest', 1.5))
    out.append(species(NORDIC + 'Heather_A', 1, 'Grassland,Rock', 0.6))
    for i in (1, 3):
        out.append(species(MEADOW + 'maple_bush_0%d' % i, 1, 'Grassland,Forest', 0.12, (0.7, 1.1)))
    out.append(species(BROAD + 'Trees/Beech/SM_BF_TreeBeechSapling_A', 1, 'Forest', 0.6))
    for name in ('A', 'B'):
        out.append(species(NORDIC + 'Rock_' + name, 1, 'Rock,Desert,Beach', 0.5, (0.5, 1.4), 12.0, 1.0, True))
    out.append(species(NORDIC + 'Log_A', 1, 'Forest', 0.08, (0.9, 1.1), 8.0, 1.0, True))

    # Trees and boulders (tier 2).
    for name in ('A', 'B'):
        out.append(species(BROAD + 'Trees/Oak/SM_BF_TreeOakMedium_' + name, 2, 'Forest', 0.35, (0.7, 1.05), 20.0, 0.0, True))
    for name in ('A', 'B'):
        out.append(species(BROAD + 'Trees/Beech/SM_BF_TreeBeechMedium_' + name, 2, 'Forest', 0.35, (0.8, 1.3), 20.0, 0.0, True))
    for name in ('A', 'C'):
        out.append(species(NORDIC + 'Pine_' + name, 2, 'Forest,Rock', 0.12, (0.7, 1.1), 20.0, 0.0, True))
    out.append(species(NORDIC + 'Spruce_A', 2, 'Snow,Rock', 0.10, (0.6, 1.0), 25.0, 0.0, True))
    out.append(species(BROAD + 'Trees/Oak/SM_BF_TreeOakLarge_A', 2, 'Grassland', 0.012, (0.7, 1.0), 30.0, 0.0, True))
    out.append(species(NORDIC + 'Birch_A', 2, 'Grassland', 0.03, (0.8, 1.1), 20.0, 0.0, True))
    out.append(species(NORDIC + 'Rock_F', 2, 'Rock,Desert,Snow', 0.08, (1.0, 2.8), 40.0, 0.8, True))
    out.append(species(BROAD + 'Rocks/SM_BF_RockLarge_A', 2, 'Rock,Grassland', 0.01, (0.7, 1.5), 40.0, 0.6, True))
    out += biome_vegetation()
    return [s for s in out if s]


def biome_vegetation():
    """What sets each of the other biomes apart, from the packs the project owns."""
    out = []
    # Plains and tablelands: meadow grass, poplars in the lowlands, heath higher up.
    for i in (1, 2):
        out.append(species(MEADOW + 'grass_meadow_0%d' % i, 0, 'HighPlains', 9.0, (0.45, 0.7)))
        out.append(species(MEADOW + 'grass_meadow_0%d' % i, 3, 'HighPlains', 200.0, (0.3, 0.5), 2.0, 0.8))
    out.append(species(NORDIC + 'Heather_A', 1, 'HighPlains', 1.4))
    out.append(species(NORDIC + 'Juniper_C', 1, 'HighPlains', 0.3, (0.7, 1.2)))
    out.append(species(NORDIC + 'Rock_C', 1, 'HighPlains', 0.3, (0.6, 1.5), 15.0, 1.0, True))
    out.append(species(MEADOW + 'Poplar_tree_02', 2, 'Grassland', 0.015, (0.6, 0.9), 20.0, 0.0, True))
    # Savanna: straw grass and a few broad crowns far apart.
    for i in (1, 2, 3):
        out.append(species(MEADOW + 'dead_grass_0%d' % i, 0, 'Savanna', 6.0, (0.8, 1.3)))
        out.append(species(MEADOW + 'dead_grass_0%d' % i, 3, 'Savanna', 90.0, (0.4, 0.7), 2.0, 0.8))
        out.append(species(MEADOW + 'dead_grass_0%d' % i, 4, 'Savanna', 30.0, (1.0, 1.6), 4.0, 0.8))
    out.append(species(BROAD + 'Trees/Oak/SM_BF_TreeOakLarge_A', 2, 'Savanna', 0.035, (0.5, 0.75), 30.0, 0.0, True))
    out.append(species(MEADOW + 'Tree_Stump_01', 1, 'Savanna', 0.03, (0.8, 1.2), 8.0, 1.0, True))
    # Marsh: tall sedge, willows, ferns at the water's edge.
    for i in (5, 6):
        out.append(species(MEADOW + 'grass_meadow_0%d' % i, 0, 'Marsh', 8.0, (0.8, 1.2)))
    out.append(species(MEADOW + 'grass_meadow_02', 3, 'Marsh', 260.0, (0.4, 0.8), 2.0, 0.8))
    out.append(species(NORDIC + 'Fern_C', 1, 'Marsh', 0.8))
    for i in (1, 2):
        out.append(species(MEADOW + 'grey_willow_0%d' % i, 2, 'Marsh', 0.12, (0.6, 1.0), 25.0, 0.0, True))
    # Tropical forest: the broadleaf trees close together over a thick fern storey.
    for name in ('Fern_A', 'Fern_B', 'Fern_C'):
        out.append(species(NORDIC + name, 1, 'TropicalForest', 3.5, (1.2, 2.2)))
    for name in ('A1', 'B1'):
        out.append(species(BROAD + 'Plants/SM_BF_PlantsGrass' + name, 0, 'TropicalForest', 14.0, (1.0, 1.6)))
        out.append(species(BROAD + 'Plants/SM_BF_PlantsGround' + name, 0, 'TropicalForest', 10.0, (1.0, 1.5)))
    out.append(species(BROAD + 'Plants/SM_BF_PlantsGrassA1', 3, 'TropicalForest', 450.0, (0.5, 0.9), 2.0, 0.8))
    for name in ('Oak/SM_BF_TreeOakMedium_A', 'Beech/SM_BF_TreeBeechMedium_A', 'Beech/SM_BF_TreeBeechMedium_B'):
        out.append(species(BROAD + 'Trees/' + name, 2, 'TropicalForest', 0.55, (0.9, 1.5), 25.0, 0.0, True))
    # Mountain forest: conifers over berry shrubs.
    for name in ('Pine_B', 'Pine_D', 'Spruce_B', 'Spruce_C'):
        out.append(species(NORDIC + name, 2, 'MountainForest', 0.3, (0.7, 1.1), 25.0, 0.0, True))
    out.append(species(NORDIC + 'Rowan_A', 2, 'MountainForest', 0.06, (0.8, 1.1), 20.0, 0.0, True))
    out.append(species(NORDIC + 'Lingonberry_A', 1, 'MountainForest', 2.0))
    out.append(species(NORDIC + 'Fern_A', 1, 'MountainForest', 1.0))
    out.append(species(NORDIC + 'Grass_B', 0, 'MountainForest', 8.0, (0.6, 1.0)))
    out.append(species(NORDIC + 'Aspen_A', 2, 'Forest', 0.05, (0.8, 1.1), 20.0, 0.0, True))
    # Bare ground: volcanic scoria, ice boulders.
    for name in ('Rock_G', 'Rock_H'):
        out.append(species(NORDIC + name, 1, 'Volcanic', 0.9, (0.5, 1.6), 12.0, 1.0, True))
    out.append(species(NORDIC + 'Rock_I', 2, 'Volcanic,Glacier', 0.05, (1.0, 2.5), 40.0, 0.8, True))
    return out


def game_mode():
    path = FOLDER + '/BP_PlanetGameMode'
    if not EAL.does_asset_exist(path):
        factory = unreal.BlueprintFactory()
        factory.set_editor_property('parent_class', unreal.GameModeBase)
        unreal.AssetToolsHelpers.get_asset_tools().create_asset('BP_PlanetGameMode', FOLDER, unreal.Blueprint, factory)
    blueprint = unreal.load_asset(path)
    cls = EAL.load_blueprint_class(path)
    unreal.get_default_object(cls).set_editor_property(
        'default_pawn_class', EAL.load_blueprint_class('/Game/Blueprints/SandboxCharacter_CMC'))
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    EAL.save_loaded_asset(blueprint)
    return EAL.load_blueprint_class(path)


def spawn(cls, location=(0, 0, 0), rotation=(0, 0, 0), label=None):
    actor = actors.spawn_actor_from_class(cls, unreal.Vector(*location),
                                          unreal.Rotator(roll=rotation[2], pitch=rotation[0], yaw=rotation[1]))
    if label:
        actor.set_actor_label(label)
    return actor


def settings(obj, **props):
    for key, value in props.items():
        obj.set_editor_property(key, value)


if EAL.does_asset_exist(MAP):
    levels.load_level(MAP)
    for actor in actors.get_all_level_actors():
        actors.destroy_actor(actor)
else:
    levels.new_level(MAP)

# Planet: placed so that the spawn point is the world origin with Z up.
planet = spawn(unreal.PlanetProcedural if hasattr(unreal, 'PlanetProcedural') else unreal.ProceduralPlanet, label='Planet')
spot = planet.get_spawn_location(0.0)
direction = spot.normal()
upright = unreal.MathLibrary.make_rot_from_zx(direction, unreal.Vector(1, 0, 0)).quaternion().inversed()
planet.set_actor_location_and_rotation(unreal.Vector(0, 0, -spot.length()), upright.rotator(), False, True)
centre = planet.get_actor_location()
print('spawn check (should be ~0):', planet.get_spawn_location(0.0))

planet.set_editor_property('terrain_material', unreal.load_asset(FOLDER + '/M_PlanetTerrain'))
planet.set_editor_property('ocean_material', unreal.load_asset(FOLDER + '/M_PlanetOcean'))
planet.set_editor_property('mark_material', unreal.load_asset(FOLDER + '/M_PlanetMark'))
planet.set_editor_property('species', vegetation())
planet.set_editor_property('tier_radius', [6500.0, 17000.0, 70000.0, 3500.0, 15000.0])
planet.set_editor_property('car_class', EAL.load_blueprint_class('/Game/VehicleTemplate/Blueprints/OffroadCar/BP_VehicleAdvOffroadCar'))
planet.set_editor_property('second_car_class', EAL.load_blueprint_class('/Game/VehicleTemplate/Blueprints/SportsCar/BP_VehicleAdvSportsCar'))
planet.set_editor_property('vehicle_input', [unreal.load_asset('/Game/VehicleTemplate/Input/IMC_Vehicle_Default'),
                                             unreal.load_asset('/Game/VehicleTemplate/Input/IMC_Vehicle_MouseLook')])

# Generated by build_assets.py.
for prop, name in (('boat_mesh', 'SM_Boat'), ('plane_mesh', 'SM_Plane'), ('hybrid_mesh', 'SM_Hybrid'),
                   ('slide_animation', 'AS_Slide'), ('swim_fast_animation', 'AS_Swim'),
                   ('climb_animation', 'AS_Climb'), ('sit_animation', 'AS_Sit'),
                   ('wake_effect', 'NS_Spray'), ('thruster_effect', 'NS_Spray')):
    asset = unreal.load_asset(FOLDER + '/' + name)
    if asset:
        planet.set_editor_property(prop, asset)
    else:
        print('MISSING', name)
# Imported by import_mixamo.py; the generated clips stand in on a machine that has not run it.
MIXAMO = '/Game/ProceduralPlanet/ThirdParty/Mixamo/UEFN/'
for prop, clip, fallback, cycles in (('swim_animation', 'AS_Mixamo_Swimming_UEFN', 'AS_Swim', 2),
                                     ('swim_idle_animation', 'AS_Mixamo_TreadingWater_UEFN', 'AS_SwimIdle', None)):
    found = EAL.does_asset_exist(MIXAMO + clip)
    planet.set_editor_property(prop, unreal.load_asset(MIXAMO + clip if found else FOLDER + '/' + fallback))
    if cycles:
        planet.set_editor_property('swim_cycles', cycles if found else 1)
planet.set_editor_property('character_visual', EAL.load_blueprint_class('/Game/MetaHumans/Kellan/BP_Kellan'))

start = spawn(unreal.PlayerStart, (0, 0, 150), label='PlayerStart')

sun = spawn(unreal.DirectionalLight, (0, 0, 2000), (-38, 35, 0), 'Sun')
light = sun.get_component_by_class(unreal.DirectionalLightComponent)
light.set_mobility(unreal.ComponentMobility.MOVABLE)
settings(light, intensity=8.0, atmosphere_sun_light=True, forward_shading_priority=1,
         dynamic_shadow_distance_movable_light=30000.0, cast_cloud_shadows=True,
         per_pixel_atmosphere_transmittance=True)

moon = spawn(unreal.DirectionalLight, (0, 0, 2200), (-25, 215, 0), 'NightFill')
light = moon.get_component_by_class(unreal.DirectionalLightComponent)
light.set_mobility(unreal.ComponentMobility.MOVABLE)
settings(light, intensity=0.6, atmosphere_sun_light=False, forward_shading_priority=0, cast_shadows=False,
         light_color=unreal.Color(r=150, g=180, b=255, a=255))

sky = spawn(unreal.SkyAtmosphere, (centre.x, centre.y, centre.z), label='Atmosphere')
atmosphere = sky.get_component_by_class(unreal.SkyAtmosphereComponent)
atmosphere.set_mobility(unreal.ComponentMobility.MOVABLE)
settings(atmosphere,
         transform_mode=unreal.SkyAtmosphereTransformMode.PLANET_CENTER_AT_COMPONENT_TRANSFORM,
         bottom_radius=2.99, atmosphere_height=0.8,
         rayleigh_exponential_distribution=0.12, rayleigh_scattering_scale=1.1,
         mie_exponential_distribution=0.06, mie_scattering_scale=0.06)

skylight = spawn(unreal.SkyLight, (0, 0, 2400), label='SkyLight')
component = skylight.get_component_by_class(unreal.SkyLightComponent)
component.set_mobility(unreal.ComponentMobility.MOVABLE)
settings(component, real_time_capture=True, intensity=1.0, lower_hemisphere_is_black=False)

clouds = spawn(unreal.VolumetricCloud, (0, 0, 0), label='Clouds')
component = clouds.get_component_by_class(unreal.VolumetricCloudComponent)
settings(component, layer_bottom_altitude=0.35, layer_height=0.18, tracing_max_distance=25.0,
         material=unreal.load_asset('/Game/ProceduralPlanet/Prototype/MI_Clouds_Planet_Test'))

volume = spawn(unreal.PostProcessVolume, label='PostProcess')
volume.set_editor_property('unbound', True)
post = volume.get_editor_property('settings')
for key, value in dict(
        dynamic_global_illumination_method=unreal.DynamicGlobalIlluminationMethod.LUMEN,
        reflection_method=unreal.ReflectionMethod.LUMEN,
        auto_exposure_bias=0.0,
        # Bounded so space does not burn out; the night side stays dim but readable (EV100).
        auto_exposure_min_brightness=-2.0,
        auto_exposure_max_brightness=2.5,
        auto_exposure_speed_up=2.0,
        auto_exposure_speed_down=1.0,
        bloom_intensity=0.4,
        vignette_intensity=0.3,
        motion_blur_amount=0.2).items():
    post.set_editor_property('override_' + key, True)
    post.set_editor_property(key, value)
volume.set_editor_property('settings', post)

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode', game_mode())
levels.save_current_level()
print('species', len(planet.get_editor_property('species')), 'map saved')
