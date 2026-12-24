import os
import pathlib
import subprocess
import tempfile
import unittest

SCRIPT = pathlib.Path(__file__).parents[1] / 'check_private_paths.sh'
# Git's own bash: on Windows the one on PATH can be the WSL launcher.
BASH = 'bash'
if os.name == 'nt':
    exec_path = subprocess.check_output(['git', '--exec-path'], text=True).strip()
    BASH = str(pathlib.Path(exec_path).parents[2] / 'bin' / 'bash.exe')
# Assembled here so this file passes the check it tests.
B, S = '\\', '/'
HOME, USERS = S + 'home' + S, 'Users'


class PrivatePathsTest(unittest.TestCase):
    def run_check(self, text, name='a.txt', git=True):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            (root / 'tools').mkdir()
            (root / 'tools' / SCRIPT.name).write_bytes(SCRIPT.read_bytes().replace(b'\r\n', b'\n'))
            (root / name).parent.mkdir(exist_ok=True)
            (root / name).write_text(text + '\n', encoding='utf-8')
            env = dict(os.environ, GIT_CEILING_DIRECTORIES=str(root.parent))
            if git:
                subprocess.run(['git', 'init', '-q'], cwd=root, check=True, env=env)
                subprocess.run(['git', 'add', '-A'], cwd=root, check=True, env=env)
            return subprocess.run([BASH, 'tools/' + SCRIPT.name], cwd=root, env=env,
                                  capture_output=True).returncode

    def test_machine_local_paths_fail(self):
        for path in ('C:' + B + USERS + B + 'x',
                     'C:' + B * 2 + USERS + B * 2 + 'x',
                     'c:' + S + USERS + S + 'x',
                     'D:' + B + 'Captures',
                     S + 'mnt' + S + 'nas' + S + 'clips',
                     HOME + 'x',
                     HOME + 'X' + S + 'data',
                     S + 'root' + S + 'data',
                     HOME + 'web_username'):
            with self.subTest(path=path):
                self.assertEqual(self.run_check('open ' + path), 1)

    def test_docs_are_scanned(self):
        self.assertEqual(self.run_check(HOME + 'x', 'docs/a.md'), 1)

    def test_a_placeholder_does_not_hide_a_path_on_its_line(self):
        self.assertEqual(self.run_check(HOME + '<user> ' + HOME + 'x'), 1)

    def test_placeholders_pass(self):
        for path in (HOME + '<user>' + S + 'data',
                     HOME + '...',
                     HOME + 'web_user',
                     'C:' + B + USERS + B + '...',
                     'C:' + B + USERS + B + '<name>' + B + 'x',
                     B * 2 + 'host' + B + 'share',
                     'C:' + B + USERS + B + '%USERNAME%' + B + 'AppData',
                     'https://example.com' + HOME + 'index.html',
                     'a tree' + S + 'root' + S + 'leaf'):
            with self.subTest(path=path):
                self.assertEqual(self.run_check('open ' + path), 0)

    def test_outside_git_is_an_error(self):
        self.assertEqual(self.run_check('nothing', git=False), 2)


if __name__ == '__main__':
    unittest.main()
