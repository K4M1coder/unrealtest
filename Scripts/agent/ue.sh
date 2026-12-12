#!/bin/sh
# Run a Python file inside the open Unreal editor: sh Scripts/agent/ue.sh script.py
here=$(cd "$(dirname "$0")" && pwd)
python "$here/ue_python.py" < "$1" | python -c "import json,sys; d=json.load(sys.stdin); print(''.join(o['output'] for o in d['output'])); d.get('success') or print('FAILED', d.get('result'))"
