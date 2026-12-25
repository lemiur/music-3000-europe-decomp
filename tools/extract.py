"""Generate the project's shared headers and function list from the debug info of the release's executable (config/game.json).

  include/types.h       every type the game's own files use, once each
  include/functions.h   prototypes of the game's global functions; it includes library.h, which is written by hand
  include/globals.h     extern declarations of the game's global variables
  config/functions.csv  every game function: address, size, file, static, name, prototype
  config/variables.csv  every game variable, file statics included: address, size, file, static, name, declaration
  config/symbols.csv    every symbol in the executable, for naming what a relocation points at
  build/check_types.c   compile-time proof that each struct has its original size and offsets

These are generated: change this script, not the files."""
import csv
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build
import stabs

ROOT = build.ROOT
with open(os.path.join(ROOT, "config", "game.json"), encoding="utf-8") as _f:
    _game = json.load(_f)
    EXE = _game["exe"]
# Structures that the code copies as aligned ones: "aligned" in config/game.json
STRUCT_ALIGNED = _game.get("aligned", {})
# GCC 2.96 rounds an array of an aligned type up to its alignment: MagVec[9] takes 112 bytes. 2.9 gives it 108.
ROUNDS = "gcc2.9-" not in build.toolchain()["cc"]
SIZE = {"char": 1, "signed char": 1, "unsigned char": 1, "short int": 2, "short unsigned int": 2, "int": 4, "unsigned int": 4,
        "float": 4, "long int": 8, "long unsigned int": 8, "long long int": 8, "long long unsigned int": 8, "double": 8,
        "long double": 8}
QUAD = {"long128": "int", "u_long128": "unsigned int"}
IDENT = re.compile(r"[A-Za-z_]\w*$")
# The debug info doesn't record `volatile`. (type, member): the note types.h prints. An entry is a judgement, so it needs evidence:
VOLATILE = {}
# The same for a global variable (name: the note globals.h prints).
# - oddeven: vblankHandler passes `oddeven ^ 1` as a short. For an ordinary int the compiler loads only the low half (lhu); the
#   original loads the whole word, as it does for a volatile one. The interrupt handler sets it in each field.
VOLATILE_GLOBALS = {"oddeven": "loaded as a word where only a short is needed, and set in an interrupt handler; see extract.py",
                    "bpm_track": "read back from memory after each store, in the same block (PS_set_track_envelopes)",
                    "volume_track": "its stores stay out of the delay slots of the jumps behind them (PS_set_track_envelopes); see bpm_track",
                    "hum_phase": "its store stays out of the delay slot of the jump behind it (huma_stop_recording), and the callback of the sampler uses it",
                    "current_hum_address": "read twice from memory without a store in between (sample_callback, the callback of the sampler)"}
# The debug info doesn't record the parameters of a function pointer. (type or variable: its parameter list): an entry needs a call that
# proves it. Both calls pass a float as it is; without a prototype the compiler widens it to a double (fptodp).
# - pVideoVuFunc: Draw_Video_Text calls through g_pVidFuncs. The list is that of the functions in the table (VV_DrawLens).
# - FX_function: FX_evaluate_target_variable calls through it. The functions are those of vid_fxfunc.c (getsine).
POINTER_ARGS = {
    "pVideoVuFunc": "float fLeft, float fTop, float fRight, float fBottom, int nWidth, int nHeight, float fBaseU, float fBaseV, float fCornerU, "
                    "float fCornerV, int nTileU, int nTileV, unsigned int nColour, unsigned int nZVal, int nRotZ, float fParam1, float fParam2, int bTex",
    "FX_function": "float x",
}
# Alignments that no single offset in the type proves (type name: bytes). tools/game.h (game_alignment) has the same list for the C tools.
# Sony's libvu0.h gives its vectors and matrices 16 bytes. MTV Music Generator 2 and Super Puzzle Bobble show it in their code.
ALIGNED = {"sceVu0IVECTOR": 16, "sceVu0FVECTOR": 16, "sceVu0FMATRIX": 16}
# The debug info doesn't record the parameters of a function type. An entry needs evidence: a call through one that passes a float as
# a float, not as a double, for example. (type name: declaration)
FUNCTION_TYPES = {}
# Functions that a file called without a prototype, in a way that a prototype forbids or that gives other code: they are declared
# with empty parentheses. An entry needs the call as evidence (function: the note functions.h prints).
OLD_STYLE = {"PS_stop_riff_edit_play": "huma_sampler_stop_playback passes a 0 (jal; move a0,zero at 0x00128AE4)"}
# Narrow parameters that the debug info of an optimised file lists as int, because they are passed on the stack. (function: (type, names))
# - create_equalizer: `lb t5,152(sp)` at 0x0019BD20 reads block_bground as a signed byte
NARROW = {"create_equalizer": ("char", ("block_bground",))}
# Names that are global in one file and static in others, so that common.h can't declare them. Each gets a header, which only the files include
# that use the global: tools/game.h (game_include) lists them. (name: header)
OWN_HEADER = {}
NOTE = f"// Generated by tools/extract.py from the debug info in {EXE}. Do not edit.\n"


class Header:
    def __init__(self):
        self.defs = {}            # ("tag" | "typedef", name) -> (Types, node)
        self.done, self.out, self.checks = set(), [], []
        self.align = {("typedef", name): a for name, a in ALIGNED.items()}
        self.seen = {}            # ("tag" | "typedef", name) -> {its struct body: [(file, Types, node)]}
        self.own, self.own_out = {}, []            # file -> names it defines differently from types.h

    def add(self, src, ty):
        for num, (kind, name) in ty.name.items():
            if IDENT.match(name) and num in ty.t and name not in stabs.PRIM and name != "__gnuc_va_list":
                base = self.base(ty, ty.t[num])
                body = ty.body(base) if base[0] in ("struct", "union") else ""
                self.seen.setdefault((kind, name), {}).setdefault(body, []).append((src, ty, ("ref", num)))

    @staticmethod
    def base(ty, node):
        """the type behind numbers that have no name of their own"""
        while node[0] == "ref" and node[1] not in ty.name and node[1] in ty.t:
            node = ty.t[node[1]]
        return node

    def choose(self):
        """One definition per name: the one most files use. Structs of one name that differ, with one file each, stay
        out of types.h altogether; those files define their own."""
        for key, bodies in self.seen.items():
            best = max(bodies.values(), key=lambda users: len({u[0] for u in users}))
            alone = len({b for b in bodies if b}) > 1 and len({u[0] for u in best}) == 1
            if not alone:
                self.defs[key] = best[0][1:]
            for body, users in bodies.items():
                if body and len(bodies) > 1 and (alone or users is not best):
                    for src, ty, ref in users:
                        self.own.setdefault(src, {})[key[1]] = (ty, ref)
            if alone:
                self.out.append(f"// {key[1]}: differs between {' and '.join(sorted(self.own_files(key[1])))}, so each defines its own")

    def own_files(self, name):
        return [src for src, names in self.own.items() if name in names]

    def emit_own(self):
        """The types only one file has, under a name of their own, for the layout check"""
        for src, names in self.own.items():
            for name, (ty, ref) in names.items():
                base = self.base(ty, ty.t[ref[1]])
                self.complete(ty, base)
                spelled = f"{name}_{os.path.basename(src)[:-2]}"
                self.own_out.append(f"typedef {base[0]} {self.record(ty, base, ('typedef', spelled))} {spelled};")
                self.check(ty, spelled, base)

    def layout(self, ty, node):
        k = node[0]
        if k == "ref":
            kind, name = ty.name.get(node[1], (None, None))
            if name in SIZE:
                return SIZE[name], SIZE[name]
            if name in QUAD:
                return 16, 16
            key = (kind, name)
            if key in self.align:
                return self.layout(ty, ty.t[node[1]])[0], self.align[key]
            return self.layout(ty, ty.t.get(node[1], ("void",)))
        if k in ("ptr", "enum"):
            return 4, 4
        if k in ("const", "volatile"):
            return self.layout(ty, node[1])
        if k == "array":
            s, a = self.layout(ty, node[2])
            return ((s * node[1] + a - 1) // a * a if ROUNDS else s * node[1]), a       # the array, not each element
        if k == "xref":
            word = ("tag", node[2])
            if word in self.defs:
                t2, n2 = self.defs[word]
                return self.layout(t2, n2)
        if k in ("struct", "union"):
            return node[1], max([self.field_align(ty, f) for f in node[2]] + [1])
        return 4, 4

    def field_align(self, ty, f):
        return self.layout(ty, f[1])[1]

    def record(self, ty, node, key):
        """The struct body, with an alignment attribute where the recorded offsets prove one."""
        end, attr, attrs = 0, 1, {}
        if node[0] == "struct":
            for i, (n, typ, off, bits) in enumerate(node[2]):
                size, al = self.layout(ty, typ)
                if off % 8 == 0 and bits == size * 8:
                    want = off // 8
                    have = (end + al - 1) // al * al
                    if want != have:
                        a = next((x for x in (8, 16, 32, 64, 128) if (end + x - 1) // x * x == want), None)
                        if a:
                            attr = max(attr, a)
                            attrs[i] = f" __attribute__((aligned({a})))"
                end = max(end, (off + bits + 7) // 8)
            al = max([self.field_align(ty, f) for f in node[2]] + [attr, 1])
            tail = ""
            if (end + al - 1) // al * al != node[1]:
                a = next((x for x in (8, 16, 32, 64, 128) if (end + x - 1) // x * x == node[1]), None)
                if a:
                    tail, attr = f" __attribute__((aligned({a})))", max(attr, a)
            if key[1] in STRUCT_ALIGNED and not tail:      # its copies show it: ld and sd instead of the unaligned pairs
                attr = STRUCT_ALIGNED[key[1]]
                tail = f" __attribute__((aligned({attr})))"
            if max(al, attr) > 8:
                self.align[key] = max(al, attr)
            return ty.body(node, attrs=attrs) + tail
        return ty.body(node)

    @staticmethod
    def add_volatile(name, body):
        for (owner, member), why in VOLATILE.items():
            if owner == name:
                body, n = re.subn(rf"^    (\S.*\b{member};) *(// 0x\w+)$",
                                  lambda m: f"    // volatile: {why}\n{'    volatile ' + m[1]:<52}{m[2]}", body, flags=re.M)
                assert n == 1, (owner, member)
        return body

    def complete(self, ty, node):
        """Emit whatever must be complete before `node` can be used by value."""
        used = set()
        ty.decl(node, "x", used) if node[0] not in ("struct", "union") else ty.body(node, used)
        for kind, name, by_value in sorted(used):
            if (kind, name) in self.defs:
                self.emit((kind, name), by_value)

    def emit(self, key, by_value=True):
        ty, ref = self.defs[key]
        kind, name = key
        node = ty.t[ref[1]]
        if kind == "typedef":
            if key not in self.done:
                self.done.add(key)
                if name in QUAD:
                    self.out.append(f"typedef {QUAD[name]} {name} __attribute__((mode(TI)));")
                    return
                base = node
                while base[0] == "ref" and base[1] not in ty.name and base[1] in ty.t:      # typedef of an unnamed type
                    base = ty.t[base[1]]
                if base[0] in ("struct", "union"):
                    self.complete(ty, base)
                    self.out.append(f"typedef {base[0]} {self.add_volatile(name, self.record(ty, base, key))} {name};    // 0x{base[1]:X} bytes".replace("\n}", "\n}", 1))
                    self.check(ty, name, base)
                    return
                if not (base[0] == "ref" and ty.name.get(base[1], ("", ""))[0] == "tag"):
                    self.complete(ty, base)
                text = ty.decl(base, name)
                text = FUNCTION_TYPES.get(name, text)
                if name in ALIGNED:
                    self.align[key] = ALIGNED[name]
                    text += f" __attribute__((aligned({ALIGNED[name]})))"
                if text != f"{name} {name}" and name == "MagVec" and not ROUNDS:       # the attribute changes RwV3d itself in 2.9: its constants get 16, too
                    self.out.append(f"#ifdef WITHOUT_MAGVEC    // for a file whose debug info doesn't have MagVec: its alignment would reach every RwV3d there\n"
                                    f"typedef {ty.decl(base, name)};\n#else\ntypedef {text};\n#endif")
                elif text != f"{name} {name}":
                    self.out.append(f"typedef {text};")
            if by_value and node[0] == "ref":
                k2 = ty.name.get(node[1])
                if k2 and k2 in self.defs:
                    self.emit(k2, True)
        elif by_value and key not in self.done:
            self.done.add(key)
            if node[0] == "enum":
                vals = ",\n".join(f"    {n} = {v}" for n, v in node[1])
                self.out.append(f"enum {name} {{\n{vals}\n}};")
            elif node[0] in ("struct", "union"):
                self.complete(ty, node)
                self.out.append(f"{node[0]} {name} {self.record(ty, node, key)};    // 0x{node[1]:X} bytes")
                self.check(ty, f"{node[0]} {name}", node)

    def check(self, ty, spelled, node):
        self.checks.append(f"SIZE({spelled}, {node[1]})")
        if node[0] == "struct":
            for n, t, off, bits in node[2]:
                full = self.layout(ty, t)[0] * 8
                if IDENT.match(n) and off % 8 == 0 and bits == full:            # a bit-field has no address
                    self.checks.append(f"OFFS({spelled}, {n}, {off // 8})")


def with_args(name, text):
    """`text` with the parameters of POINTER_ARGS in the empty brackets at its end"""
    head, sep, tail = text.rpartition("()")
    if not sep or f"(*{name}" not in head:
        raise SystemExit(f"POINTER_ARGS: {name} is not a function pointer: {text}")
    return f"{head}({POINTER_ARGS[name]}){tail}"


def shared_enums(units):
    """The enums without a tag that more than one of the game's files has: [(files, [(name, value)])], in the order of the debug info.
    They come from the original's headers, and are the names of its numbers. One that a single file has is declared in that file"""
    found = {}
    for src, _folder, _adr, ty, order, *_rest in units:
        typedefs = {ref for ref, n, _kinds in order if n.strip()} | {ty.t[ref][1] for ref, n, _kinds in order if n.strip() and ty.t[ref][0] == "ref"}
        for ref, n, _kinds in order:
            if not n.strip() and ty.t.get(ref, ("",))[0] == "enum" and ref not in typedefs and not ty.t[ref][1][0][0].startswith("__"):
                files = found.setdefault(tuple(ty.t[ref][1]), [])
                files += [src] if src not in files else []
    return [(files, vals) for vals, files in found.items() if len(files) > 1]


def enum_text(files, vals):
    said = ", ".join(files) if len(files) < 5 else f"{len(files)} files"
    return f"// {said}\nenum {{\n" + ",\n".join(f"    {n} = {v}" for n, v in vals) + "\n};\n"


def write(path, text):
    path = os.path.join(ROOT, path)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)


def hidden(units):
    """{global's name: files with a static of that name at file scope}, for the globals no shared header can declare:
    the declaration would clash with the static in the other file."""
    static, public = {}, {}
    for src, _folder, _adr, _ty, _order, funcs, glob in units:
        for n, inside in [(f.name, "file" if f.static else "") for f in funcs] + [(g[0], g[2]) for g in glob]:
            if inside != "function":
                (static if inside else public).setdefault(n, set()).add(src)
    return {n: sorted(static[n] - public[n]) for n in public if static.get(n, set()) - public[n]}


def users(elf, rows, variables, start, size):
    """The files whose code or data refers to an address range."""
    gp, found, inside = elf.gp(), set(), lambda a: start <= a < start + max(size, 1)
    low = lambda w: (w & 0xFFFF) - ((w & 0x8000) << 1)
    for addr, length, src, *_rest in rows:
        high = {}
        for (w,) in struct.iter_unpack("<I", elf.read(int(addr, 16), length)):
            op, rs, rt = w >> 26, w >> 21 & 31, w >> 16 & 31
            if op == 3 and inside((w & 0x3FFFFFF) << 2) or op >= 8 and rs == 28 and inside(gp + low(w)) or op >= 8 and rs in high and inside(high[rs] + low(w)):
                found.add(src)
            if op == 15:
                high[rt] = (w & 0xFFFF) << 16
    for (addr, _name), row in variables.items():
        data = elf.read(addr, row[1] & ~3) or b""
        if any(inside(w) for (w,) in struct.iter_unpack("<I", data)):
            found.add(row[2])
    return found


def variadic(elf, f, size):
    """Is it declared with "..."?  The debug info doesn't say, but the function starts by saving every argument register
    after its last parameter: sd $a2,N($fp); sd $a3,N+8($fp) ... sd $t3. Not further than its own size: InitKanjiFont has 40 bytes,
    and the function behind it does have one"""
    code = elf.read(f.addr, min(120, size)) or b""
    saved = {w >> 16 & 31 for w, in struct.iter_unpack("<I", code) if w >> 26 == 63 and w >> 21 & 31 == 30}
    return bool(f.params) and saved >= set(range(4 + len(f.params), 12)) and len(f.params) < 8


def main():
    elf = stabs.Elf(os.path.join(ROOT, "orig", EXE))
    h, rows, protos, globs, variables, missing = Header(), [], [], {}, {}, []
    symbols, rodata = elf.symbols((0, 1, 2)), elf.sections[".rodata"]
    data = elf.sections[".data"]
    size = {}
    for a, s, n, fn in symbols:
        if fn:
            size[a] = max(size.get(a, 0), s)
    where = elf.globals()
    size_of = {(a, n.partition(".")[0]): s for a, s, n, fn in symbols if not fn}     # by name too: an empty array shares its address
    units = [u for u in stabs.units(elf) if stabs.is_own(u[1], u[0])]
    clash = hidden(units)
    differs = lambda src, text: next((n for n in h.own.get(src, {}) if re.search(rf"\b{n}\b", text)), None)
    leave_out = lambda n, what: f"// {n}: {what} here and static in {', '.join(clash[n])}, so {'include/' + OWN_HEADER[n] + ' declares it' if n in OWN_HEADER else 'each file declares its own'}"
    for src, _folder, _adr, ty, *_rest in units:
        h.add(src, ty)
    h.choose()
    for src, _folder, _adr, ty, _order, funcs, glob in units:
        unit = []
        for f in funcs:
            narrow, which = NARROW.get(f.name, ("", ()))
            pars = ", ".join(f"{narrow} {n}" if n in which else ty.decl(t, n) for n, t, _o in f.params) or "void"
            pars += ", ..." if variadic(elf, f, size.get(f.addr) or 120) else ""
            proto = f"{ty.decl(f.ret, f.name)}({pars})"
            rows.append([f"0x{f.addr:08X}", size.get(f.addr, 0), src, "static" if f.static else "", f.name, proto])
            if not f.static:
                own = differs(src, proto)
                unit.append(leave_out(f.name, "global") if f.name in clash else f"// {f.name}: takes this file's own {own}, so it is declared there" if own else f"{ty.decl(f.ret, f.name)}();    // ({pars}). {OLD_STYLE[f.name]}" if f.name in OLD_STYLE else proto + ";")
        if unit:
            protos.append(f"// {src}\n" + "\n".join(unit) + "\n")
        for n, node, static, v in glob:
            addr = v if static else where.get(n)
            text, small = ty.decl(node, n), False
            if node[0] == "ref" and ty.t.get(node[1], ("",))[0] == "array" and f"{n}[0]" in text:      # declared as name[]
                one = h.layout(ty, ty.t[node[1]][2])[0]
                text, unsized = text.replace(f"{n}[0]", f"{n}[{size_of.get((addr, n), 0) // one or ''}]", 1), text.replace(f"{n}[0]", f"{n}[]", 1)
                # x[] = { ... } of up to 8 bytes went to .data, because it had no size yet. The code reaches it with lui, not through $gp, and a header
                # with the size would change that (j_checktarget). 2.9 also adds index and base in the other order when it knows the size (game_TskSprFace)
                small = not ROUNDS or addr and size_of.get((addr, n), 0) <= 8 and data[3] <= addr < data[3] + data[5]
            if not addr:
                missing.append(f"{src}: {text}")
                continue
            if not static and rodata[3] <= addr < rodata[3] + rodata[5]:       # the debug info doesn't record const; the section shows it
                text, unsized = "const " + text, "const " + unsized if small else None
            if n in POINTER_ARGS:
                text = with_args(n, text)
            if not static and n in VOLATILE_GLOBALS:
                text = "volatile " + text
            row = [f"0x{addr:08X}", size_of.get((addr, n), 0) or h.layout(ty, node)[0], src, "static" if static else "", n, text]
            if variables.setdefault((addr, n), row) != row:
                raise SystemExit(f"two variables at one address: {variables[addr, n]} and {row}")
            if not static and n not in globs:
                globs[n] = (src, unsized if small else text, where.get(n))
    for key in sorted(h.defs, key=lambda k: (k[0] != "typedef", k[1])):
        ty, ref = h.defs[key]
        if key[0] == "tag" and ty.t[ref[1]][0] == "enum":
            h.emit(key)
    for key in list(h.defs):
        h.emit(key)
    h.emit_own()
    guard = lambda name, body: f"{NOTE}#ifndef {name}\n#define {name}\n\n{body}\n#endif\n"
    h.out = [with_args(*m) if (m := next(((n, x) for n in POINTER_ARGS if x.startswith("typedef ") and f"(*{n})()" in x), None)) else x for x in h.out]
    write("include/types.h", guard("HH_TYPES_H", "\n".join(h.out) + "\n"))
    shared = shared_enums(units)
    listed = "\n".join(h.out)
    shared = [(f, v) for f, v in shared if not re.search(rf"\b{v[0][0]}\b", listed)]                       # it has a name in types.h
    is_file = lambda vals: all(re.match(r"(Rom|RF|ROM)_", n) for n, _v in vals)
    write("include/constants.h", guard("HH_CONSTANTS_H", "// The recorded names of the game's numbers. A name may only be used in a file whose debug info has it: rules, R5\n\n"
                                       + "\n".join(enum_text(f, v) for f, v in shared if not is_file(v))))
    for n, name in OWN_HEADER.items():
        text = next(([f"extern {r[5]}" for (_a, m), r in variables.items() if m == n and not r[3]] + [r[5] for r in rows if r[4] == n and not r[3]]).__iter__())
        write(f"include/{name}", guard(f"HH_{name[:-2].upper()}_H", f'#include "types.h"\n\n// {leave_out(n, "global")[3:]}\n{text};\n'))
    write("include/functions.h", guard("HH_FUNCTIONS_H", '#include "types.h"\n#include "library.h"\n\n' + "\n".join(protos)))
    by_file = {}
    for n, (src, text, addr) in globs.items():
        by_file.setdefault(src, []).append(leave_out(n, "global") if n in clash else f"// {n}: has this file's own {differs(src, text)}, so it is declared there" if differs(src, text) else f"// {n}: its type has no name, so only its own file can declare it" if text.startswith(("struct {", "union {", "enum {")) else f"extern {text};" + (f"    // 0x{addr:08X}" if addr else "") + (f"; volatile: {VOLATILE_GLOBALS[n]}" if n in VOLATILE_GLOBALS else ""))
    write("include/globals.h", guard("HH_GLOBALS_H", '#include "types.h"\n\n' + "\n".join(f"// {s}\n" + "\n".join(v) + "\n" for s, v in by_file.items())))
    for name, head, data in (("config/functions.csv", ["address", "size", "file", "static", "name", "prototype"], sorted(rows)),
                             ("config/variables.csv", ["address", "size", "file", "static", "name", "declaration"], [variables[k] for k in sorted(variables)]),
                             ("config/symbols.csv", ["address", "size", "name"], [[f"0x{a:08X}", s, n] for a, s, n, _f in symbols])):
        with open(os.path.join(ROOT, name), "w", encoding="utf-8", newline="") as f:
            w = csv.writer(f, lineterminator="\n")
            w.writerow(head)
            w.writerows(data)
    write("build/check_types.c", '#include "types.h"\n#define CAT2(a, b) a##b\n#define CAT(a, b) CAT2(a, b)\n'
          "#define SIZE(t, n) typedef char CAT(size_, __LINE__)[sizeof(t) == (n) ? 1 : -1];\n"
          "#define OFFS(t, m, n) typedef char CAT(offs_, __LINE__)[(unsigned int) &((t *) 0)->m == (n) ? 1 : -1];\n" + "\n".join(h.own_out + h.checks) + "\n")
    nameless = [n for n, (_s, text, _a) in globs.items() if text.startswith(("struct {", "union {", "enum {"))]
    for n in sorted(set(clash) | set(nameless)):
        for addr, length, src in [(int(r[0], 16), r[1], r[2]) for r in rows if r[4] == n and not r[3]] + [(a, r[1], r[2]) for (a, m), r in variables.items() if m == n and not r[3]]:
            others = users(elf, rows, variables, addr, length) - {src}
            print(f"left out of the headers: {n} of {src}" + (f"   WARNING: used in {', '.join(sorted(others))}" if others else ""))
    for m in missing:
        print("no address, so not listed:", m)
    print(f"{len(h.out)} types ({len(h.checks)} layout checks), {len(rows)} functions, {len(globs)} globals")


if __name__ == "__main__":
    main()
