#!/usr/bin/env python3
"""Opt-in Bash integration: original startup and PROMPT_COMMAND remain active."""
import os, pathlib, shutil, subprocess, sys, tempfile
binary=pathlib.Path(sys.argv[1] if len(sys.argv)>1 else "build/luvarek-terminal").resolve()
for style,mode in [(0,"system"),(1,"classic"),(2,"modern")]:
    with tempfile.TemporaryDirectory() as tmp:
        p=pathlib.Path(tmp);(p/"runtime").mkdir(mode=0o700);(p/"config/luvarek-terminal").mkdir(parents=True)
        (p/"config/luvarek-terminal/settings.conf").write_text(f"[welcome]\nenabled=false\n[prompt]\nstyle={style}\nuser=true\nhost=true\ngit=true\n[profiles/Default]\nshell=/bin/bash\n")
        original='echo USER_RC_RAN\nPS1="MY_OWN_PROMPT > "\nPROMPT_COMMAND=(\'echo USER_PROMPT_HOOK\')\n'
        rc=p/".bashrc";rc.write_text(original)
        env={**os.environ,"HOME":str(p),"XDG_CONFIG_HOME":str(p/"config"),"XDG_CACHE_HOME":str(p/"cache"),
             "XDG_RUNTIME_DIR":str(p/"runtime"),"QT_QPA_PLATFORM":"offscreen","LC_ALL":"C.UTF-8",
             "SHELL":"/bin/bash","LUVAREK_PROMPT_TEST":mode}
        if mode!="modern":env.pop("LUVAREK_PROMPT_CAPTURE",None)
        subprocess.run([str(binary),"--self-test"],env=env,check=True,timeout=15)
        assert rc.read_text()==original
