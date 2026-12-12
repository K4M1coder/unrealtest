import json,sys,time
sys.path.insert(0,r'C:\Program Files\Epic Games\UE_5.8\Engine\Plugins\Experimental\PythonScriptPlugin\Content\Python')
import remote_execution
code=sys.stdin.read()
r=remote_execution.RemoteExecution();r.start()
try:
 for _ in range(50):
  nodes=[n for n in r.remote_nodes if n.get('project_root','').replace('\\','/').lower()=='h:/ue5.8/codexmcptest/']
  if nodes:break
  time.sleep(.1)
 if len(nodes)!=1: raise RuntimeError('Expected exactly one editor for project')
 r.open_command_connection(nodes[0]['node_id'])
 out=r.run_command(code,unattended=True,raise_on_failure=False)
 print(json.dumps(out,ensure_ascii=True))
finally:r.stop()
