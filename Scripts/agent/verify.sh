#!/bin/sh
# Everything that must pass before merging. Close the editor first (32 GB of RAM).
dir=$(dirname "$0")
python "$dir/tasks.py" check && python "$dir/test_coord.py" && python "$dir/test_tasks.py" && sh "$dir/build.sh" && sh "$dir/test.sh"
