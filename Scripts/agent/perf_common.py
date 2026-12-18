"""Shared scaffolding of the standalone-game measurement scripts (perf_d6.py, perf_d13.py)."""
import json, math, os, time
import unreal

RADIUS = float(os.environ.get('PERF_RADIUS', '10000000'))
OUT = 'H:/ue5.8/CodexMCPTest/Saved/%s_%d.json' % (os.environ.get('PERF_NAME', 'run'), RADIUS)
results = {'radius_cm': RADIUS}
walking = [None]
hooks = []          # called every frame with dt (autopilot, sampling)
frames = []         # (wall time, dt) of every frame


def world():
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
        now = time.perf_counter()
        if last[0] is not None:
            frames.append((now, now - last[0]))
        last[0] = now
        for hook in list(hooks):
            hook(dt)
        if walking[0] is not None:
            p = walking[0]
            p.add_movement_input(p.get_actor_forward_vector(), 1.0, False)
        wait[0] -= dt
        if wait[0] > 0 or not world():
            return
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
