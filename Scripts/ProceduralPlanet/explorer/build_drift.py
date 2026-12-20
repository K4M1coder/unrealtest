"""NS_Drift : nuée portée par le vent (embruns, poussière, neige soufflée), réglée par paramètres utilisateur. Construit par les
outils Niagara du serveur MCP de l'éditeur : sh Scripts/agent/start_editor.sh, build_drift_material.py, puis python <ce fichier>."""
import json, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'agent'))
from mcp import call

TOOLS, SYSTEM, EMITTER = 'NiagaraToolsets.NiagaraToolset_System', '/Game/ProceduralPlanet/Explorer/NS_Drift.NS_Drift', 'Drift'
FLOAT, VECTOR, COLOR = '/Script/Niagara.NiagaraFloat', '/Script/CoreUObject.Vector3f', '/Script/CoreUObject.LinearColor'
SPAWN, UPDATE, RATE = 'ParticleSpawnScript', 'ParticleUpdateScript', 'EmitterUpdateScript'


def ref(path):
    return {'refPath': path}


def item(script=None, module=None, name=None, **more):
    r = {'system': ref(SYSTEM), 'emitterName': EMITTER}
    if script: r['scriptName'] = script
    if module: r['moduleName'] = module
    if name: r['inputNameStack'] = [name] if isinstance(name, str) else name
    r.update(more)
    return r


def put(script, module, name, struct, value):
    return call(TOOLS, 'SetStackInputData', {'stackInputRef': item(script, module, name), 'inputData': {'struct': ref(struct), 'value': value}})


def link(script, module, name, variable, kind):
    put(script, module, name, '/Script/NiagaraEditor.NiagaraExt_StackInputData_Linked',
        {'linkedVariable': {'name': variable, 'type': {'classStructOrEnum': ref(kind), 'bIsStatic': False}}})


def choose(script, module, name, label):
    """The value of an enum by the label shown in the editor."""
    now = call(TOOLS, 'GetStackInputData', {'stackInputRef': item(script, module, name)})
    now = now.get('value', now)
    now = now.get('value', now)
    base = now['enumName'].rstrip('0123456789')
    for i in range(24):
        try:
            out = put(script, module, name, '/Script/NiagaraEditor.NiagaraExt_StackInputData_Enum', {'enum': now['enum'], 'enumName': base + str(i)})
        except RuntimeError:
            continue
        if json.dumps(out).find('"displayName": "%s' % label) >= 0:
            return
    raise RuntimeError('%s has no value %s' % (name, label))


USER = (('Color', COLOR, {'r': 1.0, 'g': 1.0, 'b': 1.0, 'a': 0.3}), ('Rate', FLOAT, {'value': 0.0}), ('Wind', '/Script/CoreUObject.Vector', {'x': 300.0, 'y': 0.0, 'z': 0.0}),
        ('Rise', '/Script/CoreUObject.Vector', {'x': 0.0, 'y': 0.0, 'z': 100.0}), ('Fall', '/Script/CoreUObject.Vector', {'x': 0.0, 'y': 0.0, 'z': -60.0}),
        ('Box', '/Script/CoreUObject.Vector', {'x': 3000.0, 'y': 3000.0, 'z': 60.0}), ('Small', FLOAT, {'value': 60.0}), ('Large', FLOAT, {'value': 220.0}), ('Life', FLOAT, {'value': 3.0}))
if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    call(TOOLS, 'AddUserVariables', {'system': ref(SYSTEM), 'variablesToAdd': [
        {'name': 'User.' + n, 'type': {'classStructOrEnum': ref(VECTOR if k.endswith('.Vector') else k), 'bIsStatic': False}, 'defaultValue': {'struct': ref(k), 'value': v}} for n, k, v in USER]})
    for script, module in ((SPAWN, 'InitialMeshOrientation'), (UPDATE, 'AerodynamicDrag'), (UPDATE, 'Collision'), (UPDATE, 'AlignSpriteToMeshOrientation'), (UPDATE, 'AlignParticlesWithCollisionPlane')):
        call(TOOLS, 'RemoveModule', {'moduleRef': item(script, module)})
    choose(SPAWN, 'ShapeLocation', 'Shape Primitive', 'Box')
    for name in ('Surface Alignment Mode', 'Friction Mode'):
        choose(UPDATE, 'WindForce', name, 'None')
    link(RATE, 'SpawnRate', 'SpawnRate', 'User.Rate', FLOAT)
    link(SPAWN, 'InitializeParticle', 'Color', 'User.Color', COLOR)
    link(SPAWN, 'InitializeParticle', 'Uniform Sprite Size Min', 'User.Small', FLOAT)
    link(SPAWN, 'InitializeParticle', 'Uniform Sprite Size Max', 'User.Large', FLOAT)
    link(SPAWN, 'InitializeParticle', 'Lifetime Max', 'User.Life', FLOAT)
    put(SPAWN, 'InitializeParticle', 'Lifetime Min', FLOAT, {'value': 1.0})
    link(SPAWN, 'ShapeLocation', 'Box Size', 'User.Box', VECTOR)
    link(UPDATE, 'GravityForce', 'Gravity', 'User.Fall', VECTOR)
    link(UPDATE, 'WindForce', 'Wind Speed', 'User.Wind', VECTOR)
    call(TOOLS, 'AddModule', {'moduleLocationRef': item(SPAWN), 'moduleAsset': ref('/Niagara/Modules/Spawn/Velocity/AddVelocity.AddVelocity')})
    call(TOOLS, 'AddModule', {'moduleLocationRef': item(UPDATE), 'moduleAsset': ref('/Niagara/Modules/Update/Color/ScaleColor.ScaleColor')})
    # The wind acts through the drag, and the solver comes after every force.
    call(TOOLS, 'RemoveModule', {'moduleRef': item(UPDATE, 'SolveForcesAndVelocity')})
    call(TOOLS, 'AddModule', {'moduleLocationRef': item(UPDATE), 'moduleAsset': ref('/Niagara/Modules/Update/Forces/Drag.Drag')})
    put(UPDATE, 'Drag', 'Drag', FLOAT, {'value': 2.0})
    call(TOOLS, 'AddModule', {'moduleLocationRef': item(UPDATE), 'moduleAsset': ref('/Niagara/Modules/Solvers/SolveForcesAndVelocity.SolveForcesAndVelocity')})
    link(SPAWN, 'AddVelocity', 'Velocity', 'User.Rise', VECTOR)
    put(UPDATE, 'ScaleColor', 'Scale Alpha', '/Script/NiagaraEditor.NiagaraExt_StackInputData_HlslExpression', {'hlslExpression': 'sin(3.14159 * saturate(Particles.NormalizedAge))'})
    look = json.loads(call(TOOLS, 'GetRendererData', {'rendererRef': item(rendererIndex=0)})['propertyValues'])
    print(json.dumps({k: v for k, v in look.items() if k in ('Material', 'material', 'Alignment', 'FacingMode', 'SortMode')}))
    call(TOOLS, 'SetRendererData', {'rendererRef': item(rendererIndex=0), 'rendererData': {'propertyValues': json.dumps({'Material': ref('/Game/ProceduralPlanet/Explorer/M_Drift.M_Drift')})}})
    body = json.loads(call(TOOLS, 'GetEmitterData', {'emitterRef': item()})['propertyValues'])
    print(json.dumps({k: v for k, v in body.items() if 'ounds' in k or k == 'SimTarget'}))
    print(call(TOOLS, 'GetRendererData', {'rendererRef': item(rendererIndex=0)})['propertyValues'][:600])
    for issue in call(TOOLS, 'GetStackIssues', {'system': ref(SYSTEM)})['issues']:
        if issue['severity'] != 'Info':
            print(issue['severity'], issue['stackDisplayPath'], issue['longDescription'])
    json.dump(call(TOOLS, 'GetEmitterTopology', {'emitterRef': item()}), open(sys.argv[1], 'w', encoding='utf-8'))
    json.dump(call(TOOLS, 'GetEmitterInputValues', {'emitterRef': item()}), open(sys.argv[2], 'w', encoding='utf-8'))
