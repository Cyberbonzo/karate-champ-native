from pathlib import Path
import re, zipfile, hashlib, sys
root=Path(__file__).resolve().parent
sys.path.insert(0,str(root/'tools'))
import z80
archive=zipfile.ZipFile(sys.argv[1])
import json
for name, digest in json.loads((root/'chips.json').read_text()).items():
    if archive.getinfo(name).file_size > 8192 or hashlib.sha1(archive.read(name)).hexdigest()!=digest:
        raise SystemExit("Wrong chip: "+name)
out=Path(sys.argv[2])
out.mkdir(parents=True,exist_ok=True)
def rom(i):return archive.read(f'b{i:03}.bin')
roms=[b''.join(rom(i) for i in seq) for seq in (range(14,20),range(26,19,-1))]
graphics=rom(0)+bytes(8192)+rom(1)+bytes(8192)+b''.join(rom(i) for i in (13,4,12,3,11,2,7,10,6,9,5,8))+b''.join(archive.read('br'+str(i)) for i in (27,26,25))
(out/'assets.bin').write_bytes(b''.join(roms)+graphics)
bodies={}
tables=[]
for mem in roms:
    rows=[]
    for pc in range(len(mem)):
        ins=z80.decode(mem,pc)
        params=[]
        def immediate(match):
            params.append(int(match[0],16));return 'n.p'+str(len(params))
        body=' '.join(ins.lines)
        body=re.sub(r'0x[0-9a-fA-F]+',immediate,body)
        flow=ins.flow
        if ins.interp:
            op=mem[pc]
            if op in (0xd3,0xdb) and pc+1<len(mem):
                ins.length=2;ins.cycles=11;params=[mem[pc+1]]
                body=('c.bus.Out((uint16_t(c.r[7])<<8)|n.p1,c.r[7]);' if op==0xd3 else 'c.r[7]=c.bus.In((uint16_t(c.r[7])<<8)|n.p1);')
                flow='next'
            else:
                body='c.interpreted++; c.Interpret(c.pc); return;'
                flow='fallback'
        if flow!='fallback':
            body='c.refresh += '+str(ins.refresh)+'; '+body
            if flow in ('cond','djnz','ccall','cret','repeat'):
                condition={'djnz':'--c.r[0]','repeat':'again'}.get(flow,ins.cond)
                destination={'cret':'c.Pop()','repeat':'c.pc'}.get(flow,'n.target')
                push='c.Push(n.next); ' if flow=='ccall' else ''
                body+=f' if ({condition}) {{ {push}c.pc={destination}; c.cycles += {ins.taken}; return; }}'
            if flow=='call':body+=' c.Push(n.next);'
            dest={'call':'n.target','branch':'n.target','return':'to','jump':'to'}.get(flow,'n.next')
            body+=f' c.pc={dest}; c.cycles+={ins.cycles};'
        idx=bodies.setdefault(body,len(bodies))
        assert len(params)<=4
        rows.append((idx,(pc+ins.length)&65535,ins.target or 0,*params))
    tables.append(rows)
with (out/'translation.cpp').open('w') as f:
    print('#include "board.h"\nusing namespace cps2recomp;',file=f)
    for body,idx in bodies.items():print(f'static void op{idx}(Z80 &c,const Site &n) {{ {body} }}',file=f)
    for name,rows in zip(('maincode','audiocode'),tables):
        print(f'const Site {name}[]={{',file=f)
        for idx,*values in rows:print('{op%d,'%idx+','.join(map(str,values))+'},',file=f)
        print('};',file=f)
print('Translated',*(len(a) for a in tables),'ROM addresses;',len(bodies),'compiled instruction bodies')
