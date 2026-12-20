"""Calls a tool of the editor's MCP server from the command line or from a script (port 8010, the agents' editor).
python Scripts/agent/mcp.py <Toolset> <Tool> '<json arguments>'   ;   in Python: from mcp import call"""
import json, sys, time, urllib.request

URL = 'http://127.0.0.1:8010/mcp'
_session = {}


def _post(message):
    head = {'Content-Type': 'application/json', 'Accept': 'application/json, text/event-stream'}
    if 'id' in _session:
        head['Mcp-Session-Id'] = _session['id']
    with urllib.request.urlopen(urllib.request.Request(URL, json.dumps(message).encode('utf-8'), head), timeout=600) as answer:
        if answer.headers.get('Mcp-Session-Id'):
            _session['id'] = answer.headers['Mcp-Session-Id']
        found = None
        if 'event-stream' in (answer.headers.get('Content-Type') or ''):
            for line in answer:
                if line.startswith(b'data:'):
                    data = json.loads(line[5:].decode('utf-8'))
                    if data.get('id') == message.get('id') and ('result' in data or 'error' in data):
                        found = data
                        break
        else:
            body = answer.read().decode('utf-8')
            found = json.loads(body) if body.strip() else None
        return found


def call(toolset, tool, arguments=None):
    if 'id' not in _session:
        _post({'jsonrpc': '2.0', 'id': 1, 'method': 'initialize', 'params': {'protocolVersion': '2025-06-18', 'capabilities': {}, 'clientInfo': {'name': 'agent-script', 'version': '1'}}})
        _post({'jsonrpc': '2.0', 'method': 'notifications/initialized'})
    for _ in range(60):
        answer = _post({'jsonrpc': '2.0', 'id': int(time.time() * 1000), 'method': 'tools/call', 'params': {'name': 'call_tool', 'arguments': {'toolset_name': toolset, 'tool_name': tool, 'arguments': arguments or {}}}})
        if 'error' in answer:
            raise RuntimeError(answer['error'])
        text = '\n'.join(c.get('text', '') for c in answer['result'].get('content', []))
        if 'slow task' in text:
            time.sleep(3)
            continue
        if answer['result'].get('isError'):
            raise RuntimeError(text)
        try:
            return json.loads(text).get('returnValue')
        except (ValueError, AttributeError):
            return text
    raise RuntimeError('the editor stays busy')


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    print(json.dumps(call(sys.argv[1], sys.argv[2], json.loads(sys.argv[3]) if len(sys.argv) > 3 else {}), ensure_ascii=False, indent=1))
