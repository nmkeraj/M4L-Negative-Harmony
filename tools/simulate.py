"""Rough simulator of the device's message flow, for checking the patch logic without Max.
Usage: python3 tools/simulate.py "Negative Harmony.amxd" [more.amxd ...]
Assumes Max's right-to-left fan-out order. "circle echoes" = pictctrl outputs ints it receives."""
import shlex, json,re,sys
class Patch:
    def __init__(s,F):
        d=open(F,'rb').read(); p,_=json.JSONDecoder().raw_decode(d[48:].decode('utf-8','replace'))
        s.B={b['box']['id']:b['box'] for b in p['patcher']['boxes']}
        s.out={}
        for l in p['patcher']['lines']:
            pl=l['patchline']; s.out.setdefault(tuple(pl['source']),[]).append(tuple(pl['destination']))
        for k,v in s.out.items():  # Max: right-to-left (then bottom-to-top) fan-out order
            v.sort(key=lambda t:(-s.B[t[0]]['patching_rect'][0],-s.B[t[0]]['patching_rect'][1]))
        s.now=0; s.echo=False; s.st={k:{} for k in s.B}; s.midi=[]
        for k,b in s.B.items():
            if b.get('text')=='coll' and 'coll_data' in b:
                s.st[k]['c']={x['key']:x['value'] for x in b['coll_data']['data']}
    def emit(s,o,n,v):
        for (dd,di) in s.out.get((o,n),[]): s.recv(dd,di,v)
    def recv(s,o,inl,v):
        b=s.B[o]; mc=b['maxclass']; t=(b.get('text') or '').replace('\\,',''); st=s.st[o]; a=t.split()
        E=lambda n,x: s.emit(o,n,x)
        first=lambda x: x[0] if isinstance(x,list) else x
        if o=='obj-35': s.midi.append(tuple(v)); return
        if mc=='textbutton':
            if isinstance(v,str) and v.startswith('set '): st['on']=int(v.split()[1]); return
            if isinstance(v,str) and v!='click':
                a_=v.split(); st[a_[0]]=' '.join(a_[1:]); return
            if v=='click':
                if b.get('mode')==1: st['on']=1-st.get('on',0)
                E(0,b['text'])
            return
        if mc=='pictctrl':
            if isinstance(v,str) and v.startswith('set '): st['frame']=int(v.split()[1]); return
            st['frame']=first(v)
            if s.echo: E(0,first(v)*b.get('multiplier',1))
            return
        if t.startswith('spray'):
            if isinstance(v,list): E(v[0],v[1])
            return
        if mc=='toggle':
            if v=='bang': st['v']=1-st.get('v',0)
            else: st['v']=1 if first(v) else 0
            E(0,st['v']); return
        if mc=='comment' or t.startswith(('append','midiout')): return
        if mc in ('live.numbox','number','live.menu'):
            if isinstance(v,str) and v!='bang':
                a_=v.split(); st[a_[0]]=a_[1:]; return
            if v=='bang': E(0,st.get('v',0)); return
            v=first(v); st['v']=v; E(0,v); return
        if mc in('live.text','live.toggle','live.menu','live.tab'): st['v']=first(v); E(0,first(v)); return
        if mc=='message':
            if inl==0:
                if not re.fullmatch(r'[-\d\s,]+',t):
                    for part in t.split(','): E(0,part.strip())
                    return
                for part in t.split(','):
                    nums=[int(x) for x in part.split()]
                    if nums: E(0,nums if len(nums)>1 else nums[0])
            return
        if mc=='gswitch':
            if inl==0: st['c']=first(v)
            elif inl==(2 if st.get('c',0) else 1): E(0,v)
            return
        if a[0]=='unpack':
            for n in reversed(range(len(v))): E(n,v[n])
            return
        if a[0]=='t':
            for n in reversed(range(len(a)-1)):
                k=a[n+1]; E(n,'bang' if k=='b' else first(v) if k=='i' else v)
            return
        if a[0]=='gate':
            if inl==0: st['c']=first(v)
            elif st.get('c',0)>0: E(st['c']-1,v)
            return
        if a[0]=='sel':
            if inl==0:
                x=first(v); ks=[int(z) for z in a[1:]]
                E(ks.index(x),'bang') if x in ks else E(len(ks),x)
            return
        if a[0]=='zl' and a[1]=='lookup':
            if inl==1: st['l']=v.split() if isinstance(v,str) else v; return
            E(0,st['l'][first(v)]); return
        if a[0]=='sprintf':
            if inl==1: st['o']=first(v); return
            if a[1]=='symout': E(0,str(v)+str(st.get('o',0))); return
            E(0,'text '+str(v)+str(st.get('o',0))); return
        if t=='thispatcher':
            a_=str(v).split()
            q=shlex.split(str(v))
            if q[:2]==['script','sendbox'] and q[3]=='hint':
                k,=[k for k,bb in s.B.items() if bb.get('varname')==q[2]]
                assert len(q)==5; s.B[k]['hint']=q[4]; return
            if a_[:2]==['script','sendbox'] and a_[3]=='presentation_rect':
                k,=[k for k,bb in s.B.items() if bb.get('varname')==a_[2]]
                s.B[k]['presentation_rect']=[float(z) for z in a_[4:8]]
            return
        if t=='cpuclock': E(0,float(s.now)); return
        if t=='timer':
            if inl==0: st['t0']=s.now
            else: E(0,float(s.now-st.get('t0',0)))
            return
        if a[0]=='f':
            if inl==1: st['v']=first(v); return
            if v!='bang': st['v']=v
            E(0,st.get('v',0.0)); return
        if a[0]=='split':
            lo,hi=int(a[1]),int(a[2]); v=first(v); E(0 if lo<=v<=hi else 1,v); return
        if a[0]=='expr':
            ex=t[5:]
            if inl>0: st[inl]=first(v); return
            if isinstance(v,list):
                for i_,x_ in enumerate(v): st[i_]=x_
            else: st[0]=v
            ex=re.sub(r'\$[if](\d)',lambda m:str(st.get(int(m.group(1))-1,0)),ex).replace('&&',' and ').replace('||',' or ')
            E(0,int(eval(ex))); return
        if a[0] in '+-%/>':
            if 'arg' not in st: st['arg']=int(a[1]) if len(a)>1 else 0
            if v=='bang': return
            if inl==1: st['arg']=first(v); return
            x=first(v); y=st['arg']
            r={'+':lambda:x+y,'-':lambda:x-y,'%':lambda:x%y if y else 0,'/':lambda:int(x/y) if y else 0,'>':lambda:int(x>y)}[a[0]]()
            E(0,r); return
        if a[0]=='pak':
            if 'v' not in st: st['v']=[int(z) for z in a[1:]] or [0,0]
            st['v'][inl]=first(v); E(0,list(st['v'])); return
        if a[0]=='pack':
            if 'v' not in st: st['v']=[0]*max(2,len(a)-1)
            st['v'][inl]=first(v)
            if inl==0: E(0,list(st['v']))
            return
        if a[0]=='prepend': E(0,' '.join(a[1:]+[str(first(v))])); return
        if t=='zl rev': E(0,list(reversed(v))); return
        if a[0]=='i':
            if 'v' not in st and len(a)>1: st['v']=int(a[1])
            if inl==1: st['v']=first(v); return
            if v!='bang': st['v']=v
            E(0,st.get('v',0)); return
        if a[0]=='coll':
            c=st.setdefault('c',{})
            if isinstance(v,str) and v.startswith('remove '): c.pop(int(v.split()[1]),None); return
            if isinstance(v,list): c[v[0]]=v[1:]
            elif v in c: E(0,c[v] if len(c[v])>1 else c[v][0])
            return
        if a[0] in('midiparse','midiin','loadbang'): return
        raise Exception('unhandled '+t+' '+mc)
    def setroot(s,r): s.recv('obj-130',0,r)
    def note(s,n,v): s.midi.clear(); s.recv('obj-32',0,[n,v]) if False else s.emit('obj-32',0,[n,v]); return [m for m in s.midi]

def mk(F):
    """Patch with the load-time outputs Live gives: each live.tab sends its initial value."""
    P=Patch(F)
    for k,b in P.B.items():
        if b['maxclass']=='live.tab' or b.get('varname') in ('Circle layout','Note names','Mode'):
            P.recv(k,0,b['saved_attribute_attributes']['valueof'].get('parameter_initial',[0])[0])
    return P

if __name__=='__main__':
    names='C C# D D# E F F# G G# A A# B'.split()
    for label,F in [(f,f) for f in sys.argv[1:]]:
        print('=====',label)
        P=mk(F); P.recv('obj-4',0,0); P.setroot(0)
        for mode in (0,1):
            P.recv('obj-23',0,mode)
            outs=[P.note(n,100) for n in range(60,72)]
            print(' mode',mode,['Higher','Nearest'][mode],'shift per note C..B:',[ (o[0][0]-n) if o else None for n,o in zip(range(60,72),outs)])
            for n in range(60,72): P.note(n,0)
        P.recv('obj-23',0,1)
        print(' mirror in C:',[names[o[0][0]%12] for o in [P.note(n,100) for n in range(60,72)]]); [P.note(n,0) for n in range(60,72)]
        on=P.note(64,100); P.setroot(2); off=P.note(64,0); P.setroot(0)
        print(' hold E4, change root to D, release:',on,off)
        if P.B['obj-4']['maxclass']=='live.toggle':
            P.setroot(0); P.recv('obj-4',0,1)
            a=P.note(67,100); b_=P.note(67,0)
            print(' MIDI Root: tick, play G4 ->',a,b_,'Root',names[P.st['obj-130']['v']],'ticked',P.st['obj-4']['v'])
            c=P.note(67,100); P.note(67,0); print('   next G4 is mirrored ->',c)
            P.setroot(0); h=P.note(60,100); P.recv('obj-4',0,1); r_=P.note(60,0)
            print(' holding C4, tick, release C4 ->',h,r_,'Root still',names[P.st['obj-130']['v']],'still ticked',P.st['obj-4']['v'])
            P.note(30,100); P.note(30,0); print('   then F#1 sets Root ->',names[P.st['obj-130']['v']],'ticked',P.st['obj-4']['v'])
            P.recv('obj-4',0,0); P.setroot(0)
            r=P.note(7,100); P.note(7,0); print(' unticked, low note 7 is mirrored ->',r)
        else:
            P.recv('obj-4',0,1); r=P.note(7,100); r2=P.note(7,0)
            print(' NoteCtrl ON, note 7:',r,r2,'-> root',P.st['obj-130'].get('v'))
            P.recv('obj-4',0,0); P.setroot(0)
        if P.B['obj-23']['maxclass']=='live.menu':
            P.recv('obj-23',0,2); P.setroot(0)
            ch=[P.note(n,100)[0][0] for n in (60,64,67)]; [P.note(n,0) for n in (60,64,67)]
            nm=lambda n: names[n%12]+str(n//12-1)
            print(' Mirror, C major C4-E4-G4 ->',[nm(x) for x in ch])
            mel=[P.note(n,100)[0][0] for n in (60,62,64,65,67)]; [P.note(n,0) for n in (60,62,64,65,67)]
            print(' Mirror, rising C4 D4 E4 F4 G4 ->',[nm(x) for x in mel])
            P.setroot(7); ch=[P.note(n,100)[0][0] for n in (55,59,62)]; [P.note(n,0) for n in (55,59,62)]
            print(' Mirror, root G, G major G3-B3-D4 ->',[nm(x) for x in ch])
            P.recv('obj-23',0,1)
        for mode in ((0,1,2) if P.B['obj-23']['maxclass']=='live.menu' else (0,1)):
            P.recv('obj-23',0,mode); bad=[]
            for root in range(12):
                P.setroot(root)
                for n in range(128):
                    o=P.note(n,100); f=P.note(n,0)
                    ok=o and f and 0<=o[0][0]<=127 and f[0][0]==o[0][0] and (o[0][0]+n-2*root-7)%12==0 if True else 0
                    if not ok: bad.append((root,n,o,f))
            print(' mode',mode,'bad (root,note) over all 12 roots x 128 notes:',len(bad),bad[:3])
        info=[k for k,b in P.B.items() if b.get('varname')=='Info']
        if info:
            P=mk(F); tips={k:b['annotation'] for k,b in P.B.items() if b.get('annotation') and k!=info[0]}
            init=P.B[info[0]]['saved_attribute_attributes']['valueof']['parameter_initial'][0]
            shown0=[k for k in tips if P.B[k].get('hint')]
            P.recv(info[0],0,1); wrong=[k for k in tips if P.B[k].get('hint')!=tips[k]]
            P.recv(info[0],0,0); off=[k for k in tips if P.B[k]['hint']]
            P.setroot(0); P.recv('obj-23',0,1); o=P.note(64,100); P.note(64,0)
            print(' Info: default %s, tips shown at load %d; on shows all %d: %s; off leaves %d; Info tip stays: %s; notes still work: %s'%(['off','on'][init],len(shown0),len(tips),not wrong,len(off),bool(P.B[info[0]]['hint']),o==[(63,100)]))
        md=[k for k,b in P.B.items() if b.get('varname')=='Mode']
        if md:
            P=mk(F); nb={b['text']:k for k,b in P.B.items() if b['maxclass']=='textbutton' and b.get('presentation') and k not in('obj-24','obj-25')}
            faded=lambda: [n for n in names if P.st[nb[n]].get('textcolor','').endswith(('0.3','0.35'))]
            modes=P.B[md[0]]['saved_attribute_attributes']['valueof']['parameter_enum']
            res=[]
            for root,m in ((9,1),(9,4),(0,3),(0,0),(0,6),(7,2),(4,5)):
                P.setroot(root); P.recv(md[0],0,m); res.append('%s %s: %s'%(names[root],modes[m],' '.join(n for n in names if n not in faded())))
            P.setroot(0); P.recv(md[0],0,4); o=P.note(64,100); P.note(64,0); P.recv(md[0],0,1)
            print(' Mode keys |','; '.join(res),'| E4 in C Minor ->',o,'| back to C Major faded',faded())
        for echo in (False,True):
            P=mk(F); P.echo=echo
            btn={b['text']:k for k,b in P.B.items() if b['maxclass']=='textbutton'}
            try:
                out=[]
                dbl=bool({'cpuclock','timer'} & {b.get('text') for b in P.B.values()})
                for n in ['G','D#','B','B','C']:
                    P.now+=1000; P.midi.clear(); P.recv(btn[n],0,'click')
                    if dbl: P.now+=200; P.recv(btn[n],0,'click')
                    assert not P.midi, 'click sent MIDI'
                    r=P.st['obj-130'].get('v')
                    out.append(f"{n}->Root {names[r]} lit {[x for x in names if P.st[btn[x]].get('on')]}")
                print(' double-click notes' if dbl else ' click notes', '(circle echoes)' if echo else '(circle silent)', '; '.join(out))
            except RecursionError: print(' double-click notes' if dbl else ' click notes', '(circle echoes)' if echo else '(circle silent)', 'INFINITE LOOP')
        if bool({'cpuclock','timer'} & {b.get('text') for b in P.B.values()}):
            P=mk(F); btn={b['text']:k for k,b in P.B.items() if b['maxclass']=='textbutton'}; res=[]
            for gap,a_,b_ in ((650,'E','E'),(200,'E','F'),(480,'A','A'),(100,'D','D')):
                P.setroot(0); P.now+=5000; P.recv(btn[a_],0,'click'); P.now+=gap; P.recv(btn[b_],0,'click')
                res.append('%s,%s %dms -> Root %s'%(a_,b_,gap,names[P.st['obj-130'].get('v')]))
            print(' click timing (Root C first):','; '.join(res))
