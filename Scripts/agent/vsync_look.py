"""E18: frames per second with and without vertical synchronisation, and what else may hold them back. Looks at the sky so that the
picture itself is cheap. Run: sh Scripts/agent/vsync_look.sh -> Saved/vsync_10000000.json"""
import ctypes
import os
import sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

STATES = ['r.VSync 0', 'r.VSync 1', 'r.VSync 0', 'r.GTSyncType 0', 'r.GTSyncType 1', 'r.ScreenPercentage 30', 'r.SetRes 1920x1080wf', 'r.SetRes 1920x1080f', 'r.SetRes 1280x720w', 'r.VSync 1', 'r.VSync 0']


if os.environ.get('SYNC_QUEUE_TEST') == '1':
    STATES = ['r.ScreenPercentage 30', 'r.FinishCurrentFrame 0', 'r.FinishCurrentFrame -1',
              'r.VSync 1', 'r.VSync 0', 'r.FinishCurrentFrame 1', 'r.FinishCurrentFrame 0',
              'r.OneFrameThreadLag 0', 'r.VSync 1', 'r.VSync 0', 'r.OneFrameThreadLag 1']


if os.environ.get('SYNC_PRESENT_TEST') == '1':
    STATES = ['r.ScreenPercentage 30', 'r.VSync 1', 'r.VSync 0',
              'r.D3D12.PresentOnSubmissionThread 1', 'r.VSync 1', 'r.VSync 0',
              'r.D3D12.PresentOnSubmissionThread 0', 'r.VSync 1', 'r.VSync 0']


def scenario():
    # Match the Windows performance counter used by PresentMon --qpc_time.
    user = ctypes.windll.user32
    user.GetForegroundWindow.restype = ctypes.c_void_p
    counter = ctypes.c_longlong()
    owner = ctypes.c_ulong()
    kernel = ctypes.windll.kernel32
    kernel.QueryPerformanceFrequency(ctypes.byref(counter))
    samples = []
    C.results.update(pid=os.getpid(), frequency=counter.value, phases=[])

    def sample(dt):
        kernel.QueryPerformanceCounter(ctypes.byref(counter))
        owner.value = 0
        user.GetWindowThreadProcessId(ctypes.c_void_p(user.GetForegroundWindow()), ctypes.byref(owner))
        samples.append((counter.value, owner.value == os.getpid()))

    C.hooks.append(sample)
    yield 14.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    C.hooks.append(lambda dt: pc.set_control_rotation(unreal.Rotator(0, 60, 0)))
    C.results.update(states=[], measured=[])
    for state in STATES:
        C.results['phases'].append([state, samples[-1][0]])
        run(state)
        yield 3.0
        first = len(C.frames)
        start = len(samples)
        yield 4.0
        times = sorted(dt for _, dt in C.frames[first:])
        C.results['measured'].append(dict(command=state, frames=len(times),
            foreground=sum(f for _, f in samples[start:]),
            begin=samples[start][0], end=samples[-1][0],
            fps=round(len(times) / sum(times), 2),
            settings={key: unreal.SystemLibrary.get_console_variable_int_value(key)
                      for key in ['r.VSync', 'r.FinishCurrentFrame', 'r.OneFrameThreadLag',
                                  'r.D3D12.PresentOnSubmissionThread', 'r.D3D12.NumViewportBuffers']}))
        C.results['states'].append([state, 'median %.1f ms' % (times[len(times) // 2] * 1000), '%.0f fps' % (len(times) / sum(times))])
        C.save()
    C.results['samples'] = samples
    C.results['quit_requested_after'] = samples[-1][0]
    C.save()
    run('quit')


C.start(scenario)
