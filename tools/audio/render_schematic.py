"""Render a report figure from the project LTspice source and symbols."""

def parse(path):
    wires=[]; flags={}; parts=[]
    for line in path.read_bytes().decode('latin1').splitlines():
        t=line.split()
        if not t: continue
        if t[0]=='WIRE': wires.append((tuple(map(int,t[1:3])),tuple(map(int,t[3:5]))))
        elif t[0]=='FLAG': flags[tuple(map(int,t[1:3]))]=t[3]
        elif t[0]=='SYMBOL':
            assert t[4]=='R0', f'Unsupported transform: {line}'
            parts.append(dict(symbol=t[1],origin=tuple(map(int,t[2:4])),attrs={}))
        elif t[0]=='SYMATTR': parts[-1]['attrs'][t[1]]=' '.join(t[2:])
    for part in parts:
        attrs={}; pins=[]; graphics=[]
        for line in (path.parent/(part['symbol']+'.asy')).read_text().splitlines():
            t=line.split()
            if not t: continue
            if t[0]=='SYMATTR': attrs[t[1]]=' '.join(t[2:])
            elif t[0]=='PIN': pins.append(dict(point=(int(t[1])+part['origin'][0],int(t[2])+part['origin'][1])))
            elif t[0]=='PINATTR': pins[-1][t[1]]=' '.join(t[2:])
            elif t[0] in ('LINE','RECTANGLE','CIRCLE'): graphics.append(t)
        attrs.update(part['attrs']); part.update(attrs=attrs,pins=pins,graphics=graphics)
    return wires,flags,parts

def render(path,out):
    """Render actual source coordinates, not an independently redrawn circuit."""
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    from matplotlib.patches import Rectangle,Ellipse
    wires,flags,parts=parse(path)
    fig,ax=plt.subplots(figsize=(16,10))
    for a,b in wires: ax.plot([a[0],b[0]],[a[1],b[1]],color='#087e83',lw=1.2)
    for (x,y),name in flags.items():
        if name=='0':
            for dy,w in [(0,14),(5,9),(10,4)]: ax.plot([x-w,x+w],[y+dy,y+dy],color='#087e83',lw=1.2)
        else: ax.text(x,y-12,name,fontsize=8,color='#087e83')
    for p in parts:
        x,y=p['origin']
        for t in p['graphics']:
            a,b,c,d=map(int,t[2:6]); a+=x;c+=x;b+=y;d+=y
            if t[0]=='LINE': ax.plot([a,c],[b,d],color='#24446a',lw=1.4)
            elif t[0]=='RECTANGLE': ax.add_patch(Rectangle((a,b),c-a,d-b,fill=False,color='#24446a'))
            elif t[0]=='CIRCLE': ax.add_patch(Ellipse(((a+c)/2,(b+d)/2),abs(c-a),abs(d-b),fill=False,color='#24446a'))
        name=p['attrs']['InstName']; value=p['attrs'].get('Value','')
        if name=='U1':
            ax.text(x+128,y+65,'U1 / LM386',ha='center',fontsize=10)
            ax.text(x+128,y+100,'1, 7, 8 externally open',ha='center',fontsize=7)
            for pin in p['pins']:
                px,py=pin['point']; ax.plot(px,py,'o',ms=3,color='#cf6b31'); ax.text(px+8,py-8,pin.get('PinName',''),fontsize=8)
        else:
            caption=name+' '+value.replace('\xb5','u')
            if name=='RLEAK': caption+=' (sim only)'
            if len(caption)>30: caption=name+' (see source)'
            if p['symbol'] in ('SD_CH','SD_CH_POL','SD_RH'):
                ax.text(x+48,y+58,caption,fontsize=8,ha='center')
            else: ax.text(x+18,y+25,caption,fontsize=8)
    ax.set_title(path.stem+' | source-coordinate connectivity view\nLM386: pin 2 and pin 4 = GND; pin 6 = +5 V',fontsize=15)
    ax.set_xlim(-240,2190);ax.set_ylim(1150,0);ax.set_aspect('equal');ax.axis('off')
    out.mkdir(parents=True,exist_ok=True)
    for ext in ('png','svg'): fig.savefig(out/(path.stem+'_schematic.'+ext),dpi=180,bbox_inches='tight')
    plt.close(fig)

