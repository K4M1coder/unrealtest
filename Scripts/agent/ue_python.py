import base64,json,pathlib,sys,time
ROOT=pathlib.Path(__file__).resolve().parents[2].as_posix().lower()+'/'
sys.path.insert(0,r'C:\Program Files\Epic Games\UE_5.8\Engine\Plugins\Experimental\PythonScriptPlugin\Content\Python')
import remote_execution
# Sent encoded: the editor takes a command that mentions a .py name for a file to load.
code='import base64;exec(base64.b64decode("%s").decode("utf-8"))'%base64.b64encode(sys.stdin.buffer.read()).decode()
r=remote_execution.RemoteExecution();r.start()
try:
 for _ in range(50):
  nodes=[n for n in r.remote_nodes if n.get('project_root','').replace('\\','/').lower()==ROOT]
  if nodes:break
  time.sleep(.1)
 if len(nodes)!=1: raise RuntimeError('Expected exactly one editor for project')
 r.open_command_connection(nodes[0]['node_id'])
 out=r.run_command(code,unattended=True,raise_on_failure=False)
 print(json.dumps(out,ensure_ascii=True))
finally:r.stop()
