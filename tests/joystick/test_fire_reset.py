"""Host regression; the executable entrypoint is generated only in a temp dir."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[2]

class FireResetRegression(unittest.TestCase):
    def test_public_api_match_reset(self):
        compiler=shutil.which('cc')
        if compiler is None:
            self.skipTest('A host C compiler is required; no result claimed')
        with tempfile.TemporaryDirectory(prefix='spaceduel-fire-reset-') as directory:
            temp=Path(directory)
            entry=temp/'entry.c'
            entry.write_text('int joystick_fire_reset_regression(void);\n'
                             'int main(void) { return joystick_fire_reset_regression(); }\n')
            program=temp/'fire-reset'
            command=[compiler,'-std=c99','-Wall','-Wextra','-Werror',
                     '-fsanitize=address,undefined',str(ROOT/'code/joystick/joystick.c'),
                     str(ROOT/'tests/joystick/fire_reset_regression.c'),str(entry),'-o',str(program)]
            build=subprocess.run(command,capture_output=True,text=True)
            self.assertEqual(build.returncode,0,build.stdout+build.stderr)
            result=subprocess.run([str(program)],capture_output=True,text=True)
            self.assertEqual(result.returncode,0,result.stdout+result.stderr)
            print(result.stdout.strip())

if __name__=='__main__':
    unittest.main()
