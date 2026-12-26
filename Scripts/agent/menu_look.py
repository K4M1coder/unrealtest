"""Each page of the menu as the player sees it, then a walk through it with the keys alone (E22). Pictures in Saved/Screenshots.
Run: sh Scripts/agent/menu_look.sh   -> Saved/menu_10000000.json"""
import sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 3.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pawn = unreal.GameplayStatics.get_player_controller(w, 0).get_controlled_pawn()
    paused = lambda: unreal.GameplayStatics.is_game_paused(w)
    C.results['paused'] = seen = {}
    yield 15.0
    seen['main at the start'] = paused()
    run('Shot showui'); yield 2.0
    run('planet.MenuPlay'); yield 6.0
    seen['playing'] = paused()
    for page in ('pause', 'options', 'controls', 'world', 'picture'):
        run('planet.MenuPage ' + page); yield 1.5
        run('Shot showui'); yield 2.0
        seen[page] = paused()
    # With the keys alone: down to the options, in, down to the world, in, back twice, back to the game.
    run('planet.MenuPlay'); yield 2.0
    C.results['keys'] = walked = []
    press = lambda key: run('planet.PressKey ' + key)
    for down, enter, back in (('Down', 'Enter', 'Escape'), ('Gamepad_DPad_Down', 'Gamepad_FaceButton_Bottom', 'Gamepad_FaceButton_Right')):
        run('planet.MenuPage pause'); yield 1.0
        for key in (down, enter, down, enter):
            press(key); yield 0.5
        run('Shot showui'); yield 1.5
        for _ in range(3):
            before = paused(); press(back); yield 0.6
            walked.append([back, before, paused()])
    run('planet.MenuPage pause'); yield 1.0
    here = pawn.get_actor_location()
    yield 2.0
    seen['moved while paused, cm'] = round((pawn.get_actor_location() - here).length(), 3)
    run('planet.MenuPlay'); yield 3.0
    seen['after'] = paused()
    run('Shot showui'); yield 2.0
    C.results['done'] = True
    C.save()
    run('quit')


C.start(scenario)
