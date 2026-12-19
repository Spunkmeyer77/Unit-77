#!/usr/bin/env python3
"""Converts the calibrated ngspice netlists (development copies) into the circuit engine's dialect.
Single 15 V supply -> the engine's ground is mid-supply: every '0' becomes 'vm' at -7.5 V and VCC is +7.5 V,
so the op-amps' symmetric output clipping (+-vsat around the engine ground) lands at the real rails.
Trigger PWL -> input trig, TRNOISE -> input wn, PULSE squares -> inputs s1..s6."""
import re,sys
MODELS='''.model 2SC945 NPN(IS=1e-14 BF=300 BR=6 VAF=100)
.model 1SS53 D(IS=2.5n N=1.75 RS=0.6)
'''
def num(v):
    v=v.strip().lower(); m=re.match(r'([0-9.eE+-]+)(meg|[fpnumkg])?',v)
    mult={'f':1e-15,'p':1e-12,'n':1e-9,'u':1e-6,'m':1e-3,'k':1e3,'meg':1e6,'g':1e9}.get(m.group(2),1)
    return float(m.group(1))*mult
def evalexpr(e,params):
    env={k:num(v) for k,v in params.items()}
    e=re.sub(r'(\d)(meg|k|u|n|p|m)\b',lambda m: f"{m.group(1)}*{ {'meg':1e6,'k':1e3,'u':1e-6,'n':1e-9,'p':1e-12,'m':1e-3}[m.group(2)] }",e,flags=re.I)
    return repr(float(eval(e,{},env)))
def convert(src,out_node,title,controls=None):
    out=[f'* {title}','* generated from the calibrated development netlist (tools/netgen/convert.py)',MODELS.strip(),
         'VGND vm 0 -7.5']
    params={}
    for raw in open(src):
        l=raw.strip()
        if not l or l.startswith('*') or l.startswith('.include') or l.startswith('.tran') or l.startswith('.option'): continue
        if l.startswith('.control'): break
        if l.startswith('.param'):
            for k,v in re.findall(r'(\w+)=(\S+)',l): params[k]=v
            continue
        if l.startswith('.end'): break
        t=l.split()
        name=t[0]; k=name[0].upper()
        def nd(n): return 'vm' if n=='0' else n
        if k=='V':
            n1,n2=nd(t[1]),nd(t[2]); rest=' '.join(t[3:])
            if name.upper()=='VCC': out.append(f'VCC {n1} 0 7.5'); continue
            if 'PWL' in rest: out.append(f'{name} {n1} {n2} input trig'); continue
            if 'TRNOISE' in rest: out.append(f'{name} {n1} {n2} input wn'); continue
            if 'PULSE' in rest:
                m=re.match(r'V(\d)s',name); out.append(f'{name} {n1} {n2} input s{m.group(1)}'); continue
            if n1.startswith('clv') or 'CLOSED' in rest:
                out.append(f'{name} {n1} {n2} input closed'); continue
            out.append(f'{name} {n1} {n2} {rest}'); continue
        if k=='X':
            a,b,o=nd(t[1]),nd(t[2]),nd(t[3]); out.append(f'{name} {a} {b} {o} opamp 3meg 1e5 6.6 1'); continue
        nodes=[nd(x) for x in t[1:-1]] if k in 'RCDLQ' else t[1:]
        if k in 'RC':
            val=t[3]
            val=re.sub(r'\{([^}]+)\}',lambda m: evalexpr(m.group(1),params),val)
            val=val.replace('Meg','meg')
            out.append(f'{name} {nd(t[1])} {nd(t[2])} {val}'); continue
        if k=='D': out.append(f'{name} {nd(t[1])} {nd(t[2])} {t[3]}'); continue
        if k=='Q':
            c_,b_,e_=nd(t[1]),nd(t[2]),nd(t[3])
            out.append(f'{name} {c_} {b_} {e_} {t[4]}')
            continue
        raise SystemExit(f'unhandled: {l}')
    out.append(f'.output out {out_node} vm')
    for c in (controls or []): out.append(c)
    return '\n'.join(out)+'\n'
if __name__=='__main__':
    src,dst,node,title=sys.argv[1:5]
    open(dst,'w').write(convert(src,node,title))
