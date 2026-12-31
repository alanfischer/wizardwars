#!/usr/bin/env python3
"""Who plays the shared scripts for ./run.sh: for each native/wizardwars/*_gen.h, an actor of its script that hands what
the script asks for to a stage, and does what a scenario's line says.

    shared_actors.py root out_dir name...

out_dir/actors.h has the C++ ones, for shared_trace.cpp, and out_dir/project the GDScript ones, for shared_trace.gd: a
project of the shared scripts alone, on hosts that have only what the scripts use of the game's own.

Both are made from what the header says the script has. A line is a function of the script's and what to call it with, or
a variable and what to set it to; and after each, an actor shows all its variables. It begins with its constants.
"""
import os
import re
import shutil
import sys

TYPE = r"(void|bool|int32_t|real|[A-Z]\w*)"
GD_TYPES = {"void": "void", "bool": "bool", "int32_t": "int", "real": "float"}


class Script:
    def __init__(self, root, name):
        self.name = name
        text = open(os.path.join(root, "native/wizardwars", f"{name}_gen.h")).read()
        head = " ".join(line[3:] for line in text.split("#pragma once")[0].split("\n"))
        self.sources = re.findall(r"src/shared/\w+\.gd", head)
        host = re.search(r"whose host is (\S+\.gd)", head)
        self.host = host[1] if host and host[1] not in self.sources[1:] else None  # one of the shared scripts is no host to stand in for
        rules = re.search(r"^template <typename Host> struct \w+ : Host \{\n(.*?)^\};", text, re.M | re.S)[1]
        body = re.search(r"^template <typename Body> struct host \{\n(.*?)^\};", text, re.M | re.S)[1]
        self.host_vars = re.findall(rf"^\t{TYPE} (\w+) =", body, re.M)
        self.vars = self.host_vars + re.findall(rf"^\t{TYPE} (\w+) =", rules, re.M)
        self.constants = re.findall(rf"^\tstatic constexpr {TYPE} (\w+) =", rules, re.M)
        self.functions = self.read_functions(rules)
        self.asks = [f for f in self.read_functions(body) if f[1] != "lit"]
        self.text = rules

    def left_out(self, played):
        """The functions that are neither played nor called by any other."""
        return [f[1] for f in self.functions if f[1] not in played and len(re.findall(rf"\b{f[1]}\(", self.text)) < 2]

    @staticmethod
    def read_functions(text):
        found = re.findall(rf"^\t(?:static constexpr )?{TYPE} (\w+)\((.*?)\)(?: const)? \{{", text, re.M)
        return [(returns, name, [tuple(a.split()) for a in args.split(", ") if a]) for returns, name, args in found]


def shown(kind, value, real):
    """A value's format and what to print by it."""
    return ("%.3f", real(value)) if kind == "real" else ("%d", f"int({value})")


# --- C++ ---

def cpp_actor(s):
    def read(kind, i):
        return {"bool": f'w[{i}] == "1"', "int32_t": f"atoi(w[{i}].c_str())", "real": f"thousandths(w[{i}])"}.get(
            kind, f"static_cast<{s.name}::{kind}>(atoi(w[{i}].c_str()))")

    def real(value):
        return f"{value} / 1000.0"

    lines = [f"struct {s.name}_actor : actor {{", f"\t::{s.name}::rules<stage> it;", f"\t{s.name}_actor(stage & on) {{ it.body = &on; }}",
             "\tbool play(const words & w, [[maybe_unused]] std::string & said) override {"]
    for returns, name, args in s.functions:
        call = f"it.{name}({', '.join(read(kind, i + 1) for i, (kind, _) in enumerate(args))})"
        if returns != "void":
            f, value = shown(returns, call, real)
            call = f'said = text(" -> {f}", {value})'
        lines.append(f'\t\tif (w[0] == "{name}" && w.size() > {len(args)})\n\t\t\treturn {call}, true;')
    for kind, name in s.vars:
        lines.append(f'\t\tif (w[0] == "{name}" && w.size() > 1)\n\t\t\treturn it.{name} = {read(kind, 1)}, true;')
    lines += ["\t\treturn false;", "\t}"]
    for what, names in ("constants", s.constants), ("shown", s.vars):
        lines += [f"\tstd::string {what}() override {{", "\t\tstd::string s;"]
        for kind, name in names:
            f, value = shown(kind, f"it.{name}", real)
            lines.append(f'\t\ts += text(" {name} {f}", {value});')
        lines += ["\t\treturn s;", "\t}"]
    return "\n".join([*lines, "};"])


def cpp(scripts):
    makes = "\n".join(f'\tif (name == "{s.name}")\n\t\treturn std::make_unique<{s.name}_actor>(on);' for s in scripts)
    return "\n\n".join(["// Made by shared_actors.py.", *[cpp_actor(s) for s in scripts],
                        f"std::unique_ptr<actor> actor_of(const std::string & name, stage & on) {{\n{makes}\n\treturn nullptr;\n}}"]) + "\n"


# --- GDScript ---

def gd_signature(function):
    returns, name, args = function
    kinds = ", ".join(f"{a}: {GD_TYPES.get(kind, 'int')}" for kind, a in args)
    return f"func {name}({kinds}) -> {GD_TYPES.get(returns, 'int')}"


def gd_actor(s):
    def read(kind, i):
        return {"bool": f'w[{i}] == "1"', "real": f"float(w[{i}])"}.get(kind, f"int(w[{i}])")

    lines = [f'extends "res://{s.sources[0]}"', "", "var stage: RefCounted"]
    for f in s.asks:
        lines += [f"{gd_signature(f)}:", f"\t{'' if f[0] == 'void' else 'return '}stage.{f[1]}({', '.join(a for _, a in f[2])})"]
    lines += ["", "func play_line(w: PackedStringArray) -> Variant:", "\tmatch w[0]:"]
    for returns, name, args in s.functions:
        call = f"{name}({', '.join(read(kind, i + 1) for i, (kind, _) in enumerate(args))})"
        lines.append(f'\t\t"{name}":')
        if returns == "void":
            lines += [f"\t\t\t{call}", '\t\t\treturn ""']
        else:
            f, value = shown(returns, call, str)
            lines.append(f'\t\t\treturn " -> {f}" % {value}')
    for kind, name in s.vars:
        lines += [f'\t\t"{name}":', f"\t\t\t{name} = {read(kind, 1)}", '\t\t\treturn ""']
    lines.append("\treturn null")
    for what, names in ("constants", s.constants), ("shown", s.vars):
        lines += ["", f"func {what}() -> String:", '\tvar s := ""']
        for kind, name in names:
            f, value = shown(kind, name, str)
            lines.append(f'\ts += " {name} {f}" % {value}')
        lines.append("\treturn s")
    return "\n".join(['@warning_ignore_start("int_as_enum_without_cast")', *lines, ""])


def project(root, out, scripts):
    def put(path, text):
        os.makedirs(os.path.dirname(os.path.join(out, path)), exist_ok=True)
        with open(os.path.join(out, path), "w") as f:
            f.write(text)

    put("project.godot", 'config_version=5\n\n[application]\n\nconfig/name="shared_scripts"\n')
    hosts = {}
    for s in scripts:
        own = "".join(open(os.path.join(root, p)).read() for p in s.sources)
        for p in s.sources:
            # A class by its name: by its path here, as a project that was never imported knows none; or one it uses nothing of.
            on = f'"res://{s.host}"' if s.host else "RefCounted"
            put(p, re.sub(r"^extends [A-Z]\w*$", f"extends {on}", open(os.path.join(root, p)).read(), flags=re.M))
        put(f"actors/{s.name}.gd", gd_actor(s))
        if s.host:
            has = hosts.setdefault(s.host, {})
            text = open(os.path.join(root, s.host)).read()
            for kind, name in s.host_vars:
                if kind not in GD_TYPES:
                    has[kind] = re.search(rf"^enum {kind}\b.*?\}}", text, re.M | re.S)[0]
                has[name] = re.search(rf"^(?:@export )?(var {name}\b.*)$", text, re.M)[1]
            for f in s.asks:
                if not re.search(rf"^@abstract func {f[1]}\(", own, re.M):
                    has[f[1]] = f"@abstract {gd_signature(f)}"
    for path, has in hosts.items():
        put(path, "\n".join(["@abstract", "extends RefCounted", *has.values(), ""]))


def main():
    root, out = sys.argv[1:3]
    scripts = [Script(root, name) for name in sys.argv[3:]]
    with open(os.path.join(out, "actors.h"), "w") as f:
        f.write(cpp(scripts))
    project(root, os.path.join(out, "project"), scripts)
    shutil.copy(os.path.join(os.path.dirname(os.path.abspath(__file__)), "shared_trace.gd"), os.path.join(out, "project"))


if __name__ == "__main__":
    main()
