"""Render the 8.35-second bring-up demo; this differs from the 9.5-second report showcase."""
from pathlib import Path
import subprocess, tempfile, wave
p=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/"render"
    subprocess.run(["gcc","-std=c99","-O2","-DAUDIO_HOST_TEST",str(p/"examples/audio/audio_demo.c"),"-o",str(exe)],check=True)
    pcm=subprocess.check_output([str(exe)])
    assert len(pcm)==104375
    out = p.parent / "local-audio"
    out.mkdir(exist_ok=True)
    with wave.open(str(out / "audio_demo_8.35s.wav"), "wb") as w:
        w.setparams((1,1,12500,0,"NONE","not compressed")); w.writeframes(pcm)
