#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""app/ac_names.h and ac_names_end.h: in the FM-1's one unit every file-scope name of src/ gets an ac_ in front, and its macros are its own, so that
none meets the platform's. Run it after adding a function, a variable or a macro (--check: are they current?). Needs clang."""
import json, pathlib, re, subprocess, sys
R = pathlib.Path(__file__).resolve().parents[1]
tree = json.loads(subprocess.run(["clang", "-w", "-fsyntax-only", "-ffreestanding", "-fno-builtin", "-Xclang", "-ast-dump=json", str(R / "src/achuma.c")], check=True, capture_output=True, text=True).stdout)
names = set()
for d in tree["inner"]:
    if d.get("isImplicit"): continue
    if d["kind"] in ("FunctionDecl", "VarDecl", "TypedefDecl") and "name" in d: names.add(d["name"])
    if d["kind"] == "EnumDecl": names |= {e["name"] for e in d.get("inner", []) if e["kind"] == "EnumConstantDecl"}
names -= {"memcpy", "memset"}
macros = {m for f in (R / "src").glob("*.[ch]") for m in re.findall(r"^\s*#define (\w+)", f.read_text(), re.M)} - {"EXPORT", "AC_POOL", "AC_HOT", "AC_LOCK", "AC_FREE", "AC_BLOCK", "AC_SEND", "HOST_SCAN"}
both = sorted(names | macros); top = "/* SPDX-License-Identifier: GPL-3.0-only */\n/* Made by tools/names.py: Achuma's own names, so that none meets the platform's in the one unit */\n"
a = top + "".join(f'#pragma push_macro("{n}")\n#undef {n}\n' + (f"#define {n} ac_{n}\n" if n in names else "") for n in both)
b = top + "".join(f'#undef {n}\n#pragma pop_macro("{n}")\n' for n in both)
bad = 0
for f, t in (("ac_names.h", a), ("ac_names_end.h", b)):
    p = R / "app" / f
    if "--check" in sys.argv: bad |= not p.exists() or p.read_text() != t
    else: p.write_text(t)
sys.exit("tools/names.py: app/ac_names.h is out of date" if bad else 0)
