#!/usr/bin/env python3
"""Commits the changes (optional), writes the commits after a base commit to one patch file and checks the patch.

The check applies the patch with git am to a clean worktree of the base commit and compares the resulting tree with
HEAD; words given with --forbid must not be in the patch.

Example: python3 tools/patch/make_patch.py 953a8e6 ../pcre2cpp.patch --message "Lazy match ranges" --forbid word
"""
import argparse, pathlib, re, subprocess, sys, tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]


def git(*args, cwd=ROOT, check=True):
    return subprocess.run(['git', *args], cwd=cwd, capture_output=True, text=True, check=check).stdout.strip()


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('base', help='commit the patch starts from')
    parser.add_argument('output', type=pathlib.Path, help='patch file')
    parser.add_argument('--message', help='commit every change (also new files) with this message first')
    parser.add_argument('--message-file', type=pathlib.Path, help='like --message, the message is read from the file')
    parser.add_argument('--forbid', action='append', default=[], help='word which must not be in the patch')
    args = parser.parse_args()

    message = args.message_file.read_text() if args.message_file else args.message
    if message:
        git('add', '-A')
        subprocess.run(['git', 'commit', '-q', '-F', '-'], cwd=ROOT, input=message, text=True, check=True)
    if git('status', '--porcelain'):
        sys.exit('error: uncommitted changes (use --message)')

    patch = subprocess.run(['git', 'format-patch', '--binary', '--stdout', f'{args.base}..HEAD'], cwd=ROOT,
                           capture_output=True, check=True).stdout
    args.output.write_bytes(patch)

    with tempfile.TemporaryDirectory() as directory:
        worktree = pathlib.Path(directory) / 'check'
        git('worktree', 'add', '-q', '--detach', str(worktree), args.base)
        try:
            git('am', '-q', str(args.output.resolve()), cwd=worktree)
            applied = git('rev-parse', 'HEAD^{tree}', cwd=worktree) == git('rev-parse', 'HEAD^{tree}')
        except subprocess.CalledProcessError as error:
            applied = False
            print(error.stderr.strip())
        finally:
            git('worktree', 'remove', '--force', str(worktree))

    text = patch.decode(errors='replace')
    found = [word for word in args.forbid if re.search(re.escape(word), text, re.I)]
    commits = git('rev-list', '--count', f'{args.base}..HEAD')
    print(f'{args.output}: {len(patch) / 1024:.0f} KiB, {commits} commit(s), '
          f'{git("diff", "--shortstat", args.base, "HEAD")}')
    print(f'applies to {args.base} with the same tree: {"yes" if applied else "NO"}')
    print(f'forbidden words: {", ".join(found) if found else "none"}')
    return 0 if applied and not found else 1


if __name__ == '__main__':
    sys.exit(main())
