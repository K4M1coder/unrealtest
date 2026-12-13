import argparse
import json
import pathlib
import sys

from . import coverage, describe, install, inventory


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
    put = commands.add_parser('install', help='set up Spec Kit; never replaces a file of the project')
    put.add_argument('project')
    put.add_argument('--mode', required=True, choices=['new', 'adopt'])
    put.add_argument('--integration', default='claude', help='agent integration known to `specify`')
    drop = commands.add_parser('uninstall', help='remove what install added and nobody changed since')
    drop.add_argument('project')
    tell = commands.add_parser('describe', help='an agent specifies one feature from a copy; its evidence is checked')
    tell.add_argument('project')
    tell.add_argument('--feature', required=True, help='what to specify, in words')
    tell.add_argument('--name', required=True, help='folder of the spec, e.g. 001-login')
    tell.add_argument('--agent', required=True, help='command reading the request on stdin, answering on stdout')
    tell.add_argument('--out', required=True, help='folder outside the project')
    tell.add_argument('--without-docs', action='store_true', help='blind run: the agent sees code only')
    tell.add_argument('--exclude', action='append', default=[], help='path prefix left out of the copy')
    tell.add_argument('--timeout', type=int, default=1800)
    args = parser.parse_args()

    if args.command in ('install', 'uninstall'):
        try:
            report = (install.install(args.project, args.mode, install.spec_kit(args.integration))
                      if args.command == 'install' else install.uninstall(args.project))
        except install.Refused as why:
            sys.exit(str(why))
        sys.stdout.reconfigure(encoding='utf-8')
        print(json.dumps(report, ensure_ascii=False, indent=1))
        return 0

    if args.command == 'describe':
        try:
            report = describe.describe(args.project, args.feature, args.name, args.agent, args.out,
                                       not args.without_docs, args.exclude, args.timeout)
        except describe.Refused as why:
            sys.exit(str(why))
        sys.stdout.reconfigure(encoding='utf-8')
        print(json.dumps(report, ensure_ascii=False, indent=1))
        return 1 if report['problems'] else 0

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
