#!/usr/bin/env python3
"""Real PTY regression for SIXEL, Kitty direct data, capability replies and history."""
import os, sys, tempfile, subprocess, pathlib, textwrap
binary=pathlib.Path(sys.argv[1] if len(sys.argv)>1 else "build/luvarek-terminal").resolve()
fixture=r'''
import os, tty, termios, select, time, base64, zlib, struct
def send(b):
    os.write(1,b)
def query(b,expected):
    before=termios.tcgetattr(0)
    try:
        tty.setraw(0);send(b);end=time.monotonic()+0.6;out=b''
        while time.monotonic()<end:
            if select.select([0],[],[],0.05)[0]:
                out+=os.read(0,4096)
                if expected in out:return True
        return False
    finally:termios.tcsetattr(0,termios.TCSANOW,before)
def kitty(header,data=b''):
    return b'\x1b_G'+header+b';'+data+b'\x1b\\'
def chunk(kind,data):
    return struct.pack(">I",len(data))+kind+data+struct.pack(">I",zlib.crc32(kind+data)&0xffffffff)
def png(rgb):
    return b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",40,24,8,6,0,0,0))+chunk(b"IDAT",zlib.compress((b"\0"+bytes(rgb)*40)*24))+chunk(b"IEND",b"")
q=(query(b'\x1b[c',b';4c') and query(b'\x1b[16t',b'\x1b[6;') and
   query(kitty(b'a=q,i=31,f=24,s=1,v=1',b'AAAA'),b'i=31;OK'))
rejected=query(kitty(b'a=T,i=32,f=100,t=f',base64.b64encode(b'/etc/shadow')),b'ENOTSUP')
send(b'\x1b[2J\x1b[H')
send(b'\x1b[1;2H SIXEL')
send(b'\x1b[2;2H\x1bP0;1;0q"1;1;48;24#1;2;100;0;68!48~-!48~-!48~-!48~\x1b\\')
send(b'\x1b[1;20H KITTY PNG')
data=base64.b64encode(png((0,222,255,255)))
send(b'\x1b[2;20H'+kitty(b'a=T,f=100,q=2,c=6,r=2,C=1,m=1',data[:40])+kitty(b'm=0',data[40:]))
send(b'\x1b[1;38H KITTY RGB + ZLIB')
raw=bytes([251,193,17])*48*24
send(b'\x1b[2;38H'+kitty(b'a=T,f=24,s=48,v=24,o=z,q=2,C=1',base64.b64encode(zlib.compress(raw))))
send(b'\x1b[6;1H\x1b_Ga=T;GRAPHICS_LEAK_MARKER\x1b\\AFTER_GRAPHICS\r\n')
print('GRAPHICS_QUERY_OK' if q else 'GRAPHICS_QUERY_FAILED', flush=True)
print('FILE_TRANSFER_REJECTED' if rejected else 'FILE_TRANSFER_NOT_REJECTED',flush=True)
'''
with tempfile.TemporaryDirectory() as tmp:
    p=pathlib.Path(tmp);(p/"runtime").mkdir(mode=0o700);(p/"config/luvarek-terminal").mkdir(parents=True)
    (p/"config/luvarek-terminal/settings.conf").write_text("[welcome]\nenabled=false\n")
    f=p/"fixture.py";f.write_text(fixture)
    env={**os.environ,"HOME":str(p),"XDG_CONFIG_HOME":str(p/"config"),"XDG_CACHE_HOME":str(p/"cache"),
         "XDG_RUNTIME_DIR":str(p/"runtime"),"QT_QPA_PLATFORM":"offscreen","LC_ALL":"C.UTF-8",
         "SHELL":"/bin/sh","LUVAREK_GRAPHICS_TEST":str(f)}
    subprocess.run([str(binary),"--self-test"],env=env,check=True,timeout=15)
