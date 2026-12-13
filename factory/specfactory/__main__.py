import argparse
import json
import pathlib
import sys

from . import coverage, inventory


def main():
    parser = argparse.ArgumentParser(prog='specfactory')
    commands = parser.add_subparsers(dest='command', required=True)
    take = commands.add_parser('inventory', help='what a project is made of; the project is only read')
    take.add_argument('project')
    take.add_argument('--out', required=True, help='JSON report, outside the project')
    truth = commands.add_parser('check', help='code no specification covers, and checked tasks without proof')
    truth.add_argument('project')
    truth.add_argument('--out', required=True, help='JSON report, outside the project')
    truth.add_argument('--verify', help='command that proves the project works; run inside it, so work on a copy')
    truth.add_argument('--timeout', type=int, default=1800, help='seconds allowed to the verification')
    args = parser.parse_args()

    project, out = pathlib.Path(args.project).resolve(), pathlib.Path(args.out).resolve()
    if out.is_relative_to(project):
        sys.exit('--out doit être hors du projet analysé')
    if args.command == 'inventory':
        report = inventory.take(project)
        summary = '%d fichiers, %s' % (len(report['files']), report['summary'])
    else:
        report = coverage.check(project, args.verify, args.timeout)
        summary = '\n'.join(report['problems'] + ['%d fonctionnalités, %d fichiers de code non couverts, %d problèmes'
                            % (len(report['features']), len(report['uncovered']), len(report['problems']))])
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(report, ensure_ascii=False, indent=1) + '\n', encoding='utf-8', newline='\n')
    sys.stdout.reconfigure(encoding='utf-8')
    print(summary)
    return 1 if report.get('problems') else 0


if __name__ == '__main__':
    sys.exit(main())
