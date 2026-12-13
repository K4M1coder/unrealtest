import argparse
import json
import pathlib
import sys

from . import adopt, coverage, describe, designation, evaluation, finish, flow, install, inventory, release, rules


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
    whole = commands.add_parser('adopt', help='features, rules and reviewed specifications of a whole project')
    whole.add_argument('project')
    whole.add_argument('--agent', required=True, help='writes; reads the request on stdin, answers on stdout')
    whole.add_argument('--reviewer', required=True, help='another agent command, tries to refute each spec')
    whole.add_argument('--out', required=True, help='folder outside the project; run again to resume')
    whole.add_argument('--without-docs', action='store_true')
    whole.add_argument('--exclude', action='append', default=[])
    whole.add_argument('--max-features', type=int, default=12)
    whole.add_argument('--revisions', type=int, default=1, help='times the writer may correct a refused specification')
    whole.add_argument('--timeout', type=int, default=1800, help='seconds allowed to each agent call')
    end = commands.add_parser('finish', help='an agent finishes the open tasks in a copy; you get a patch')
    end.add_argument('project')
    end.add_argument('--agent', required=True, help='must be allowed to edit files in its folder')
    end.add_argument('--verify', required=True, help='command that proves the project works, run in the copy')
    end.add_argument('--out', required=True, help='folder outside the project')
    end.add_argument('--request', default='', help='something new to specify, then implement')
    end.add_argument('--timeout', type=int, default=3600)
    for command in (tell, whole, end):
        command.add_argument('--evaluator', help='agent that advises on the files left out of the copy')
    files = commands.add_parser('files', help='propose the list of files the agents may receive')
    files.add_argument('project')
    seen = commands.add_parser('cases', help='files left out: advice, and your answer when at a keyboard')
    seen.add_argument('project')
    seen.add_argument('--evaluator', help='agent that advises; it never receives a file')
    seen.add_argument('--timeout', type=int, default=600)
    for verb in ('allow', 'deny'):
        answer = commands.add_parser(verb, help='your decision about one file, for its present content')
        answer.add_argument('project')
        answer.add_argument('path')
        answer.add_argument('--reason', required=True)
    work = commands.add_parser('flow', help='one branch and worktree per agent: start a task, then finish it')
    work.add_argument('step', choices=['start', 'finish'])
    work.add_argument('project')
    work.add_argument('--agent', required=True)
    work.add_argument('--task', required=True)
    work.add_argument('--verify', help='finish: command that must succeed on the rebased work before merging')
    work.add_argument('--base', help='branch to merge into; by default the one checked out in the project')
    work.add_argument('--timeout', type=int, default=1800)
    log = commands.add_parser('changelog', help='Keep a Changelog and SemVer: start, check, or release a version')
    log.add_argument('step', choices=['start', 'check', 'release'])
    log.add_argument('project')
    norms = commands.add_parser('rules', help='engineering rules: write them into the project, or check them')
    norms.add_argument('step', choices=['start', 'check'])
    norms.add_argument('project')
    norms.add_argument('--since', help='check: revision from which commits must follow the rules')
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

    if args.command in ('files', 'cases', 'allow', 'deny'):
        sys.stdout.reconfigure(encoding='utf-8')
        try:
            if args.command == 'files':
                print('%d fichiers proposés dans %s : relisez-le' % (designation.propose(args.project),
                                                                     designation.LIST))
            elif args.command == 'cases':
                found = evaluation.review(args.project, args.evaluator, args.timeout,
                                          input if sys.stdin.isatty() else None)
                print(json.dumps(found, ensure_ascii=False, indent=1))
            else:
                designation.decide(args.project, args.path, args.command == 'allow', args.reason)
        except designation.Refused as why:
            sys.exit(str(why))
        return 0

    if args.command == 'rules':
        sys.stdout.reconfigure(encoding='utf-8')
        try:
            if args.step == 'start':
                print(rules.start(args.project))
                return 0
            problems = rules.check(args.project, args.since)
        except rules.Refused as why:
            sys.exit(str(why))
        print('\n'.join(problems) or 'aucun écart vérifiable (SOLID, KISS, DRY, DDD : par relecture)')
        return 1 if problems else 0

    if args.command == 'changelog':
        sys.stdout.reconfigure(encoding='utf-8')
        try:
            if args.step == 'start':
                release.start(args.project)
            elif args.step == 'release':
                print(release.release(args.project))
            else:
                problems = release.check(args.project)
                print('\n'.join(problems) or 'changelog et version cohérents')
                return 1 if problems else 0
        except release.Refused as why:
            sys.exit(str(why))
        return 0

    if args.command == 'flow':
        try:
            done = (flow.start(args.project, args.agent, args.task, args.base) if args.step == 'start'
                    else flow.finish(args.project, args.agent, args.task, args.verify, args.timeout, args.base))
        except flow.Refused as why:
            sys.exit(str(why))
        sys.stdout.reconfigure(encoding='utf-8')
        print(done if args.step == 'start' else json.dumps(done, ensure_ascii=False, indent=1))
        return 0

    if args.command in ('adopt', 'finish'):
        try:
            if args.command == 'adopt':
                report = adopt.adopt(args.project, args.agent, args.reviewer, args.out, not args.without_docs,
                                     args.exclude, args.max_features, args.timeout, args.revisions, args.evaluator)
            else:
                report = finish.finish(args.project, args.agent, args.verify, args.out, args.request, args.timeout,
                                       args.evaluator)
        except describe.Refused as why:
            sys.exit(str(why))
        sys.stdout.reconfigure(encoding='utf-8')
        print(json.dumps(report, ensure_ascii=False, indent=1))
        return 1 if report['problems'] else 0

    if args.command == 'describe':
        try:
            report = describe.describe(args.project, args.feature, args.name, args.agent, args.out,
                                       not args.without_docs, args.exclude, args.timeout, args.evaluator)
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
