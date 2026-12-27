from pathlib import Path
import json,struct,zlib,hashlib,change_game
here=Path(__file__).resolve().parents[1]/'include'
if not __debug__:
    raise RuntimeError("Package checks require normal Python mode")

def package(path,output,panorama=False):
    m=json.loads(path.read_text())
    assert m['board']=='vision-211646' and m['layout']=='standard'
    assert m['entry']==0x2180000 and m['clock_policy']=='sdk-pll1-144'
    banks=[(0x2180000,0x20000),(0x2220000,0xc0000),(0x22e0000,0x120000)]
    assert sorted(map(tuple,m['reservations']))==sorted(banks+[(0x2200000,0x4000),(0x2210000,0x10000),(0x2080000,0x80000)])
    assert len(m['segments']) in (2,3)
    parts=[]
    for row,(addr,limit) in zip(m['segments'],banks):
        assert row['address']==addr and 0<row['bytes']<=row['memory_bytes']<=limit
        part=(path.parent/row['file']).read_bytes()
        assert len(part)==row['bytes'] and hashlib.sha256(part).hexdigest()==row['sha256']
        parts.append(part)
    if len(parts)==2:parts.append(b'')
    a,b,c=map(len,parts)
    body=b''.join(parts)
    bid=m['build_id'].encode()
    assert len(bid)==16 and bid in parts[0] and b'PD1000-USB-RAM1\0' in parts[0]
    assert (not panorama or b'panorama_exit' in body) and b'return_to_updater' in body and len(body)<=0x1f8000-0x27000
    product=(path.parents[2]/'appotech-sdk/src/tusb/usb_tusb.c').read_text()
    import re
    names=re.findall(r'"(PD1000 - [A-Za-z0-9 ]+)"',product)
    assert len(names)==2 and names[0]==names[1] and names[0].encode()+b'\0' in body, "USB product string"
    head=struct.pack('<7I16s2I',0x31434450,211646,2,3,a,b,zlib.crc32(body),bid,c,0)
    blob=head+struct.pack('<I',zlib.crc32(head))+body
    output.write_bytes(blob)
    print(output.name,bid.decode(),len(blob),hashlib.sha256(blob).hexdigest())

def usb(app,game='game.h',extra='',panorama=False,switch=True):
    debug=app.parent/'appotech-sdk/src/debug.c'
    s=debug.read_text()
    a=s.index('    else if(operation==APXD_STORAGE',s.index('static void dispatch('))
    b=s.index('    put32(response+16,output)',a)
    s=s[:a]+'''    else if(operation==16 && space==APXD_MEMORY && width==1){
        status=pd_receiver(address,request+24,length,response+24);
        output=status?0:PD_REPLY;
    }else status=APXD_UNSUPPORTED;
'''+s[b:]
    a=s.index('expected=24+((')
    s=s[:a]+'expected=24+(request[5]==16?length:0)'+s[s.index(';',a):]
    receiver=(here/'receiver.h').read_text()
    s=s.replace('void apx_debug_reset(void) { received',receiver+'\nvoid apx_debug_reset(void) { pd_cancel();received')
    s=s.replace('static int protected_range(', 'static int __attribute__((unused)) protected_range(')
    s=s.replace('    apx_usb_poll();','''    apx_usb_poll();
    if(pd_report()==1 && apx_ticks()-request_start>5u*32768u){pd_cancel();report=3;}''')
    if switch:s=change_game.prepare(app,s,game,here/'verify.h',extra,panorama)
    debug.write_text(s)
    # Upstream reports all non-Silvergear boards as one camera without a
    # printer. Correct just this build's manifest to describe this target.
    meta=app.parent/'appotech-sdk/tools/manifest.py'
    caps="'cameras':2 if args.board=='silvergear-3222882' else 1,'printer':args.board=='silvergear-3222882'"
    assert meta.read_text().count(caps)==1
    meta.write_text(meta.read_text().replace(caps,"'cameras':2,'printer':True"))
