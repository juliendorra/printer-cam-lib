"""Exercise the actual RC1 application writer via the project's emulator probe.
All changes are to a temporary emulated flash image. No USB device is opened.
"""
import argparse
from pathlib import Path
import struct
import subprocess
import tempfile
import zlib

def words(*v):
    return struct.pack('<%dI' % len(v),*v)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ('bench','root','rom','fixture','package'):
        parser.add_argument(name,type=lambda p:Path(p).resolve())
    a=parser.parse_args()
    rc=a.fixture.read_bytes()
    pkg=a.package.read_bytes()
    token=7321
    frames=[(1,words(token)),(2,words(token,211646,len(pkg),zlib.crc32(pkg)))]
    frames+=[(3,words(token,i)+pkg[i:i+4088]) for i in range(0,len(pkg),4088)]
    frames.append((4,words(token)))
    with tempfile.TemporaryDirectory() as tmp:
        d=Path(tmp)
        (d/'source.bin').write_bytes(rc)
        (d/'packets').write_bytes(b''.join(
            b'APXD\x01\x10\0\x01'+words(seq,cmd,len(p),0)+p
            for seq,(cmd,p) in enumerate(frames,1)))
        args=[a.bench,'stock','--sensors','--dvp','--adc1','812','--paper-sensor','present',
              '--root',a.root,'--bootrom',a.rom,'--trace','--flash','source.bin','--timer3',
              '--te-ms','16.7','--seconds','17','--head-log','head','--key','7:SHUTTER:0.25']
        log=subprocess.run(args,cwd=d,capture_output=True,check=True,timeout=180).stderr
        after=(d/'after.bin').read_bytes()
        assert b'COMMIT VERIFIED' in log and b'EXCEPTION' not in log
        assert len(after)==len(rc)==2097152
        assert after[:0x26000]==rc[:0x26000] and after[0x1f8000:]==rc[0x1f8000:]
        assert after[0x26000:0x26038]+after[0x27000:0x27000+len(pkg)-56]==pkg
        print('PASS RC1 installation',pkg[28:44].decode())
if __name__=='__main__':main()
