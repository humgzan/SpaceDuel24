"""Host-only regression suite. AI-assisted. Run from any directory with GCC on PATH."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess
import os

ROOT = Path(__file__).resolve().parents[2]
os.chdir(ROOT)
with TemporaryDirectory() as temp:
    def check(name, sources, *flags):
        exe = Path(temp) / (name + ".exe")
        subprocess.run(["gcc", "-std=c99", "-Wall", "-Wextra", "-Werror",
                        "-I.", "-Icode/app", *flags, *sources.split(), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True, timeout=35)
        print("PASS", name, flush=True)

    check("rules", "tests/app/rules.c code/app/game.c")
    check("audio", "tests/audio/test.c code/audio/audio.c", "-DAUDIO_HOST_TEST")
    for mode, flags in [("sky", []), ("static", ["-DRENDERER_ENABLE_CLOUDS=0"]),
                        ("white", ["-DRENDERER_WHITE_BACKGROUND=1"])]:
        for bar in (0, 1):
            opts = flags + [f"-DRENDERER_HP_BAR={bar}"]
            check(f"slots-{mode}-{bar}", "tests/app/slots.c tests/display/renderer_slots.c code/display/renderer.c", *opts)
            check(f"round-{mode}-{bar}", "tests/app/round.c code/app/game.c code/app/view.c code/display/renderer.c code/joystick/joystick.c code/audio/audio.c", "-DAUDIO_HOST_TEST", *opts)
