#!/usr/bin/env python3
"""Capture the actual application with an isolated demo palette and Bash home."""
import os, pathlib, shutil, subprocess, sys, tempfile

root=pathlib.Path(__file__).resolve().parents[1]
binary=pathlib.Path(sys.argv[1] if len(sys.argv)>1 else root/"build/luvarek-terminal").resolve()
screens=root/"docs/screenshots"
if not shutil.which("fastfetch"):
    sys.exit("Fastfetch required for showcase captures")
for mode, filename in [("prompt","modern-prompt.png"),("sixel","fastfetch.png"),("kitty","fastfetch-kitty.png")]:
    with tempfile.TemporaryDirectory() as tmp:
        p=pathlib.Path(tmp); home=p/"demo"; home.mkdir()
        (p/"runtime").mkdir(mode=0o700)
        (p/"config/luvarek-terminal").mkdir(parents=True)
        (p/"config/fastfetch").mkdir()
        (p/"config/fastfetch/config.jsonc").write_text(
            '{"modules":["os","kernel","uptime","shell","memory","disk","terminal","colors"]}')
        project=home/"projects/luvarek-terminal"; project.mkdir(parents=True)
        subprocess.run(["git","init","-q","-b","main",str(project)],check=True)
        (project/"README.md").write_text("# Luvarek Terminal\n")
        (home/"Documents").mkdir()
        (home/".bashrc").write_text("# Isolated showcase session\n")
        shutil.copyfile(root/"assets/icons/hicolor/256x256/apps/luvarek-terminal.png",home/"logo.png")
        (p/"config/luvarek-terminal/settings.conf").write_text(
            "[welcome]\nenabled="+("true" if mode=="prompt" else "false")+"\nfields=316\nsize=112\n"
            "[prompt]\nstyle=2\nuser=false\nhost=false\ngit=true\n"
            "[profiles/Default]\nshell=/bin/bash\nblink=false\n")
        env={**os.environ,"HOME":str(home),"XDG_CONFIG_HOME":str(p/"config"),"XDG_CACHE_HOME":str(p/"cache"),
             "XDG_RUNTIME_DIR":str(p/"runtime"),"QT_QPA_PLATFORM":"offscreen","LC_ALL":"C.UTF-8",
             "SHELL":"/bin/bash","LUVAREK_SHOWCASE_CAPTURE":str(screens/filename),"LUVAREK_SHOWCASE_MODE":mode}
        subprocess.run([str(binary),"--self-test"],env=env,check=True,timeout=20)
