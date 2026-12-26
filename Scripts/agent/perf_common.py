"""Shared scaffolding of the standalone-game measurement scripts (perf_d6.py, perf_d13.py)."""
import json, math, os, time
import unreal

RADIUS = float(os.environ.get('PERF_RADIUS', '10000000'))
OUT = unreal.SystemLibrary.get_project_directory() + 'Saved/%s_%d.json' % (os.environ.get('PERF_NAME', 'run'), RADIUS)
results = {'radius_cm': RADIUS}
walking = [None]
hooks = []          # called every frame with dt (autopilot, sampling)
frames = []         # (wall time, dt) of every frame


def hide_body(pawn, hidden=True):
    """Hides the player's body only. Hiding the actor also takes away what hangs on it: the exposure of the sky, the
    water pass, the specks in the air. Pictures then show a light the game never has (T253)."""
    pawn.mesh.set_hidden_in_game(hidden, True)


known = [None]


def world():
    # Looking through every object takes 16 ms: a script that wakes at each frame was measuring itself.
    if known[0] and unreal.SystemLibrary.is_valid(known[0]) and unreal.GameplayStatics.get_player_controller(known[0], 0):
        return known[0]
    known[0] = search()
    return known[0]


def search():
    for w in unreal.ObjectIterator(unreal.World):
        if unreal.GameplayStatics.get_player_controller(w, 0):
            return w


def save():
    json.dump(results, open(OUT, 'w'), indent=1)


def start(scenario):
    steps = scenario()
    wait = [0.0]
    last = [None]

    def tick(dt):
        if os.environ.get('FIXED_FPS'):   # the game steps by this much a frame, whatever the clock says
            dt = 1.0 / float(os.environ['FIXED_FPS'])
        now = time.perf_counter()
        if last[0] is not None:
            frames.append((now, now - last[0]))
            if now - last[0] > 0.05:
                unreal.log('SLOW frame %.0f ms' % ((now - last[0]) * 1000.0))   # beside what the engine was doing
        last[0] = now
        for hook in list(hooks):
            hook(dt)
        if walking[0] is not None:
            p = walking[0]
            p.add_movement_input(p.get_actor_forward_vector(), 1.0, False)
        wait[0] -= dt
        if wait[0] > 0 or not world():
            return
        if os.environ.get('DAYLIGHT') and not results.get('still_sun'):
            # The sun follows the turn of the planet: the pictures need it where they put it.
            unreal.SystemLibrary.execute_console_command(world(), 'planet.Sun 0')
            results['still_sun'] = True
        try:
            wait[0] = next(steps)
        except StopIteration:
            unreal.unregister_slate_post_tick_callback(handle)
        except Exception as error:
            results['error'] = str(error)
            save()
            unreal.SystemLibrary.execute_console_command(world(), 'quit')
            unreal.unregister_slate_post_tick_callback(handle)
    handle = unreal.register_slate_post_tick_callback(tick)


def autopilot_stick(plane, planet, above=50000.0, floor=100000.0, band=40000.0):
    """Stick for the aerobatic plane (pitch rate, not climb): pull while too low and the nose under 25 degrees,
    push while too high and the nose over -20 degrees, else hands off (the plane levels itself)."""
    import math
    loc = plane.get_actor_location()
    up = (loc - planet.get_actor_location()).normal()
    nose = math.degrees(math.asin(max(-1.0, min(1.0, plane.get_actor_forward_vector().dot(up)))))
    ahead = loc + plane.get_actor_forward_vector() * 400000.0
    alt = planet.altitude_at(loc)
    target = max(max(planet.ground_at(ahead), planet.ground_at(loc), 0.0) + above, floor)
    return (alt < target and nose < 25.0), (alt > target + band and nose > -20.0)


def autopilot_on(plane, planet):
    """Full throttle with afterburner, stick from autopilot_stick, every frame until autopilot_off."""
    def hook(dt):
        pull, push = autopilot_stick(plane, planet)
        unreal.PlanetInput.simulate(unreal.Vector2D(1, 0), pull, push, True, False, False)
    hooks.append(hook)
    return hook


def autopilot_off(hook):
    if hook in hooks:
        hooks.remove(hook)


def keep_film(folder):
    """The pictures of r.DumpingMovie, once written, go to Saved/<folder>: one film never runs into the next."""
    import glob, shutil
    here = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir())
    os.makedirs(os.path.join(here, folder), exist_ok=True)
    for path in glob.glob(os.path.join(here, 'Screenshots', '*', 'MovieFrame*.png')):
        shutil.move(path, os.path.join(here, folder, os.path.basename(path)))
