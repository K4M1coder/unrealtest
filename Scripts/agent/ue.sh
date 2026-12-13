#!/bin/sh
# Run a Python file inside the open Unreal editor: sh Scripts/agent/ue.sh script.py
# Refuse when another agent holds the editor (Scripts/agent/coord.py).
python "$(dirname "$0")/coord.py" guard editor || exit 1
here=$(cd "$(dirname "$0")" && pwd)
python "$here/ue_python.py" < "$1" | python -c "import json,sys; d=json.load(sys.stdin); print(''.join(o['output'] for o in d['output'])); d.get('success') or sys.exit('FAILED %s' % d.get('result'))"
