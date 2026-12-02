"""Generate the original C synthesizer showcase and LTspice analog counterpart."""
import argparse
import hashlib
import json
import sys
from datetime import datetime, timezone
import csv
import os
from pathlib import Path
import re
import shutil
import subprocess
import wave
import time

import numpy as np
from scipy.signal import resample_poly, spectrogram
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.ticker import MaxNLocator, EngFormatter

ROOT = Path(__file__).resolve().parents[2]
SPICE = ROOT / 'hardware/audio/ltspice'
LIB = ROOT
RATE, WAV_RATE, CARRIER = 12500, 44100, 62500
DIGITAL_WAV_GAIN = .70
ANALOG_VOLTS_PER_FS = 1.5
DURATION_MS, PREROLL = 9500, .35
N = DURATION_MS * RATE // 1000
# Every interval includes its complete effect and a short gap. Music runs for one loop.
SECTIONS = [
    ('Start', 0, 600), ('P1 shot', 600, 1000), ('P2 shot', 1000, 1400),
    ('Hit', 1400, 1850), ('Explosion', 1850, 2500), ('Countdown', 2500, 2850),
    ('Timeout', 2850, 3700), ('Victory', 3700, 4600), ('Music only', 4600, 6500),
    ('Music + effects', 6500, 9500),
]
EVENTS = {
    0: ['audio_reset()', 'audio_set_master_volume(AUDIO_DEFAULT_MASTER_VOLUME)', 'audio_set_music_volume(AUDIO_DEFAULT_MUSIC_VOLUME)',
        'audio_set_effect_volume(AUDIO_DEFAULT_EFFECT_VOLUME)', 'audio_set_mute(false)', 'audio_play_effect(AUDIO_START)'],
    600: ['audio_play_effect(AUDIO_SHOT_P1)'], 1000: ['audio_play_effect(AUDIO_SHOT_P2)'],
    1400: ['audio_play_effect(AUDIO_HIT)'], 1850: ['audio_play_effect(AUDIO_EXPLOSION)'],
    2500: ['audio_play_effect(AUDIO_COUNTDOWN)'], 2850: ['audio_play_effect(AUDIO_TIMEOUT)'],
    3700: ['audio_play_effect(AUDIO_VICTORY)'], 4600: ['audio_start_music(AUDIO_TRACK_BATTLE)'],
    6300: ['audio_stop_music()'], 6500: ['audio_start_music(AUDIO_TRACK_BATTLE)'],
    7000: ['audio_play_effect(AUDIO_SHOT_P1)', 'audio_play_effect(AUDIO_SHOT_P2)'],
    7650: ['audio_play_effect(AUDIO_HIT)'], 8150: ['audio_play_effect(AUDIO_EXPLOSION)'],
    8850: ['audio_stop_music()'],
}
NAVY, TEAL, ORANGE, GREY = '#24446a', '#087e83', '#cf6b31', '#69798a'
plt.rcParams.update({'font.family':'DejaVu Sans','font.size':10,'axes.titlesize':12,
    'axes.labelsize':10,'axes.spines.top':False,'axes.spines.right':False,
    'axes.grid':True,'grid.alpha':.22,'grid.linewidth':.7,'figure.facecolor':'white',
    'savefig.facecolor':'white','svg.fonttype':'none','axes.axisbelow':True})


def say(s):
    """Print progress immediately, including during long external simulations."""
    print(s, flush=True)


def tool_path(override, names, candidates):
    """Resolve an explicit executable, PATH entry, or known install location."""
    if override:
        p = Path(override).expanduser()
        if p.is_file(): return str(p.resolve())
        found = shutil.which(override)
        if found: return found
        raise FileNotFoundError(override)
    for n in names:
        found = shutil.which(n)
        if found: return found
    for p in candidates:
        if p.is_file(): return str(p)
    raise FileNotFoundError(f'Cannot find {names[0]}; specify its executable path.')


def gcc_path(a):
    """Find a native host C compiler; XC16 cannot render a Windows executable."""
    return tool_path(a, ['gcc', 'gcc.exe'], [Path(r'C:\Strawberry\c\bin\gcc.exe'), Path(r'C:\msys64\ucrt64\bin\gcc.exe'),
        Path(r'C:\msys64\mingw64\bin\gcc.exe'), Path(r'C:\mingw64\bin\gcc.exe')])


def lt_path(a):
    """Find the installed LTspice batch executable."""
    dirs = [Path(os.environ.get('LOCALAPPDATA',''))/'Programs'/'ADI'/'LTspice',
        Path(os.environ.get('ProgramFiles',r'C:\Program Files'))/'ADI'/'LTspice',
        Path(os.environ.get('ProgramFiles',r'C:\Program Files'))/'LTC'/'LTspiceXVII',
        Path(os.environ.get('LOCALAPPDATA',''))/'LTspice']
    return tool_path(a, ['LTspice.exe','XVIIx64.exe','ltspice'],
        [d/n for d in dirs for n in ('LTspice.exe','XVIIx64.exe','LTspice64.exe')])


def generate_c(out):
    """Build a standalone translation unit with sample-indexed demo scheduling."""
    h = (LIB/'code/audio/audio.h').read_text(encoding="utf-8")
    c = (LIB/'code/audio/audio.c').read_text(encoding="utf-8").replace('#include "audio.h"','')
    old = 'static uint8_t sample(void)\n{'
    if c.count(old)!=1: raise ValueError('Synthesizer structure changed; review generator.')
    c = c.replace(old,'static void demo_tick(void);\nstatic uint8_t sample(void)\n{\n    demo_tick();')
    original = (LIB/'examples/audio/demo_script.inc').read_text(encoding="utf-8")
    trailer = original[original.index('#ifdef AUDIO_HOST_TEST'):]
    cases = '\n'.join(f'    case {ms*RATE//1000}:\n' + '\n'.join('        '+s+';' for s in statements)+'\n        break;' for ms,statements in EVENTS.items())
    script = f'''\n/* Standalone showcase; same sample-indexed schedule on PIC24 and host. */
#define DEMO_SAMPLES {N}UL
static uint32_t demo_position;

static void demo_tick(void)
{{
    switch (demo_position) {{
{cases}
    default: break;
    }}
    if (++demo_position == DEMO_SAMPLES)
        demo_position = 0;
}}
'''
    out.write_text('/* Generated standalone showcase. Compile alone. */\n'+h+'\n'+c+'\n'+script+'\n'+trailer)


def render(out, compiler):
    """Compile and run the actual C mixer; validate the unsigned 8-bit sample count."""
    source=out/'audio_showcase.c'; generate_c(source)
    exe=out/('render.exe' if os.name=='nt' else 'render')
    subprocess.run([compiler,'-std=c99','-O2','-Wall','-Wextra','-Werror','-DAUDIO_HOST_TEST',str(source),'-o',str(exe)],check=True)
    pcm=subprocess.check_output([str(exe.resolve())])
    if len(pcm)!=N: raise ValueError(f'Expected {N} bytes, received {len(pcm)}.')
    (out/'digital_pwm_counts.u8').write_bytes(pcm)
    exe.unlink()
    return np.frombuffer(pcm,dtype=np.uint8)


def wav16(path, y):
    """Write mono 44.1-kHz PCM16; return the number of pre-quantization clipped frames."""
    y=np.asarray(y,dtype=float)
    if not np.all(np.isfinite(y)): raise ValueError('Nonfinite WAV data')
    clipping=int(np.count_nonzero((y < -1)|(y > 1)))
    quant=np.clip(np.rint(y*32768),-32768,32767).astype('<i2')
    with wave.open(str(path),'wb') as w:
        w.setparams((1,2,WAV_RATE,0,'NONE','not compressed')); w.writeframes(quant.tobytes())
    with wave.open(str(path),'rb') as w:
        assert (w.getnchannels(),w.getsampwidth(),w.getframerate(),w.getnframes())==(1,2,WAV_RATE,len(y))
    return clipping


def make_pwm(counts, path, averaged=False):
    """Write 3.3-V PWL stimulus: averaged duty or 62.5-kHz edges, with preroll."""
    pre=int(round(PREROLL*RATE)); assert abs(pre/RATE-PREROLL)<1e-12
    u=np.concatenate((np.full(pre,128,dtype=np.uint8),counts))
    if averaged:
        # ZOH approximation of cycle average; does not simulate the switching carrier.
        t=np.arange(len(u))/RATE
        with path.open('w',newline='\n') as f:
            f.write(f'0 {3.3*u[0]/256:.9f}\n')
            for i in np.flatnonzero(np.diff(u.astype(int)))+1:
                f.write(f'{t[i]-1e-6:.12f} {3.3*u[i-1]/256:.9f}\n{t[i]:.12f} {3.3*u[i]/256:.9f}\n')
            f.write(f'{len(u)/RATE:.12f} {3.3*u[-1]/256:.9f}\n')
        return
    # Five 16-us PWM periods for each 80-us sample; 10-ns linear edge.
    duty=np.repeat(u.astype(np.float64)/256,5)
    if np.any((duty<=0)|(duty>=1)): raise ValueError('Unexpected extreme OC1RS value.')
    edge=1e-8
    with path.open('w',newline='\n') as f:
        for i in range(0,len(duty),20000):
            d=duty[i:i+20000]; t=np.arange(i,i+len(d))/CARRIER; fall=t+d/CARRIER
            # Rising edge begins at t; falling edge begins at exact compare time.
            # Four rows per carrier, always strictly increasing for duty 1..255.
            a=np.empty((len(d)*4,2)); a[0::4,0]=t; a[1::4,0]=t+edge
            a[2::4,0]=fall; a[3::4,0]=fall+edge
            a[:,1]=np.tile([0.,3.3,3.3,0.],len(d))
            np.savetxt(f,a,fmt=['%.12f','%.1f'],delimiter='\t')
        f.write(f'{len(u)/RATE:.12f}\t0.0\n')


def deck(out, averaged):
    """Build a reproducible analog deck using actual C output and named measurements."""
    shutil.copy2(SPICE/'LM386_approx.lib',out/'LM386_approx.lib')
    name='Analog_Averaged' if averaged else 'Analog_PWM'
    lines=(SPICE/'Audio_Simulation.cir').read_text(encoding="utf-8").splitlines()
    lines=[l for l in lines if not l.startswith(('.param','VMOD','VRAMP','BPWM','.tran','.include report_measurements','.wave','.end'))]
    lines[0]='* SpaceDuel24 showcase from actual C synthesizer duty counts'
    lines+=['VPWM PWM 0 PWL FILE="pwm_input.txt"',
        f'.tran 0 {PREROLL+N/RATE:.9f} 0 {"20u" if averaged else "500n"}',
        '.save V(PWM) V(LP) V(AMP_IN) V(AMP_OUT) V(SPK)',
        '.options plotwinsize=0',
        f'.meas tran SPK_RMS RMS V(SPK) FROM {PREROLL} TO {PREROLL+N/RATE}',
        '.meas tran SPK_POWER_MW PARAM 1000*SPK_RMS*SPK_RMS/4',
        f'.meas tran SPK_MAX MAX V(SPK) FROM {PREROLL} TO {PREROLL+N/RATE}',
        f'.meas tran SPK_MIN MIN V(SPK) FROM {PREROLL} TO {PREROLL+N/RATE}']
    for i,(_,a,b) in enumerate(SECTIONS,1):
        lines += [f'.meas tran S{i:02}_RMS RMS V(SPK) FROM {PREROLL+a/1000:.6f} TO {PREROLL+b/1000:.6f}',
            f'.meas tran S{i:02}_POWER_MW PARAM 1000*S{i:02}_RMS*S{i:02}_RMS/4']
    if not averaged:
        lines += [f'.meas tran PWM_T TRIG V(PWM) VAL=1.65 TD={PREROLL} RISE=1 TARG V(PWM) VAL=1.65 TD={PREROLL} RISE=2', '.meas tran PWM_HZ PARAM 1/PWM_T']
    f=out/(name+'.cir'); f.write_text('\n'.join(lines+['.end','']))
    return f



def create_schematic(out, cir, averaged):
    """Create the matching editable schematic and local symbol dependencies."""
    # Derive the showcase from the audited source schematic; pin 4 is at (1088,400).
    asc=(SPICE/'Audio_Simulation.asc').read_bytes().decode('latin1')
    lines=asc.splitlines(); clean=[]; skip=False
    remove_flags={'FLAG -96 992 mod','FLAG -96 1088 0','FLAG 512 992 ramp','FLAG 512 1088 0'}
    for line in lines:
        if line.startswith('SYMBOL '):
            skip=line.startswith(('SYMBOL SD_V -96 992 ','SYMBOL SD_V 512 992 '))
            if skip: continue
        elif not line.startswith(('WINDOW ','SYMATTR ')):
            skip=False
        if skip or line in remove_flags or line.startswith('TEXT '): continue
        if line.startswith('SYMBOL SD_B -96 800 '): line='SYMBOL SD_V -96 800 R0'
        if line=='SYMATTR InstName BPWM': line='SYMATTR InstName VPWM'
        if line.startswith('SYMATTR Value V=if('): line='SYMATTR Value PWL FILE="pwm_input.txt"'
        clean.append(line)
    d=cir.read_text(encoding="utf-8").splitlines()
    directives=[l for l in d if l.startswith(('.tran','.save','.options','.meas'))]
    (out/'showcase_measurements.inc').write_text('\n'.join(l for l in directives if not l.startswith('.tran'))+'\n')
    clean += ['TEXT 1504 752 Left 1 ;RLEAK: simulation-only DC reference', 'TEXT -104 -80 Left 2 ;SPACE DUEL 24 - AUDIO SHOWCASE',
              'TEXT 32 1184 Left 2 !.include LM386_approx.lib',
              'TEXT 640 1184 Left 2 !.include showcase_measurements.inc',
              'TEXT 32 1248 Left 2 !'+next(l for l in directives if l.startswith('.tran'))]
    (out/(cir.stem+'.asc')).write_bytes(('\r\n'.join(clean)+'\r\n').encode('latin1'))
    for symbol in SPICE.glob('*.asy'): shutil.copy2(symbol,out/symbol.name)
    # Use known-working 4-pane syntax; zoom to a 5-ms music interval, not the 9.5-s PWM trace.
    text=(SPICE/'Audio_Simulation.plt').read_text(encoding="utf-8")
    base=PREROLL+4.8
    text=text.replace("X: ('m',0,0.25,0.001,0.255)",f"X: (' ',3,{base:.3f},0.001,{base+.005:.3f})")
    (out/(cir.stem+'.plt')).write_bytes(text.replace('\n','\r\n').encode('ascii'))


def run_spice(exe, file):
    """Run a deck locally and require a successful, complete RAW/log output pair."""
    for suffix in ('.raw','.log','.op.raw'):
        file.with_suffix(suffix).unlink(missing_ok=True)
    say(f'LTspice batch: {file.name}')
    raw=file.with_suffix('.raw'); log=file.with_suffix('.log')
    started=time.monotonic()
    previous=0
    p=subprocess.Popen([exe,'-b','-Run',file.name],cwd=file.parent,
        creationflags=subprocess.CREATE_NO_WINDOW if os.name=='nt' else 0)
    try:
        while p.poll() is None:
            try: p.wait(timeout=5)
            except subprocess.TimeoutExpired:
                elapsed=time.monotonic()-started
                size=raw.stat().st_size if raw.exists() else 0
                growth=(size-previous)/1048576
                say(f'  RUNNING | {elapsed:7.1f} s | RAW {size/1048576:9.2f} MiB | change {growth:+.2f} MiB / 5 s | log {log.stat().st_size if log.exists() else 0} B')
                previous=size
    except KeyboardInterrupt:
        p.terminate()
        try: p.wait(timeout=10)
        except subprocess.TimeoutExpired: p.kill(); p.wait()
        raise
    say(f'  LTspice exited: {p.returncode} | elapsed {time.monotonic()-started:.1f} s')
    if p.returncode or not raw.is_file() or not log.is_file():
        raise RuntimeError(f'LTspice did not create a complete RAW/log pair. Check {log}.')
    log_text=log.read_bytes().decode('utf-8',errors='replace')
    if re.search(r"Measurement .*FAIL|Fatal Error",log_text,re.I):
        raise RuntimeError('LTspice measurement failed; do not publish plots: '+str(log))
    return raw


class Raw:
    """Memory-mapped LTspice unstepped, real transient data; no giant Python lists."""
    def __init__(self,path):
        self.path=Path(path)
        with self.path.open('rb') as f: head=f.read(1024*1024)
        for enc in ('utf-16-le','ascii'):
            for ending in ('\r\n','\n'):
                marker=('Binary:'+ending).encode(enc); pos=head.find(marker)
                if pos>=0: break
            if pos>=0: break
        else: raise ValueError('Expected a binary LTspice RAW file.')
        header=head[:pos].decode(enc).lstrip('\ufeff'); offset=pos+len(marker)
        def field(n): return re.search(r'^'+re.escape(n)+r':\s*([^\r\n]+)',header,re.M).group(1).strip()
        flags=field('Flags').lower().split()
        if 'real' not in flags or 'stepped' in flags or 'Transient Analysis' not in field('Plotname'):
            raise ValueError('Expected unstepped real transient RAW.')
        nv,n=int(field('No. Variables')),int(field('No. Points'))
        self.names=[s.lower() for s in re.findall(r'^\s*\d+\s+(\S+)\s+\S+.*$',header.split('Variables:')[-1],re.M)]
        if len(self.names)!=nv or n<2: raise ValueError('Unexpected RAW header')
        size=self.path.stat().st_size-offset
        if size==n*(8+4*(nv-1)): typ='<f4'
        elif size==n*8*nv: typ='<f8'
        else: raise ValueError('Incomplete or unsupported RAW binary layout')
        self.n=n; self.nv=nv; self.typ=typ; self.offset=offset; self.fast='fastaccess' in flags
        if self.fast: self.t=np.memmap(self.path,mode='r',dtype='<f8',offset=offset,shape=(n,))
        else:
            self.records=np.memmap(self.path,mode='r',dtype=np.dtype([('t','<f8'),('y',typ,(nv-1,))]),offset=offset,shape=(n,))
            self.t=self.records['t']
        # Negative LTspice timestamps can be used internally for compressed time values.
        # Do not silently accept them or nonmonotone records.
        if np.any(np.diff(self.t)<0) or not np.isfinite(self.t[-1]): raise ValueError('Invalid RAW time axis')
        self.t=np.ascontiguousarray(self.t)

    def channel(self,name):
        i=self.names.index(name.lower())-1
        if i<0: raise ValueError(name)
        if self.fast: return np.memmap(self.path,mode='r',dtype=self.typ,offset=self.offset+self.n*(8+i*np.dtype(self.typ).itemsize),shape=(self.n,))
        return self.records['y'][:,i]

    def window(self,name,a,b):
        """Return native samples only when the complete requested window is available."""
        if a < self.t[0]-1e-10 or b > self.t[-1]+1e-10 or b<=a:
            raise ValueError(f"Requested window {a}..{b} outside RAW {self.t[0]}..{self.t[-1]}")
        i=max(0,np.searchsorted(self.t,a)-1); j=min(self.n,np.searchsorted(self.t,b,side='right')+1)
        return self.t[i:j], np.asarray(self.channel(name)[i:j],dtype=float)

    def interp(self,name,t):
        """Interpolate within the recorded domain; never silently extrapolate endpoints."""
        if np.min(t)<self.t[0]-1e-10 or np.max(t)>self.t[-1]+1e-10:
            raise ValueError('Interpolation would extrapolate RAW data')
        if min(t)<self.t[0]-1e-9 or max(t)>self.t[-1]+1e-9: raise ValueError('Simulation incomplete for requested time range.')
        x,y=self.window(name,min(t),max(t)); return np.interp(t,x,y)


def savefig(fig, out, name):
    """Export the same figure as 300-dpi PNG and vector SVG, then release it."""
    for ext in ('png','svg'):
        fig.savefig(out/(name+'.'+ext),dpi=300 if ext=='png' else 150,bbox_inches='tight',pad_inches=.15)
    plt.close(fig)


def overview(out, digital, analog=None, mode='PWM'):
    """Show synchronized timelines; digital full scale and analog volts have different units."""
    t=np.arange(len(digital))/WAV_RATE
    fig,axs=plt.subplots(2 if analog is not None else 1,1,figsize=(13,7.0 if analog is not None else 4.5),sharex=True,layout='constrained',squeeze=False)
    for ax,y,color,label in [(axs[0,0],digital,NAVY,'Digital PCM (FS)')]+([(axs[1,0],analog,TEAL,'Speaker voltage (V)')] if analog is not None else []):
        ax.plot(t,y,color=color,lw=.6,rasterized=True); ax.set_ylabel(label)
        for i,(s,a,b) in enumerate(SECTIONS):
            if i%2==0: ax.axvspan(a/1000,b/1000,color=GREY,alpha=.07,lw=0)
            ax.axvline(a/1000,color=GREY,lw=.5,alpha=.6)
        ax.set_xlim(0,N/RATE); ax.yaxis.set_major_locator(MaxNLocator(5))
    ax=axs[0,0]
    for i,(name,a,b) in enumerate(SECTIONS,1):
        ax.text((a+b)/2000,1.025,str(i),transform=ax.get_xaxis_transform(),fontsize=9,ha='center',va='bottom',fontweight='bold')
    axs[-1,0].set_xlabel('Showcase time (s)')
    fig.suptitle('Audio showcase | '+(mode+' circuit simulation' if analog is not None else 'digital synthesis'),fontsize=15,fontweight='bold')
    fig.set_layout_engine(None)
    fig.subplots_adjust(left=.11,right=.97,top=.77,bottom=.28,hspace=.28)
    fig.text(.11,.145,'Digital trace precedes 0.70 WAV listening gain; analog trace is calibrated volts.',fontsize=8,color=GREY)
    fig.text(.11,.075,'   |   '.join(f'{i+1} {x[0]}' for i,x in enumerate(SECTIONS[:5])),fontsize=9)
    fig.text(.11,.025,'   |   '.join(f'{i+6} {x[0]}' for i,x in enumerate(SECTIONS[5:])),fontsize=9)
    savefig(fig,out,'01_showcase_'+('comparison' if analog is not None else 'digital'))






def filter_plot(out):
    """Compute the loaded passive network response, including nominal 50-kohm input."""
    f=np.geomspace(10,1e6,1800); w=2j*np.pi*f; rload=1/(1/2200+1/50000); z=50000+rload+1/(w*1e-6)
    zlp=1/(w*1e-8+1/z); lp=zlp/(5100+zlp); inp=lp*rload/z
    fig,ax=plt.subplots(figsize=(8.8,4.2),layout='constrained')
    ax.semilogx(f,20*np.log10(abs(lp)),color=NAVY,label='LP / PWM'); ax.semilogx(f,20*np.log10(abs(inp)),color=TEAL,label='AMP_IN / PWM'); ax.axvspan(220,3000,color=TEAL,alpha=.08,label='Typical audio band'); ax.axvline(CARRIER,color=ORANGE,ls='--',label='62.5 kHz carrier'); ax.set(xlabel='Frequency (Hz)',ylabel='Magnitude (dB)',xlim=(10,1e6),title='Passive input network | analytical loaded response'); ax.legend(loc='lower left',ncols=2,frameon=False,fontsize=8)
    savefig(fig,out,'06_filter_response_analytical')
    with (out/'filter_response_analytical.csv').open('w',newline='') as fp:
        cw=csv.writer(fp); cw.writerow(['frequency_Hz','LP_dB','AMP_IN_dB']);
        for freq in (220,440,880,1320,3000,3121,62500):
            cw.writerow([freq,*[round(float(np.interp(np.log(freq),np.log(f),20*np.log10(abs(x)))),5) for x in (lp,inp)]])




def analyze(out,counts,raw,averaged):
    """Remove preroll, resample analog voltage, and export calibrated audio and metrics."""
    if raw.t[-1]<PREROLL+N/RATE-1e-8: raise ValueError('LTspice RAW ended before the showcase finished.')
    # Interpolate at 352.8 kHz, then FIR low-pass + decimate to avoid aliasing PWM.
    hi_rate=WAV_RATE*8; x=PREROLL+np.arange(round(N/RATE*hi_rate))/hi_rate
    spk=raw.interp('v(spk)',x); analog=resample_poly(spk,1,8)
    digital=read_digital(out)
    clipped=wav16(out/'Analog_Demo.wav',analog / ANALOG_VOLTS_PER_FS)
    # Voltage-to-PCM calibration: 1.5 V = 1 full-scale. No normalization in this pair.
    with (out/'report_metrics.csv').open('w',newline='') as fp:
        cw=csv.writer(fp); cw.writerow(['section','start_s','end_s','digital_peak_FS','digital_RMS_FS','speaker_peak_V','speaker_RMS_V','speaker_DC_V','load_power_mW','AC_load_power_mW','WAV_clipped_frames','digital_limit_samples'])
        for label,a,b in [('All',0,DURATION_MS),*SECTIONS]:
            ds=digital[a*WAV_RATE//1000:b*WAV_RATE//1000]; ys=spk[a*hi_rate//1000:b*hi_rate//1000]
            # power estimate from uniformly interpolated 352.8-kHz samples, not acoustics
            avg=float(np.mean(ys)); rms=float(np.sqrt(np.mean(ys**2))); peak=float(np.max(np.abs(ys)))
            dc=counts[a*RATE//1000:b*RATE//1000]
            ac=rms*rms-avg*avg; wa=analog[a*WAV_RATE//1000:b*WAV_RATE//1000]
            cw.writerow([label,a/1000,b/1000,float(np.max(np.abs(ds))),float(np.sqrt(np.mean(ds**2))),peak,rms,avg,250*rms*rms,250*max(0,ac),int(np.count_nonzero(abs(wa)>ANALOG_VOLTS_PER_FS)),int(np.count_nonzero((dc==1)|(dc==255)))])
    overview(out,digital,analog,'averaged duty' if averaged else 'PWM')
    say(f'Analog WAV: {len(analog)/WAV_RATE:.3f} s, clipped output frames: {clipped}.')


def read_digital(out):
    """Decode PWM counts around 128 and band-limit the 12.5-kHz source to 44.1 kHz."""
    counts=np.frombuffer((out/'digital_pwm_counts.u8').read_bytes(),dtype=np.uint8)
    if len(counts)!=N: raise ValueError('Wrong digital sequence length')
    # Upsample the library's discrete samples (not carrier pulses); standard band-limited PCM.
    y=(counts.astype(float)-128)/128
    return resample_poly(y,441,125)[:round(N/RATE*WAV_RATE)]



def short_pwm(out, exe):
    """Run an independent 880-Hz carrier check; this is not the whole-game waveform."""
    target=out/'PWM_Detail.cir'
    shutil.copy2(SPICE/'PWM_Detail.cir',target)
    shutil.copy2(SPICE/'PWM_Detail.plt',out/'PWM_Detail.plt')
    shutil.copy2(SPICE/'LM386_approx.lib',out/'LM386_approx.lib')
    raw=Raw(run_spice(exe,target))
    fig,axs=plt.subplots(2,1,figsize=(9,5),sharex=True,layout='constrained')
    base=.00112
    for ax,node,color in zip(axs,['v(pwm)','v(lp)'],[NAVY,TEAL]):
        x,y=raw.window(node,base,base+.00016)
        ax.plot((x-base)*1e6,y,color=color,lw=1.2)
        ax.set_ylabel(node.upper()+' (V)'); ax.set_xlim(0,160)
        ax.xaxis.set_major_locator(MaxNLocator(8)); ax.yaxis.set_major_locator(MaxNLocator(5))
    axs[0].set_ylim(-.15,3.45); axs[-1].set_xlabel('Time (µs)')
    fig.suptitle('PWM switching and RC filtering | 880 Hz test tone',fontweight='bold')
    savefig(fig,out,'05_pwm_detail')


def write_manifest(out, mode, compiler):
    """Record input hashes and tool versions so plots can be traced to exact sources."""
    inputs = [LIB/'code/audio/audio.c', LIB/'code/audio/audio.h',
              LIB/'examples/audio/demo_script.inc', Path(__file__), *[p for p in SPICE.glob('*') if p.suffix in ('.asc','.asy','.cir','.lib','.inc','.plt')]]
    manifest = {'created_utc': datetime.now(timezone.utc).isoformat(), 'mode': mode,
        'python': sys.version, 'gcc': subprocess.check_output([compiler,'--version'],text=True).splitlines()[0],
        'duration_s': N/RATE, 'sample_rate_hz': RATE, 'carrier_hz': CARRIER,
        'playback_volumes_percent': {name:int(re.search(r'#define AUDIO_DEFAULT_'+name.upper()+r'_VOLUME (\d+)u', (LIB/'code/audio/audio.h').read_text()).group(1)) for name in ('master','music','effect')},
        'digital_wav_gain': DIGITAL_WAV_GAIN, 'analog_wav_volts_per_FS': ANALOG_VOLTS_PER_FS,
        'preroll_s': PREROLL, 'files': {str(p.relative_to(ROOT)):hashlib.sha256(p.read_bytes()).hexdigest()
        for p in inputs if p.is_file()}}
    (out/'run-manifest.json').write_text(json.dumps(manifest,indent=2))



def validate_existing_run(out, mode):
    """Reject old data when recorded input sources or simulation mode have changed."""
    manifest=out/'run-manifest.json'
    if not manifest.exists(): raise ValueError('No source manifest; rerun instead of reusing legacy RAW.')
    saved=json.loads(manifest.read_text(encoding='utf-8'))
    if saved['mode']!=mode: raise ValueError('RAW mode differs from requested mode.')
    for name,expected in saved['files'].items():
        path=ROOT/name
        if not path.exists() or hashlib.sha256(path.read_bytes()).hexdigest()!=expected:
            raise ValueError('Sources changed; regenerate results: '+name)

def main():
    """Coordinate generation, simulation and plotting with explicit run modes."""
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--gcc'); p.add_argument('--ltspice'); p.add_argument('--mode',choices=('pwm','averaged'),default='averaged')
    p.add_argument('--digital-only',action='store_true'); p.add_argument('--prepare-only',action='store_true',help='Generate PWM, schematic and deck without running LTspice.'); p.add_argument('--reuse-raw',type=Path,help='Analyze previously generated matching showcase RAW; does not run LTspice.')
    p.add_argument('--plot-only',action='store_true',help='Reuse existing matching RAW and digital counts; no compilation or simulation.'); p.add_argument('--skip-pwm-detail',action='store_true'); p.add_argument('--out',type=Path); a=p.parse_args()
    if sum(map(bool,[a.digital_only,a.prepare_only,a.reuse_raw,a.plot_only]))>1: p.error('Choose only one of --digital-only, --prepare-only, --reuse-raw')
    out=(a.out or ROOT.parent/'local-audio/runs'/('digital' if a.digital_only else a.mode)).resolve(); out.mkdir(parents=True,exist_ok=True)
    if a.plot_only:
        validate_existing_run(out,a.mode)
        counts=np.frombuffer((out/'digital_pwm_counts.u8').read_bytes(),dtype=np.uint8)
        digital=read_digital(out)
        say('Replot existing digital audio and analog RAW (if available).')
        overview(out,digital); filter_plot(out)
        rawpath=out/('Analog_Averaged.raw' if a.mode=='averaged' else 'Analog_PWM.raw')
        if rawpath.exists(): analyze(out,counts,Raw(rawpath),a.mode=='averaged')
        else: say('No matching analog RAW; digital plots only.')
        say(f'Complete: {out}'); return
    if a.reuse_raw: validate_existing_run(a.reuse_raw.resolve().parent,a.mode)
    # Prevent stale analog results from being presented as a successful new run.
    for pat in ('Analog_Demo*.wav','report_metrics.csv','*_comparison.*','04_*'):
        for old in out.glob(pat): old.unlink()
    say('Render actual optimized C library and showcase schedule.')
    compiler=gcc_path(a.gcc)
    (out/'run-manifest.json').unlink(missing_ok=True)
    counts=render(out,compiler); digital=read_digital(out)
    clip=wav16(out/'Digital_Demo.wav',digital*DIGITAL_WAV_GAIN); say(f'Digital WAV: {len(digital)/WAV_RATE:.3f} s; fixed PCM gain {DIGITAL_WAV_GAIN}; clipped frames: {clip}')
    with (out/'digital_metrics.csv').open('w',newline='') as fp:
        cw=csv.writer(fp); cw.writerow(['section','start_s','end_s','native_peak_FS','native_RMS_FS','duty_min_count','duty_max_count','digital_limit_samples','native_sample_count'])
        for name,aa,bb in [('All',0,DURATION_MS),*SECTIONS]:
            dc=counts[aa*RATE//1000:bb*RATE//1000]; y=(dc.astype(float)-128)/128
            cw.writerow([name,aa/1000,bb/1000,float(np.max(abs(y))),float(np.sqrt(np.mean(y*y))),int(dc.min()),int(dc.max()),int(np.count_nonzero((dc==1)|(dc==255))),len(dc)])
    overview(out,digital); filter_plot(out)
    with (out/'timeline.csv').open('w',newline='') as fp:
        cw=csv.writer(fp); cw.writerow(['section','start_ms','end_ms']); cw.writerows(SECTIONS)
    if a.digital_only: return
    averaged=a.mode=='averaged'
    if a.reuse_raw: rawpath=a.reuse_raw.resolve()
    else:
        say('Build PWL voltage stimulus and netlist.')
        make_pwm(counts,out/'pwm_input.txt',averaged); cir=deck(out,averaged)
        create_schematic(out,cir,averaged)
        if a.prepare_only: return
        rawpath=run_spice(lt_path(a.ltspice),cir)
    say('Analyze RAW, write WAV and report figures.')
    analyze(out,counts,Raw(rawpath),averaged)
    if averaged and not a.reuse_raw and not a.skip_pwm_detail:
        say('Short PWM switching verification (1.28 ms).')
        short_pwm(out,lt_path(a.ltspice))
    if not a.reuse_raw:
        write_manifest(out, a.mode, compiler)
    say(f'Complete: {out}')

if __name__=='__main__': main()
