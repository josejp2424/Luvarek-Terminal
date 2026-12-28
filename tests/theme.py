#!/usr/bin/env python3
"""Verify actual Qt palette snapshots, including root data-only handoffs."""
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

binary = Path(sys.argv[1] if len(sys.argv) > 1 else "./build/luvarek-terminal").resolve()
with tempfile.TemporaryDirectory() as temp:
    base = Path(temp)
    runtime = base / "runtime"
    runtime.mkdir(mode=0o700)
    env = {k: v for k, v in os.environ.items()
           if not k.startswith(("ROX_QT_THEME_", "LUVAREK_QT_THEME_"))}
    env.update(QT_QPA_PLATFORM="offscreen", XDG_RUNTIME_DIR=str(runtime),
               XDG_CONFIG_HOME=str(base / "config"), XDG_CACHE_HOME=str(base / "cache"),
               XDG_DATA_HOME=str(base / "data"), LC_ALL="C.UTF-8")

    def snapshot(extra=None, prefix=()):
        result = subprocess.run([*prefix, str(binary), "--theme-snapshot"],
                                env={**env, **(extra or {})}, text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                timeout=15, check=True)
        values = dict(line.split("=", 1) for line in result.stdout.splitlines()
                      if "=" in line)
        colors = values["PALETTE"].split(",")
        assert len(colors) == 63 and all(re.fullmatch(r"[0-9a-f]{8}", c) for c in colors)
        assert values["STYLE"] and values["FONT"]
        return values

    normal = snapshot()
    print("Native Qt snapshot: 63 palette entries, style and font")

    if os.geteuid() == 0:
        root_prefix = []
    elif shutil.which("unshare") and subprocess.run(
        ["unshare", "-Ur", "true"], stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL).returncode == 0:
        root_prefix = ["unshare", "-Ur"]
    else:
        print("SKIP: root handoff requires root or an enabled user namespace")
        sys.exit(0)

    colors = [f"ff{(0x172b39 + 17027*i) & 0xffffff:06x}" for i in range(63)]
    palette = ",".join(colors)
    font = normal["FONT"]
    inherited = snapshot({"LUVAREK_QT_THEME_PALETTE": palette,
                          "LUVAREK_QT_THEME_FONT": font,
                          "LUVAREK_QT_THEME_STYLE": "/tmp/untrusted-style.so"}, root_prefix)
    assert inherited["PALETTE"] == palette
    assert inherited["FONT"] == font
    assert inherited["STYLE"] != "/tmp/untrusted-style.so"
    print("Root handoff: all 63 colors and font reproduced; invalid style path ignored")

    old = colors[:60]
    legacy = snapshot({"ROX_QT_THEME_PALETTE": ",".join(old)}, root_prefix)
    assert legacy["PALETTE"].split(",") == old + [old[8], old[28], old[48]]
    print("Legacy ROX handoff: 60 colors and derived accent reproduced")

    bad = snapshot({"LUVAREK_QT_THEME_PALETTE": ",".join(colors[:-1] + ["invalid!"])}, root_prefix)
    assert bad["PALETTE"] != palette
    assert bad["PALETTE"].split(",")[:60] != colors[:60]
    print("Malformed handoff: rejected without partial palette application")
