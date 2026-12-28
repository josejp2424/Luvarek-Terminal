#!/usr/bin/env python3
"""Validate editable catalogs and exercise live labels in every supported locale."""
import csv, json, os, re, subprocess, sys, tempfile, xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LANGS = {"en":"en_US", "es":"es_ES", "pt":"pt_BR", "fr":"fr_FR", "de":"de_DE",
         "it":"it_IT", "ca":"ca_ES", "hu":"hu_HU", "ru":"ru_RU", "ar":"ar_SA",
         "ja":"ja_JP", "zh":"zh_CN"}
with open(ROOT/"translations/strings.tsv", encoding="utf-8") as f:
    rows = list(csv.DictReader(f, delimiter="\t"))
    assert list(rows[0]) == ["key", *LANGS]
assert len({r["key"] for r in rows}) == len(rows), "duplicate key"
data = {r["key"]:r for r in rows}
age_labels = {"en":"OS Age","es":"Edad SO","pt":"Idade SO","fr":"Âge OS","de":"OS-Alter",
              "it":"Età SO","ca":"Edat SO","hu":"OS kora","ru":"Возраст ОС","ar":"عمر النظام",
              "ja":"OS年齢","zh":"系统年龄"}
assert all(data["welcomeAge"][lang] == label for lang, label in age_labels.items())
for row in rows:
    for lang in LANGS:
        assert row[lang] and row[lang].strip(), (row["key"],lang)
        assert sorted(re.findall(r"%[1-9]",row[lang])) == sorted(re.findall(r"%[1-9]",row["en"])), (row["key"],lang)
for f in (ROOT/"src").glob("*.cpp"):
    for k in re.findall(r'(?:trL|action|page)\("([^"]+)"',f.read_text()):
        assert k in data, (f.name,k)
for p in (ROOT/"third_party/qtermwidget/lib/color-schemes").glob("*.colorscheme"):
    assert "scheme"+p.stem in data,p
qt = json.loads((ROOT/"translations/qt-fallback.json").read_text())
assert set(qt)==set(LANGS)
for ctx, entries in qt["en"].items():
    for text in entries:
        for lang in LANGS:
            assert qt[lang][ctx][text].strip(), (lang,ctx,text)
tsroot=ROOT/"third_party/qtermwidget/lib/translations"
expected_search={}
for lang in LANGS:
    if lang=="en":
        expected_search["en"]="Find:"
        continue
    t=ET.parse(tsroot/("qtermwidget_"+("zh_CN" if lang=="zh" else lang)+".ts"))
    messages=t.findall(".//message")
    assert len(messages)==28,lang
    for m in messages:
        src=m.findtext("source")
        tr=m.find("translation")
        assert tr is not None and (tr.text or "").strip() and tr.get("type") not in ("unfinished","obsolete","vanished"), (lang,src)
        for placeholder in re.findall(r"%[1-9]",src):
            assert placeholder in tr.text,(lang,src)
        if src=="Find:":expected_search[lang]=tr.text
# The runtime test selects pt_BR, whose upstream catalog is more specific.
pt_br = ET.parse(tsroot/"qtermwidget_pt_BR.ts")
assert len(pt_br.findall(".//message"))==28
for m in pt_br.findall(".//message"):
    tr=m.find("translation")
    assert tr is not None and (tr.text or "").strip() and tr.get("type")!="unfinished"
    if m.findtext("source")=="Find:":expected_search["pt"]=tr.text
desktop=(ROOT/"data/org.essora.LuvarekTerminal.desktop").read_text()
for lang in LANGS:
    for key in ["Name","GenericName","Comment","Keywords"]:
        needle=key+("["+lang+"]" if lang!="en" else "")+"="
        # The app brand Name is intentionally invariant; desktop-action Name is localized.
        assert needle in desktop, (lang,key)
print(f"{len(rows)} application strings x {len(LANGS)} languages; "
      f"{sum(map(len,qt['en'].values()))} Qt fallback strings x {len(LANGS)}; "
      "all 28 engine strings complete for each supported translation.")
if len(sys.argv)>1:
    binary=str(Path(sys.argv[1]).resolve())
    for lang,locale in LANGS.items():
        with tempfile.TemporaryDirectory() as work:
            wd=Path(work)
            (wd/"runtime").mkdir(mode=0o700)
            env={**os.environ,"LC_ALL":locale+".UTF-8","LANG":locale+".UTF-8",
                 "QT_QPA_PLATFORM":"offscreen","LUVAREK_I18N_TEST":"1",
                 "XDG_RUNTIME_DIR":str(wd/"runtime"),"XDG_CONFIG_HOME":str(wd/"config"),
                 "XDG_CACHE_HOME":str(wd/"cache")}
            cp=subprocess.run([binary,"--self-test"],env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,encoding="utf-8",timeout=10,check=True)
            line=next(x for x in cp.stdout.splitlines() if x.startswith("LUVAREK_I18N "))
            result=json.loads(line.split(" ",1)[1])
            assert result["locale"].split("_")[0]==lang,(lang,result)
            assert result["copy"]==data["copy"][lang] and result["about"]==data["about"][lang],(lang,result)
            assert result["profile"]==data["defaultProfile"][lang],(lang,result)
            assert result["welcome"]==data["welcome"][lang],(lang,result)
            assert result["welcomeAge"]==age_labels[lang],(lang,result)
            assert result["welcomeAgeLine"].startswith(age_labels[lang]+": "),(lang,result)
            assert result["prompt"]==data["prompt"][lang] and result["promptStyle"]==data["promptModern"][lang],(lang,result)
            assert result["search"]==expected_search[lang], (lang,result,expected_search[lang])
            assert result["qtCancel"]==qt[lang]["QPlatformTheme"]["Cancel"],(lang,result)
            help_text=subprocess.check_output([binary,"--help"],env=env,encoding="utf-8")
            assert data["helpPreferences"][lang] in help_text,(lang,help_text)
            print(lang+": live UI, search, CLI, Qt fallback OK")
