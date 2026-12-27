"""Simulate an aborted hold, then power down from a fresh cold boot in vpcemu-rs."""
import argparse
from pathlib import Path
import tempfile
import subprocess
import struct
import zlib

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ('emu','root','rom','fixture','scene','package'):
        parser.add_argument(name,type=lambda p:Path(p).resolve())
    args=parser.parse_args()
    rc=bytearray(args.fixture.read_bytes())
    pkg=args.package.read_bytes()
    assert len(rc)==2097152 and 56<len(pkg)<=56+0x1f8000-0x27000
    assert struct.unpack_from('<I',pkg,52)[0]==zlib.crc32(pkg[:52])
    assert struct.unpack_from('<I',pkg,24)[0]==zlib.crc32(pkg[56:])
    rc[0x26000:0x26038]=pkg[:56]
    rc[0x27000:0x27000+len(pkg)-56]=pkg[56:]
    with tempfile.TemporaryDirectory() as tmp:
        d=Path(tmp)
        (d/'boot.bin').write_bytes(rc)
        cmd=[args.emu,'stock','--sensors','--dvp','--adc1','812','--paper-sensor','present',
             '--root',args.root,'--bootrom',args.rom,'--trace','--flash','boot.bin','--timer3',
             '--te-ms','16.7','--scene',args.scene,'--seconds','11','--head-log','head',
             '--key','7:POWER:1.10','--key','9:POWER:1.85',
             '--shot','7.9:gauge.png','--shot','8.7:cancel.png','--shot','10.4:hold.png']
        result=subprocess.run(cmd,cwd=d,capture_output=True,check=True,timeout=180)
        log=result.stderr
        assert pkg[28:44] in log and b'first frame' in log
        assert b'power-off sequence sent' in log and b'EXCEPTION' not in log
        assert b'flash write attempt' not in log and not (d/'head').read_bytes()
        assert len({(d/name).read_bytes() for name in ['gauge.png','cancel.png','hold.png']})==3
        print('PASS cold start, cancel and power off',pkg[28:44].decode())
if __name__=='__main__':main()
