"""Each page of the menu as the player sees it, then a walk through it with the keys alone, then the question of a new start (E22, E23).
Pictures in Saved/Screenshots. Run: sh Scripts/agent/menu_look.sh   -> Saved/menu_10000000.json
MENU_SCREENS=1 goes over the screens; MENU_CARD="<name>" asks for a card; with MENU_RESTART=1 a second game opens on the same world: close it by hand."""
import os
import sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

TABS = ('world', 'picture', 'display', 'sound', 'controls', 'keys')


def scenario():
    yield 3.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    number = lambda name: unreal.SystemLibrary.get_console_variable_float_value(name)
    pawn = unreal.GameplayStatics.get_player_controller(w, 0).get_controlled_pawn()
    paused = lambda: unreal.GameplayStatics.is_game_paused(w)
    C.results['paused'] = seen = {}
    yield 15.0
    seen['main at the start'] = paused()
    run('Shot showui'); yield 2.0
    run('planet.MenuPlay'); yield 6.0
    seen['playing'] = paused()
    for page in ('pause',) + TABS:
        run('planet.MenuPage ' + page); yield 1.5
        run('Shot showui'); yield 2.0
        seen[page] = paused()
    run('planet.MenuPlay'); yield 2.0

    # With the keys alone: down to the options (graphics), first line changed and put back, next tab, back out.
    C.results['keys'] = walked = []
    press = lambda key: run('planet.PressKey ' + key)
    pads = {'Down': 'Gamepad_DPad_Down', 'Enter': 'Gamepad_FaceButton_Bottom', 'Escape': 'Gamepad_FaceButton_Right',
            'Left': 'Gamepad_DPad_Left', 'Right': 'Gamepad_DPad_Right', 'PageDown': 'Gamepad_RightShoulder'}
    for pad in (False, True):
        key = lambda name: pads[name] if pad else name
        run('planet.Setting Quality 1')
        run('planet.MenuPage pause'); yield 1.0
        before = number('r.Shadow.Virtual.ResolutionLodBiasDirectional')
        for name in ('Down', 'Enter', 'Right'):
            press(key(name)); yield 0.6
        better = number('r.Shadow.Virtual.ResolutionLodBiasDirectional')
        press(key('Left')); yield 0.6
        walked.append(['pad' if pad else 'keyboard', 'shadows', before, 'best', better, 'back', number('r.Shadow.Virtual.ResolutionLodBiasDirectional')])
        press(key('PageDown')); yield 0.6
        run('Shot showui'); yield 1.5
        for _ in range(2):
            was = paused(); press(key('Escape')); yield 0.6
            walked.append(['back', was, paused()])

    run('planet.MenuPage pause'); yield 1.0
    here = pawn.get_actor_location()
    yield 2.0
    seen['moved while paused, cm'] = round((pawn.get_actor_location() - here).length(), 3)
    run('planet.MenuPlay'); yield 2.0

    # The view, the light and the other screen, for good; then a card of its own, which waits for a new start.
    for key, value in (('View', '110'), ('Bright', '4'), ('View', '90'), ('Bright', '0')):
        run('planet.Setting %s %s' % (key, value)); yield 1.5
        if value != '90':
            run('Shot showui'); yield 1.5
    if os.environ.get('MENU_SCREENS'):
        # Each screen in turn, in a window then whole; the log gives where the window went (LogTemp: Window).
        for whole in ('False', 'True'):
            run('planet.Setting WholeScreen ' + whole); yield 4.0
            for _ in range(2):
                run('planet.MenuPage display'); yield 1.0
                press('Enter'); yield 5.0      # the first line is the screen
                run('planet.Setting Screen'); run('planet.Window'); yield 1.0
                run('Shot showui'); yield 1.5
                run('planet.MenuPage keys'); yield 1.5
                run('Shot showui'); yield 1.5
                run('planet.MenuPlay'); yield 1.0
        run('planet.Setting WholeScreen False'); yield 3.0
        run('planet.Window'); yield 1.0
    card = os.environ.get('MENU_CARD', '')
    if card:
        run('planet.MenuPage display'); yield 1.0
        run('planet.Setting Adapter ' + card); yield 0.5
        press('Escape'); yield 1.0
        run('Shot showui'); yield 2.0
        if os.environ.get('MENU_RESTART'):
            C.results['done'] = True
            C.save()
            press('Enter'); yield 30.0
            return
        press('Escape'); yield 1.0
        C.results['later: out of the options, still in the menu'] = paused()
        run('planet.Setting Adapter')
        run('planet.MenuPlay'); yield 1.0
    seen['after'] = paused()
    run('Shot showui'); yield 2.0
    C.results['done'] = True
    C.save()
    run('quit')


C.start(scenario)
