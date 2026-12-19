"""AI-assisted static call-site audit for the current single-word C return types."""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]


def source(path):
    """Mask comments and string literals without changing source line numbers."""
    text = (ROOT / path).read_text(encoding="utf-8")
    return re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"',
                  lambda m: "\n" * m.group().count("\n"), text, flags=re.S)


def call_line(path, name):
    match = re.search(r"\b" + name + r"\s*\(", source(path))
    if not match:
        raise ValueError(f"No call to {name} in {path}")
    return source(path).count("\n", 0, match.start()) + 1


headers = {}
for path in sorted((ROOT / "code").glob("*/*.h")):
    for name in re.findall(r"^\s*\w+\s+(\w+)\s*\(", source(path), re.M):
        if name in headers:
            raise ValueError(f"Duplicate declaration for {name}")
        headers[name] = path.name

manual = (ROOT / "docs/library/tex/Library.tex").read_text(encoding="utf-8")
entries = re.findall(r"\\ttfamily\\bfseries \w+ (\w+)\(.*?\n.*?\n.*?Example\\quad (.*?)\\par",
                     manual.replace(r"\_", "_"))
if len(entries) != 63 or len(dict(entries)) != 63 or set(dict(entries)) != set(headers):
    raise ValueError("Check manual, public headers and expected API count")

groups = [
    ["game.h", "view.h", "board.h", "adc.h", "spi.h", "audio.h"],
    ["joystick.h", "st7796.h", "renderer.h"],
]
md = ["# Public API coverage matrix", "",
      "One direct call per function, checked against the example listed in Library.pdf. "
      "Line numbers refer to this checkout. This is source coverage, not execution coverage. "
      "audio_test_sample is host-only. See [Validation.pdf](../../Submission/Documentation/Appendices/Validation.pdf) for results.", "",
      "| Header | Function | Example and line |", "|---|---|---|"]
tex = []
for i, group in enumerate(groups):
    tex.extend([r"\clearpage", r"\subsection{" + ["Application, board, bus and audio",
                "Joystick, panel and renderer"][i] + "}",
                r"\captionof{table}{Direct calls in the example sources. Lines refer to \code{6388b9d}.}",
                r"{\footnotesize\renewcommand{\arraystretch}{1.17}",
                r"\begin{tabularx}{\linewidth}{@{}lYlr@{}}",
                r"\toprule Header & Function & Caller & Line\\\midrule"])
    for header in group:
        first = True
        for name, path in entries:
            if headers[name] != header:
                continue
            line = call_line(path, name)
            md.append(f"| {header} | `{name}` | [{path}#{line}](../../{path}#L{line}) |")
            caller = Path(path).name.replace("_", r"\_")
            tex.append((header if first else "") + r" & \texttt{" + name.replace("_", r"\_")
                       + "} & " + caller + " & " + str(line) + r"\\")
            first = False
    tex.extend([r"\bottomrule\end{tabularx}}",
                [r"\code{audio_test_sample} is available only in host tests. The ADC calls reside in the board adapter.",
                 r"The panel example illustrates the rectangle primitive. The game renderer also calls it in \code{code/display/renderer.c} at line " + str(call_line("code/display/renderer.c", "Siqi_ST7796_FillRect")) + "."][i]])
if len(md) - 6 != len(headers):
    raise ValueError("Unassigned header group")
for path, lines in [("docs/validation/coverage.md", md), ("docs/validation/tex/coverage.tex", tex)]:
    data = "\n".join(lines) + "\n"
    if "--write" in sys.argv:
        (ROOT / path).write_bytes(data.encode())
    elif (ROOT / path).read_text(encoding="utf-8") != data:
        raise ValueError(f"Stale matrix: {path}")
print("PASS 63 public declarations, 63 manual entries, 63 example call sites")
