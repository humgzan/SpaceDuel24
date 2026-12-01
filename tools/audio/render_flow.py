"""Generate the software/hardware block diagram required by the course rubric."""
from pathlib import Path
def render_flow(out, volumes):
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    from matplotlib.patches import FancyBboxPatch
    out=Path(out);out.mkdir(parents=True,exist_ok=True)
    fig,ax=plt.subplots(figsize=(12,6));ax.set_xlim(0,12);ax.set_ylim(0,6);ax.axis('off')
    def box(x,y,w,h,title,body):
        ax.add_patch(FancyBboxPatch((x,y),w,h,boxstyle='round,pad=0.08',facecolor='#edf5f7',edgecolor='#24446a'))
        ax.text(x+w/2,y+h-.28,title,ha='center',va='top',fontsize=11,fontweight='bold',color='#24446a')
        ax.text(x+w/2,y+.35,body,ha='center',va='bottom',fontsize=9,linespacing=1.4)
    def arrow(a,b):ax.annotate('',xy=b,xytext=a,arrowprops=dict(arrowstyle='->',color='#087e83',lw=2))
    box(.2,4.1,3.1,1.35,'Board initialization','16 MHz FCY / GPIO / PPS\nReserve T2, T3 and OC1')
    box(4.1,4.1,3.4,1.35,'Foreground audio API','Game events -> music / effects\nNonblocking requests; short T3 lock')
    box(8.3,4.1,3.4,1.35,'Fixed voice state','Melody + bass + two effects\nPriority allocation / volume / mute')
    arrow((3.4,4.8),(4,4.8));arrow((7.6,4.8),(8.2,4.8));arrow((10,4),(10,3.45))
    box(8.3,1.9,3.4,1.45,'Timer3 ISR: 12.5 kHz','DDS + envelope + mixing\nClamp duty to 1..255\nUpdate OC1RS every 80 us')
    box(4.1,1.9,3.4,1.45,'Timer2 / OC1: 62.5 kHz','Hardware PWM on RP7\nNo foreground delay loop')
    box(.2,1.9,3.1,1.45,'Analog output','RC filter / AC coupling\nLM386 / output capacitor / speaker')
    arrow((8.2,2.6),(7.6,2.6));arrow((4,2.6),(3.4,2.6))
    caption = "Shared defaults: master {master}% | music {music}% | effects {effect}%"
    ax.text(6, 1, caption.format(**volumes), ha="center", fontsize=11)
    ax.text(6,.55,'Simulation uses the same C mixer. Board timing and actual sound still require hardware tests.',ha='center',fontsize=9,color='#69798a')
    ax.set_title('SpaceDuel24 audio | reusable library and signal flow',fontsize=16,pad=12)
    for ext in ('png','svg'):fig.savefig(out/('00_audio_flow.'+ext),dpi=220,bbox_inches='tight')
    plt.close(fig)
