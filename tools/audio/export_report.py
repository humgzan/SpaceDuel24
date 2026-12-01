"""Export only the figures/data selected for the course rubric."""
from pathlib import Path
import shutil,json
from run_audio import validate_existing_run
from render_schematic import render
ROOT=Path(__file__).resolve().parents[2]

def main():
    src=ROOT.parent/'local-audio/runs/averaged';report=ROOT.parent/'Report'
    validate_existing_run(src,'averaged')
    figures=report/'figures/audio';data=report/'audio'
    figures.mkdir(parents=True,exist_ok=True);data.mkdir(parents=True,exist_ok=True)
    selected=[]
    for stem in ('01_showcase_comparison','05_pwm_detail','06_filter_response_analytical'):
        for ext in ('.png','.svg'):
            p=src/(stem+ext);shutil.copy2(p,figures/p.name);selected.append(p.name)
    for name in ('Digital_Demo.wav','Analog_Demo.wav','report_metrics.csv','timeline.csv','run-manifest.json'):
        shutil.copy2(src/name,data/name);selected.append(name)
    render(ROOT/'hardware/audio/ltspice/Audio_Simulation.asc',figures)
    from render_flow import render_flow
    manifest = json.loads((src / 'run-manifest.json').read_text(encoding='utf-8'))
    render_flow(figures, manifest['playback_volumes_percent'])
    (data/'export-index.json').write_text(json.dumps(selected,indent=2))
    print('Exported 5 figure subjects (PNG/SVG), 2 WAVs and essential metrics/manifest.')

if __name__=='__main__':main()
