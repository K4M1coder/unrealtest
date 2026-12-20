"""E18: frames per second with and without vertical synchronisation, and what else may hold them back. Looks at the sky so that the
picture itself is cheap. Run: sh Scripts/agent/vsync_look.sh -> Saved/vsync_10000000.json"""
import sys
import unreal
sys.path.insert(0, 'H:/ue5.8/CodexMCPTest/Scripts/agent')
import perf_common as C

STATES = ['r.VSync 0', 'r.VSync 1', 'r.VSync 0', 'r.GTSyncType 0', 'r.GTSyncType 1', 'r.ScreenPercentage 30', 'r.SetRes 1920x1080wf', 'r.SetRes 1920x1080f', 'r.SetRes 1280x720w', 'r.VSync 1', 'r.VSync 0']


def scenario():
    yield 14.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    C.hooks.append(lambda dt: pc.set_control_rotation(unreal.Rotator(0, 60, 0)))
    C.results['states'] = []
    for state in STATES:
        run(state)
        yield 3.0
        first = len(C.frames)
        yield 4.0
        times = sorted(dt for _, dt in C.frames[first:])
        C.results['states'].append([state, 'median %.1f ms' % (times[len(times) // 2] * 1000), '%.0f fps' % (len(times) / sum(times))])
        C.save()
    run('quit')


C.start(scenario)
