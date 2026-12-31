#!/usr/bin/env python3
"""The words behind the maps' message tokens ("#2fort_your_flag_taken"), from the game's own table
(godot/entities/goal_messages.gd), as C++ for the native builds.

    messages.py [--check]        native/wizardwars/messages_gen.h; --check only says whether it is up to date
"""
import os
import re
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../..")
SCRIPT, OUT = "godot/entities/goal_messages.gd", "native/wizardwars/messages_gen.h"

with open(os.path.join(ROOT, SCRIPT)) as f:
    table = re.search(r"const TOKENS := \{(.*?)\n\}", f.read(), re.S).group(1)
pairs = re.findall(r'^\t"([^"\\]+)": "([^"\\]+)",$', table, re.M)
if len(pairs) != len([line for line in table.splitlines() if line.strip()]):
    sys.exit(f"{SCRIPT}: a line of TOKENS isn't a token and its words")
text = "\n".join([f"// Made by native/tools/messages.py from {SCRIPT}: edit that, not this.", "#pragma once", "", "namespace messages {", "",
                  "struct token {", "\tconst char * name, * words;", "};", "inline constexpr token tokens[] = {",
                  *(f'\t{{ "{a}", "{b}" }},' for a, b in pairs), "};", "", "} // namespace messages", ""])
path = os.path.join(ROOT, OUT)
if "--check" in sys.argv[1:]:
    if not os.path.exists(path) or open(path).read() != text:
        sys.exit(f"{OUT} is out of date: run native/tools/messages.py")
else:
    with open(path, "w") as f:
        f.write(text)
