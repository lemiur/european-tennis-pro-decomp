"""What is known about a function or a source file, to start writing it.

  show.py NAME         prototype, locals with their stack slots, and the original instructions with names
  show.py ai/ai_cmn.c  that file's variables and functions, in the original order

The listing shows where each line of the original source starts. The step of a for loop has the line of its head again.
A line in brackets left no code: only a brace, a declaration, or a statement without effect. "{" and "}" enclose the code of
a block that the compiler marked. It marks a block without variables of its own when something was declared in it all the
same: by a call without a prototype, or by `extern`. The function's own block is marked too when all its variables are in
nested blocks. A nested block with variables isn't marked: its lines in brackets show it, the first and the last one."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import compare
import stabs


def listing(r, f, lines, blocks, variables):
    """The original instructions, with calls, small-data and lui/lo pairs named, source lines and nested blocks."""
    dis = compare.disassembler()
    base, size = int(f["address"], 16), int(f["size"])
    code = r.elf.read(base, size)
    high = {}
    for i in range(0, size, 4):
        w = int.from_bytes(code[i:i + 4], "little")
        op, rs, rt, note = w >> 26, w >> 21 & 31, w >> 16 & 31, ""
        for _lo, _hi, depth in sorted((b for b in blocks if b[1] == base + i > b[0]), key=lambda b: -b[2]):
            print("  " * depth + "    }")
        here = [n for a, n in lines if a == base + i]
        if here:
            print(f"  line {here[-1]}" + "".join(f" [{n}]" for n in here[:-1] if n != here[-1]))
        for lo, hi, depth in blocks:
            if lo == base + i:
                own = not depth and hi >= lines[-1][0] and lo <= min(a for a, _n in lines if a > base)
                print("  " * depth + "    { " + ("(the function's own block: no variable is declared at its top)" if own and variables else
                                                 "(a call without a prototype, here or in a nested block)" if own else "(a call without a prototype)") +
                      (" }" if hi == lo else ""))
        if op == 3:
            note = r.name(w << 2 & 0xFFFFFFC)
        elif op == 15:
            high[rt] = (w & 0xFFFF) << 16
        elif op >= 9 and rs == 28:
            note = r.name(r.gp + compare.sext(w))
        elif op >= 9 and rs in high:
            a = high[rs] + compare.sext(w)
            note = r.at.get(a, "")
        print(f"  {base + i:06x}  {dis(w, base + i):34s}{'; ' + note if note else ''}")
    for _lo, _hi, depth in sorted((b for b in blocks if b[1] >= base + size), key=lambda b: -b[2]):
        print("  " * depth + "    }")


def main():
    want = sys.argv[1:]
    if not want:
        print(__doc__)
        return
    r = compare.Retail()
    names = {f["name"]: f for f in r.funcs}
    for arg in want:
        if arg.endswith(".c"):
            for v in compare.table("variables.csv"):
                if v["file"] == arg:
                    print(f"{v['address']}  {v['static'] + ' ' if v['static'] else ''}{v['declaration']};")
            for f in r.funcs:
                if f["file"] == arg:
                    print(f"{f['address']}  {f['size']:>6s} bytes  {f['static'] + ' ' if f['static'] else ''}{f['prototype']}")
        elif arg not in names:
            print(f"{arg}: not one of the game's functions")
    want = [a for a in want if a in names]
    if not want:
        return
    notes = stabs.source_lines(r.elf)
    for src, _folder, _adr, ty, _order, funcs, _glob in stabs.units(r.elf):
        for f in funcs:
            if f.name in want and r.by_unit.get((src, f.name)):
                info = r.by_unit[src, f.name]
                print(f"// {src}  {info['address']}  {info['size']} bytes\n{'static ' if f.static else ''}{info['prototype']}")
                for n, t, o in f.params + f.locals:
                    print(f"    {ty.decl(t, n) + ';':40s}// " + (f"debug offset {o}" if o is not None else "register"))
                listing(r, info, *notes.get(int(info["address"], 16), ([], [])), f.locals)


if __name__ == "__main__":
    main()
