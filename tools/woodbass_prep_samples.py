import soundfile as sf, numpy as np, glob, os, re, sys
OUT="/home/claude/ZEROFIVE/samples/WoodBass"
os.makedirs(OUT,exist_ok=True)
SR=44100
NAMES={'c':0,'d':2,'e':4,'f':5,'g':7,'a':9,'b':11}
def midi_of(name, octave_offset=0):
    m=re.match(r'([A-Ga-g])([#b]?)(-?\d)',name)
    n=NAMES[m.group(1).lower()]+(1 if m.group(2)=='#' else -1 if m.group(2)=='b' else 0)
    return 12*(int(m.group(3))+1+octave_offset)+n
def f0(x):
    x=x[int(0.15*SR):int(0.15*SR)+8192]
    if len(x)<4096: return 0
    x=x-x.mean(); c=np.correlate(x,x,'full')[len(x)-1:]
    lo,hi=int(SR/500),int(SR/28)
    lag=lo+np.argmax(c[lo:hi]); return SR/lag
def load(f):
    x,sr=sf.read(f,dtype='float32',always_2d=True); x=x.mean(axis=1)
    assert sr==SR, (f,sr)
    return x
def trim(x, maxlen, fade=0.08, thresh=0.0015):
    i=np.argmax(np.abs(x)>thresh*np.max(np.abs(x))*20) if np.max(np.abs(x))>0 else 0
    i=max(0,i-int(0.004*SR)); x=x[i:i+int(maxlen*SR)].copy()
    # tail fade
    nf=min(len(x),int(fade*SR)); x[-nf:]*=np.linspace(1,0,nf)**2
    # end where it is silent
    e=np.abs(x); idx=np.where(e>1e-4)[0]
    if len(idx): x=x[:min(len(x),idx[-1]+int(0.02*SR))]
    return x
def make_loop(x, a, b, xf=0.12):
    # bake a crossfade so that x[b] continues into x[a] smoothly
    a=int(a*SR); b=int(b*SR); n=int(xf*SR)
    if b>len(x)-1: b=len(x)-1
    t=np.linspace(0,1,n)
    seg=x[b-n:b]*(1-t)**0.5 + x[a-n:a]*t**0.5
    y=x[:b].copy(); y[b-n:b]=seg
    return y, a, b
manifest=[]
def write(setname, fname, x, root, vel, rr, loop=(0,0), peak=None):
    d=os.path.join(OUT,setname); os.makedirs(d,exist_ok=True)
    g=0.89/max(1e-6,np.max(np.abs(x))) if peak is None else peak
    sf.write(os.path.join(d,fname+'.flac'), np.clip(x*g,-1,1), SR, subtype='PCM_16')
    manifest.append(f"{setname}|{fname}.flac|{root}|{vel}|{rr}|{loop[0]}|{loop[1]}|{g:.4f}")
DB="/home/claude/samples/db"; VS="/home/claude/samples/vsco/Strings"
# ---- UPR1: Smolken pizz (vel: p=0 m=1 f=2) normalize per note keeping layer differences
for f in sorted(glob.glob(DB+"/pizz/pizz_*.wav")):
    b=os.path.basename(f)[:-4]; m=re.match(r'pizz_([a-g]b?)(\d)_([pmf])([a-d])',b)
    if not m: continue
    nm=m.group(1); root=midi_of(nm[0]+('b' if len(nm)>1 else '')+m.group(2))
    x=trim(load(f),3.2)
    vel={'p':0,'m':1,'f':2}[m.group(3)]; rr='abcd'.index(m.group(4))
    write("UPR1",b,x,root,vel,rr,peak=0.89/0.9*[0.35,0.6,1.0][vel]/max(1e-6,np.max(np.abs(x)))*np.max(np.abs(x)) if False else None)
# ---- UPR2: VSCO contrabass pizz (v1 soft -> 0, v3 loud -> 2)
for f in sorted(glob.glob(VS+"/Solo Contrabass/Pizz/*.wav")):
    b=os.path.basename(f)[:-4]; m=re.match(r'BKCtbss_Pizz_([A-G]#?)(-?\d)_v(\d)_rr(\d)',b)
    root=midi_of(m.group(1)+m.group(2),1)
    x=trim(load(f),2.8); write("UPR2",b,x,root,0 if m.group(3)=='1' else 2,int(m.group(4))-1)
# ---- ARC1: Smolken arco (p->0, f->1, ff->2; down rr0 up rr1) with loops
for f in sorted(glob.glob(DB+"/arco/arco_*_*_*.wav")):
    b=os.path.basename(f)[:-4]; m=re.match(r'arco_([a-g]b?)(\d)_(pp|p|mf|f|ff)_(down|up)',b)
    if not m or m.group(3) not in ('p','f','ff'): continue
    nm=m.group(1); root=midi_of(nm[0]+('b' if len(nm)>1 else '')+m.group(2))
    x=load(f); x=trim(x,3.0,fade=0.02)
    if len(x)<int(2.6*SR): continue
    y,a,bb=make_loop(x,1.0,2.7)
    write("ARC1",b,y,root,{'p':0,'f':1,'ff':2}[m.group(3)],0 if m.group(4)=='down' else 1,(a,bb))
# ---- ARC2: VSCO SusVib (con vibrato) loops
for f in sorted(glob.glob(VS+"/Solo Contrabass/SusVib/*.wav")):
    b=os.path.basename(f)[:-4]; m=re.match(r'BKCtbss_SusVib_([A-G]#?)(-?\d)_v(\d)_rr(\d)',b)
    root=midi_of(m.group(1)+m.group(2),1); x=trim(load(f),4.2,fade=0.02)
    y,a,bb=make_loop(x,1.5,4.0); write("ARC2",b,y,root,0 if m.group(3)=='1' else 2,0,(a,bb))
# ---- SPIC: VSCO spiccato
for f in sorted(glob.glob(VS+"/Solo Contrabass/Spic/*.wav")):
    b=os.path.basename(f)[:-4]; m=re.match(r'BKCtbss_Spic_([A-G]#?)(-?\d)_v(\d)_rr(\d)',b)
    root=midi_of(m.group(1)+m.group(2),1); x=trim(load(f),1.0)
    write("SPIC",b,x,root,0 if m.group(3)=='1' else 2,int(m.group(4))-1)
# ---- TREM: VSCO tremolo loops
for f in sorted(glob.glob(VS+"/Solo Contrabass/Trem/*.wav")):
    b=os.path.basename(f)[:-4]; m=re.match(r'BKCtbss_Trem_([A-G]#?)(-?\d)_v(\d)_rr(\d)',b)
    root=midi_of(m.group(1)+m.group(2),1); x=trim(load(f),3.6,fade=0.02)
    if len(x)<int(3.0*SR): continue
    y,a,bb=make_loop(x,1.2,3.4); write("TREM",b,y,root,0 if m.group(3)=='1' else 2,0,(a,bb))
# ---- CPIZ: VSCO cello section pizz (registro alto / caracter)
for f in sorted(glob.glob(VS+"/Cello Section/pizzT/*.wav")):
    b=os.path.basename(f)[:-4]; m=re.match(r'pizzT_([A-G]#?)(-?\d)_v(\d)_RR(\d)',b)
    if not m: continue
    root=midi_of(m.group(1)+m.group(2),0); x=trim(load(f),2.0)
    write("CPIZ",b,x,root,0 if m.group(3)=='1' else 2,int(m.group(4))-1)
# ---- NOIS: ruidos reales (slap, knuckle, thumps, mute, click)
keep=['body_slap_1','body_slap_2','body_slap_3','slap_1','slap_2','slap_3','slap_knuckle_1','slap_knuckle_2','low_thump_1','low_thump_2','high_thump',
      'click','click_2','mute_a','mute_c','mute_d','mute_g','mute_a2','mute_d2','mute_g2','strum_1','slap_resp_1','slap_resp_2']
for k in keep:
    f=DB+"/pizz/noises/pizz_noise_"+k+".wav"
    if os.path.exists(f): x=trim(load(f),1.2); write("NOIS",k,x,0,0,0)
open(OUT+"/manifest.txt","w").write("\n".join(manifest)+"\n")
print(len(manifest))
# pitch sanity
bad=0
for line in manifest:
    s,fn,root,*_=line.split('|'); root=int(root)
    if s=='NOIS': continue
    x,_=sf.read(os.path.join(OUT,s,fn),dtype='float32'); hz=f0(x)
    if hz<=0: continue
    est=69+12*np.log2(hz/440)
    d=((est-root+6)%12)-6
    if abs(d)>1.0: bad+=1; print("pitch?",s,fn,root,round(est,1))
print("bad",bad)
