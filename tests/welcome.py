#!/usr/bin/env python3
"""Exercise actual native image rendering, settings, scrolling and copyable text."""
import os, struct, subprocess, tempfile, zlib, sys
from pathlib import Path

binary=Path(sys.argv[1] if len(sys.argv)>1 else "build/luvarek-terminal").resolve()
def chunk(kind,data):
    return struct.pack(">I",len(data))+kind+data+struct.pack(">I",zlib.crc32(kind+data)&0xffffffff)
def png(color=(255,0,173,255)):
    return b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",24,24,8,6,0,0,0))+chunk(b"IDAT",zlib.compress((b"\0"+bytes(color)*24)*24))+chunk(b"IEND",b"")
for title,enabled,image,fields in [
    ("personal image and all information",True,True,1023),
    ("welcome disabled",False,True,1023),
    ("text only and selected fields",True,False,8),
    ("image only",True,True,0),
]:
    with tempfile.TemporaryDirectory() as temp:
        home=Path(temp)
        runtime=home/"runtime";runtime.mkdir(mode=0o700)
        cfg=home/"config"/"luvarek-terminal";cfg.mkdir(parents=True)
        picture=home/"personal.png";picture.write_bytes(png())
        (cfg/"settings.conf").write_text(f"[welcome]\nenabled={str(enabled).lower()}\nimage={str(image).lower()}\npath={picture}\nsize=128\nfields={fields}\n")
        env={**os.environ,"HOME":str(home),"XDG_CONFIG_HOME":str(home/"config"),"XDG_CACHE_HOME":str(home/"cache"),
             "XDG_RUNTIME_DIR":str(runtime),"QT_QPA_PLATFORM":"offscreen","LC_ALL":"C.UTF-8","SHELL":"/bin/sh","LUVAREK_WELCOME_TEST":"1"}
        p=subprocess.run([str(binary),"--self-test"],env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=15)
        print(title+":",p.stdout.strip(),flush=True)
        assert p.returncode==0,(title,p.returncode)

# Save actual changes from the Preferences dialog on an existing running PTY.
with tempfile.TemporaryDirectory() as temp:
    home=Path(temp)
    runtime=home/"runtime";runtime.mkdir(mode=0o700)
    cfg=home/"config"/"luvarek-terminal";cfg.mkdir(parents=True)
    picture=home/"original.png";picture.write_bytes(png())
    alternative=home/"alternative.png";alternative.write_bytes(png((0,214,255,255)))
    (cfg/"settings.conf").write_text(f"[welcome]\nenabled=true\nimage=true\npath={picture}\nsize=128\nfields=1023\n")
    env={**os.environ,"HOME":str(home),"XDG_CONFIG_HOME":str(home/"config"),"XDG_CACHE_HOME":str(home/"cache"),
         "XDG_RUNTIME_DIR":str(runtime),"QT_QPA_PLATFORM":"offscreen","LC_ALL":"C.UTF-8","SHELL":"/bin/sh",
         "LUVAREK_WELCOME_TEST":"refresh","LUVAREK_WELCOME_NEXT_IMAGE":str(alternative)}
    p=subprocess.run([str(binary),"--self-test"],env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=20)
    print("Live welcome from Preferences:",p.stdout.strip(),flush=True)
    assert p.returncode==0,p.returncode
    settings=(cfg/"settings.conf").read_text()
    assert "size=96" in settings and f"path={alternative}" in settings and "fields=264" in settings
