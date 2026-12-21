"""AI-assisted. Build three basic examples without accessing the programmer."""
import argparse
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
BOARD = ["code/board/board.c", "code/board/config_bits.c",
         "code/drivers/adc.c", "code/joystick/joystick.c"]
TARGETS = {
    "panel": ["examples/display/panel_check.c", "code/drivers/spi.c",
              "code/display/st7796.c"],
    "sticks": ["examples/joystick/main.c"],
    "tone": ["examples/audio/tone_check.c", "code/audio/audio.c"],
}
HOST = {
    "panel": ["code/display/st7796.c"],
    "sticks": ["code/joystick/joystick.c"],
    "tone": ["code/audio/audio.c", "-DAUDIO_HOST_TEST"],
}


def run(args):
    """Stop on any build error, assertion failure or stalled process."""
    subprocess.run(args, cwd=ROOT, check=True, timeout=60)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--xc16", type=Path, metavar="BIN",
                        help="XC16 bin directory. Compile and link PIC24 ELF files only.")
    parser.add_argument("--out", type=Path, help="New directory for XC16 output")
    args = parser.parse_args()
    if args.xc16:
        if not args.out:
            parser.error("--xc16 requires --out")
        cc = shutil.which("xc16-gcc", path=str(args.xc16.resolve()))
        if not cc:
            parser.error("xc16-gcc not found in the specified bin directory")
        run([cc, "--version"])
        out = args.out.resolve()
        out.mkdir(parents=True, exist_ok=False)
        for name, sources in TARGETS.items():
            image = out / (name + ".elf")
            run([cc, "-mcpu=24FJ64GA002", "-O0", "-Wall", *BOARD, *sources,
                 "-o", image])
            if not image.stat().st_size:
                raise RuntimeError("Empty image")
            print("PASS XC16 link", image, flush=True)
    else:
        if args.out:
            parser.error("--out is only used with --xc16")
        with TemporaryDirectory() as temp:
            for name, sources in HOST.items():
                # Check the original, non-test entry point as well as the harness.
                run(["gcc", "-std=c99", "-Wall", "-Wextra", "-Werror",
                     "-Itests/basic/mock", "-fsyntax-only", TARGETS[name][0]])
                exe = Path(temp) / (name + ".exe")
                run(["gcc", "-std=c99", "-Wall", "-Wextra", "-Werror",
                     "-DBASIC_HOST_TEST", "-Itests/basic/mock",
                     "tests/basic/" + name + ".c", *sources, "-o", exe])
                run([exe])
                print("PASS host", name, flush=True)


if __name__ == "__main__":
    main()
