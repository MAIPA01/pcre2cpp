#!/usr/bin/env python3
"""Commits the changes (optional), writes the commits after a base commit to one patch file and checks the patch.

The patch (git format-patch --binary --no-renames) is applied to clean worktrees of the base commit with git am and, as
on Windows (core.fileMode=false), with git apply: the trees of the results have to be the tree of HEAD. Without
--no-renames git apply of many commits loses the mode of a file moved in one of them and changed in a later one ("wrong
type"). Words given with --forbid (any case) and trailers of other authors must not be in the patch.

Example: python3 tools/patch/make_patch.py 953a8e6 ../pcre2cpp.patch --message "Lazy match ranges" --forbid word
"""
import argparse, pathlib, re, subprocess, sys, tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]


def git(*args, cwd=ROOT, **options):
    result = subprocess.run(['git', *args], cwd=cwd, capture_output=True, text=True, check=False, **options)
    if result.returncode != 0:
        raise RuntimeError(f'git {" ".join(args)} failed:\n{result.stdout}{result.stderr}'.strip())
    return result.stdout.strip()


def applied_tree(base, *commands):
    """Tree of a clean worktree of base after the git commands and a commit of every change."""
    with tempfile.TemporaryDirectory() as directory:
        worktree = pathlib.Path(directory) / 'check'
        git('worktree', 'add', '-q', '--detach', str(worktree), base)
        try:
            for command in commands:
                git(*command, cwd=worktree)
            return git('write-tree', cwd=worktree)
        finally:
            git('worktree', 'remove', '--force', str(worktree))


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('base', help='commit the patch is applied to')
    parser.add_argument('patch', type=pathlib.Path, help='output file')
    parser.add_argument('--message', help='commit every change (also new files) with this message first')
    parser.add_argument('--message-file', type=pathlib.Path, help='like --message, the message is read from the file')
    parser.add_argument('--forbid', action='append', default=[], help='word which must not be in the patch')
    args = parser.parse_args()

    if git('status', '--porcelain'):
        message = args.message_file.read_text(encoding='utf-8') if args.message_file else args.message
        if not message:
            sys.exit('error: uncommitted changes (use --message or --message-file)')
        git('add', '-A')
        git('commit', '-q', '-F', '-', input=message)

    base = git('rev-parse', '--verify', args.base + '^{commit}')
    if git('merge-base', base, 'HEAD') != base:
        sys.exit(f'error: {args.base} is not an ancestor of HEAD, rebase the commits on it first')
    commits = git('rev-list', '--count', f'{base}..HEAD')
    if commits == '0':
        sys.exit('error: no commits after the base')

    patch = subprocess.run(['git', 'format-patch', '--binary', '--no-renames', '--stdout', f'{base}..HEAD'], cwd=ROOT,
                           capture_output=True, check=True).stdout
    args.patch.write_bytes(patch)

    errors = []
    file, expected = str(args.patch.resolve()), git('rev-parse', 'HEAD^{tree}')
    author = ('-c', f'user.name={git("log", "-1", "--format=%an")}', '-c', f'user.email={git("log", "-1", "--format=%ae")}')
    windows = ('-c', 'core.fileMode=false')
    for name, commands in {
        'git am': [(*author, 'am', '-q', file)],
        # the modes of new files are written to the index by git apply --index
        'git apply': [(*windows, 'apply', file)],
        'git apply --index': [(*windows, 'apply', '--index', file)],
    }.items():
        try:
            tree = applied_tree(base, *commands)
            # git apply without --index changes only the files, their content is checked by the other ways
            if name != 'git apply' and tree != expected:
                errors.append(f'the tree after {name} differs from HEAD')
        except RuntimeError as error:
            errors.append(str(error))

    lines = patch.decode('utf-8', errors='replace').splitlines()
    for word in args.forbid:
        found = [line for line in lines if re.search(re.escape(word), line, re.IGNORECASE)]
        errors += [f'forbidden word "{word}": {line[:160]}' for line in found[:10]]
    if any(re.match(r'(Co-authored-by|Signed-off-by):', line, re.IGNORECASE) for line in lines):
        errors.append('the patch has trailers of other authors')

    authors = sorted(set(git('log', '--format=%an <%ae>', f'{base}..HEAD').splitlines()))
    print(f'{args.patch}: {len(patch) / 1024:.0f} KiB, {commits} commit(s) on {base[:7]}, author(s): {", ".join(authors)}')
    print(git('diff', '--shortstat', base, 'HEAD'))
    if errors:
        sys.exit('\n'.join(f'error: {error}' for error in errors))
    print('applies with git am and git apply, the same tree as HEAD')


if __name__ == '__main__':
    main()
