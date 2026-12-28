#!/usr/bin/env python3
"""Optional integration test with an installed Fastfetch and its image encoder."""
import os, pathlib, sys, tempfile, subprocess, struct, zlib, shutil
binary=pathlib.Path(sys.argv[1] if len(sys.argv)>1 else "build/luvarek-terminal").resolve()
ff=shutil.which("fastfetch")
if ff is None:
    print("SKIP: Fastfetch not installed")
    sys.exit(0)
def chunk(k,d):return struct.pack(">I",len(d))+k+d+struct.pack(">I",zlib.crc32(k+d)&0xffffffff)
# Nontrivial original two-color test image, no special treatment in terminal.
w,h=128,96
rows=b''.join(b'\0'+b''.join(bytes((240,20,170,255) if 8<x<120 and 8<y<88 else (25,110,130,255)) for x in range(w)) for y in range(h))
png=b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",w,h,8,6,0,0,0))+chunk(b"IDAT",zlib.compress(rows))+chunk(b"IEND",b"")
for mode in sys.argv[2:] or ["sixel","kitty"]:
    with tempfile.TemporaryDirectory() as temp:
        p=pathlib.Path(temp);(p/"runtime").mkdir(mode=0o700);(p/"config/luvarek-terminal").mkdir(parents=True)
        (p/"config/luvarek-terminal/settings.conf").write_text("[welcome]\nenabled=false\n")
        (p/"logo.png").write_bytes(png)
        args=[ff,"--logo",str(p/"logo.png"),"--logo-type",mode,"--logo-height","6","--logo-width","14","--structure","OS:Kernel:Memory","--show-errors","true","--pipe","false"]
        f=p/"fixture.py"
        f.write_text("import os,subprocess\nos.write(1,b'\\x1b[2J\\x1b[H')\nr=subprocess.run("+repr(args)+")\nprint('Fastfetch status:',r.returncode,flush=True)\n")
        env={**os.environ,"HOME":str(p),"XDG_CONFIG_HOME":str(p/"config"),"XDG_CACHE_HOME":str(p/"cache"),
             "XDG_RUNTIME_DIR":str(p/"runtime"),"QT_QPA_PLATFORM":"offscreen","LC_ALL":"C.UTF-8","SHELL":"/bin/sh",
             "LUVAREK_FASTFETCH_TEST":str(f)}
        if mode!="sixel":env.pop("LUVAREK_FASTFETCH_CAPTURE",None)
        print("Testing fastfetch",mode,flush=True)
        subprocess.run([str(binary),"--self-test"],env=env,check=True,timeout=12)
