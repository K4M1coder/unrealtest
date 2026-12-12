# usage: shot.py out.jpg [x y z pitch yaw]  -> capture editor viewport through the MCP server
import sys, json, base64, requests, io
url='http://127.0.0.1:8000/mcp'
H={'Accept':'application/json, text/event-stream','Content-Type':'application/json'}
s=requests.Session()
def post(body): 
    return s.post(url,headers=H,json=body,timeout=180)
r=post({'jsonrpc':'2.0','id':1,'method':'initialize','params':{'protocolVersion':'2025-03-26','capabilities':{},'clientInfo':{'name':'shot','version':'1'}}}); H['Mcp-Session-Id']=r.headers['mcp-session-id']
post({'jsonrpc':'2.0','method':'notifications/initialized'})
out=sys.argv[1]
if len(sys.argv)>2 and sys.argv[2]=='editor':
    tool='CaptureEditorImage'; args={}
else:
    tool='CaptureViewport'
    args={'annotations':{'gridSpacing':0,'gridExtent':0,'gridHeight':0,'maxLabelDistance':0,'classFilter':{'refPath':'/Script/Engine.Actor'},'maxLabels':0}}
    if len(sys.argv)>2:
        x,y,z,p,w=map(float,sys.argv[2:7])
        args['captureTransform']={'location':{'x':x,'y':y,'z':z},'rotation':{'pitch':p,'yaw':w,'roll':0},'scale':{'x':1,'y':1,'z':1}}
r=post({'jsonrpc':'2.0','id':2,'method':'tools/call','params':{'name':'call_tool','arguments':{'toolset_name':'EditorToolset.EditorAppToolset','tool_name':tool,'arguments':args}}})
r.encoding='utf-8'
def find(o):
    if isinstance(o,dict):
        if 'data' in o and 'mimeType' in o: return o['data']
        for v in o.values():
            f=find(v)
            if f: return f
    elif isinstance(o,list):
        for v in o:
            f=find(v)
            if f: return f
    elif isinstance(o,str) and o[:1] in '{[':
        try: return find(json.loads(o))
        except Exception: return None
t=r.text
if t.lstrip().startswith(('event:','data:')): t=''.join(l[5:] for l in t.splitlines() if l.startswith('data:'))
j=json.loads(t); d=find(j)
if not d: print(t[:1500]); sys.exit(1)
raw=base64.b64decode(d)
try:
    from PIL import Image
    im=Image.open(io.BytesIO(raw)).convert('RGB'); im.thumbnail((1400,1400)); im.save(out,quality=85); print(out, im.size)
except ImportError:
    open(out,'wb').write(raw); print(out,len(raw))
