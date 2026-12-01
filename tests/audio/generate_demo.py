"""Generate a standalone demo by combining the canonical library and schedule."""
import argparse
from pathlib import Path


def main():
    repo = Path(__file__).resolve().parents[2]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=repo / "examples/audio/audio_demo.c")
    args = parser.parse_args()

    header = (repo / "code/audio/audio.h").read_text(encoding="utf-8")
    source = (repo / "code/audio/audio.c").read_text(encoding="utf-8")
    source = source.replace('#include "audio.h"', "")
    sample = "static uint8_t sample(void)\n{"
    if source.count(sample) != 1:
        raise ValueError("Could not find the library's sample function for the demo scheduler")
    # The standalone demo advances its event schedule once per generated sample.
    source = source.replace(sample, f"static void demo_tick(void);\n{sample}\n    demo_tick();")
    schedule = (repo / "examples/audio/demo_script.inc").read_text(encoding="utf-8")
    args.output.write_text(
        "/* Generated standalone demo: compile this file alone. */\n"
        + header + "\n" + source + "\n" + schedule,
        encoding="utf-8",
    )


if __name__ == "__main__":
    main()
