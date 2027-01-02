import re,json
segs={}; syms=[]
import os
for l in open(os.environ.get('DBG') or '../../build/royal_martinot.dbg'):
    if l.startswith('seg\t'):
        d=dict(re.findall(r'(\w+)=("[^"]*"|[^,\s]+)',l))
        if 'ooffs' in d: segs[d['id']]=(int(d['start'],16),int(d['ooffs']))
    elif l.startswith('sym\t') and 'type=lab' in l and 'seg=' in l:
        d=dict(re.findall(r'(\w+)=("[^"]*"|[^,\s]+)',l))
        n=d['name'].strip('"'); sid=d['seg']
        if sid not in segs: continue
        if not n.startswith('_'):
            if n.startswith('@') or n.startswith(':') or int(d['val'],16)<0xC000: continue
            n='.'+n
        st,oo=segs[sid]; v=int(d['val'],16); off=oo+(v-st)-16
        syms.append(['F' if v>=0xC000 else str(off//0x4000),v,n])
json.dump(syms,open(os.environ.get('OUT','syms.json'),'w'))
