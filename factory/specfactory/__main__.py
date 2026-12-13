import argparse
import json
import pathlib
import sys

from . import inventory


def main():
    parser = argparse.ArgumentParser(prog='specfactory')
    commands = parser.add_subparsers(dest='command', required=True)
    take = commands.add_parser('inventory', help='what a project is made of; the project is only read')
    take.add_argument('project')
    take.add_argument('--out', required=True, help='JSON report, outside the project')
    args = parser.parse_args()

    project, out = pathlib.Path(args.project).resolve(), pathlib.Path(args.out).resolve()
    if out.is_relative_to(project):
        sys.exit('--out doit être hors du projet analysé')
    report = inventory.take(project)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(report, ensure_ascii=False, indent=1) + '\n', encoding='utf-8', newline='\n')
    print('%d fichiers, %s' % (len(report['files']), report['summary']))


if __name__ == '__main__':
    main()
