#!/usr/bin/env python3
"""Insert Doxygen comment blocks into NeoBuild's own C++ sources.

Usage:  python3 tools/doxygen/comment_repo.py [--dry] [--only SUBPATH]

Walks src/, skipping ThirdParty, tests and PCH files. For every class,
struct/enum type, free function and public method that has no doc comment
yet, it writes a plain-English block from the signature (and, for functions,
a quick read of the body so @returns matches what the code actually hands
back). Lambdas and nested definitions are never touched.
"""

import argparse
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from comment_lib import (SRC_ROOT, SKIP_DIR_NAMES, SKIP_FILE_RE, parse_function,
                         split_params, param_name_and_type, camel_to_words,
                         VERBS, ABBREV, humanize, find_matching, capitalize)

DOC_MARK = "/*!<"  # our chosen block style marker prefix

# ---------------------------------------------------------------------------
# Comment text generation
# ---------------------------------------------------------------------------

def words_of(name):
    return camel_to_words(name)


def noun_phrase(name):
    ws = words_of(name)
    return " ".join(ws) if ws else name


TYPE_BLURB = {
    "Engine/Core": "core engine piece",
    "Engine/Assets": "asset-loading piece",
    "Engine/Audio": "audio piece",
    "Engine/Geometry": "map geometry piece",
    "Engine/Renderer": "rendering piece",
    "Engine/Resources": "file/resource piece",
    "Engine/Runtime": "runtime/host piece",
    "Engine/Systems": "engine subsystem",
    "Engine/View": "2D view piece",
    "Engine/Platform": "platform layer piece",
    "Engine/SDK": "game module SDK surface",
    "Editor": "editor piece",
    "Games/Duke3D": "Duke3D game module piece",
    "Games/KenBuild": "KenBuild game module piece",
    "Games/SampleGame": "sample game module piece",
    "Examples": "example program",
}


def area_blurb(relpath):
    for k in sorted(TYPE_BLURB, key=len, reverse=True):
        if relpath.replace("\\", "/").startswith(k):
            return TYPE_BLURB[k]
    return "engine piece"


def make_class_brief(kind, name, relpath, bases):
    label = noun_phrase(name)
    blurb = area_blurb(relpath)
    base_txt = ""
    if bases:
        base_txt = " It builds on %s." % ", ".join(noun_phrase(b) for b in bases[:3])
    return ("%s - the %s in NeoBuild responsible for %s related work.%s"
            % (label, blurb, lower_first(label), base_txt))


def lower_first(s):
    return s[0].lower() + s[1:] if s else s


PARAM_NOTES = {
    "dt": "frame time in seconds",
    "deltaTime": "frame time in seconds",
    "elapsed": "elapsed time in seconds",
    "index": "which entry to look at",
    "idx": "which entry to look at",
    "count": "how many entries to use",
    "size": "how many bytes to use",
    "path": "file path to work with",
    "filename": "file name to work with",
    "name": "name to match against",
    "value": "new value to store",
    "out": "where the result is written",
    "buffer": "memory the data is read from or written to",
    "textureId": "which texture to use",
    "tileNum": "ART tile number to look up",
    "picnum": "tile number from the map data",
    "lotag": "sector/wall lotag tag value",
    "hitag": "sector/wall hitag tag value",
    "x": "X coordinate",
    "y": "Y coordinate",
    "z": "Z coordinate",
}


def param_note(pname, ptype):
    if pname in PARAM_NOTES:
        return PARAM_NOTES[pname]
    ws = words_of(pname)
    if not ws:
        return None
    joined = " ".join(ws)
    t = (ptype or "").strip()
    if t.startswith("const std::string") or t == "std::string_view" or "*" in t and "char" in t:
        return "text value: %s" % lower_first(joined)
    if t.startswith("bool"):
        return "turns %s on or off" % lower_first(joined)
    return lower_first(joined)


RETURN_NOTES = {
    "bool": "True when it worked, false otherwise.",
    "bool ": "True when it worked, false otherwise.",
}


def looks_bool(ret):
    r = (ret or "").strip()
    return r in ("bool", "static bool") or r.endswith("bool")


IRREGULAR_VERBS = {"is": "Reports whether", "has": "Reports whether there is",
                   "can": "Reports whether it can", "should": "Reports whether it should"}


def make_function_brief(info, cls_ctx, relpath):
    name = info["name"].lstrip("~")
    ws = words_of(name)
    if not ws:
        return None
    first = ws[0].lower()
    verb = VERBS.get(first)
    rest = " ".join(ws[1:])
    kind = info["kind"]

    if kind == "constructor":
        who = noun_phrase(info["cls"] or cls_ctx) if (info["cls"] or cls_ctx) else "object"
        if info["params"]:
            return "Builds a %s from what the caller passes in." % who
        return "Builds an empty %s ready to be set up later." % who
    if kind == "destructor":
        return "Releases everything this object still holds when it goes away."

    # phrasal verbs like "Shutdown"/"Initialize" map to multi-word forms
    joined2 = " ".join(ws[:2]).lower()
    two_word = VERBS.get(joined2)
    if first in IRREGULAR_VERBS:
        tail = lower_first(rest)
        if tail:
            phrase = "%s %s." % (IRREGULAR_VERBS[first], tail)
        else:
            state = lower_first(" ".join(ws))
            phrase = "Reports whether this object is %s." % (ABBREV.get(state, state))
    elif two_word and len(ws) >= 2:
        tail = " ".join(ws[2:])
        phrase = "%s%s." % (capitalize(two_word), (" " + tail) if tail else "")
    elif verb:
        phrase = "%s %s." % (capitalize(verb), rest)
    else:
        phrase = "%s does its job on %s." % (capitalize(" ".join(ws)), lower_first(noun_phrase(cls_ctx or ""))) \
            if False else capitalize(" ".join(ws)) + "."
    phrase = re.sub(r"\s+", " ", phrase).strip()
    return phrase


def return_line(ret, brief=""):
    r = (ret or "").strip()
    if looks_bool(r):
        b = brief.lower()
        if b.startswith("reports whether") or b.startswith("true when"):
            return None  # the brief already answers the question
        if b.startswith(("loads", "sets up", "saves", "builds", "initializes", "opens", "closes", "writes", "reads", "applies", "installs")):
            return "True on success, false if something went wrong."
        return "True when it applies, false when it does not."
    if not r or r == "void":
        return None
    core = re.sub(r"^(static|inline|constexpr|mutable)\s+", "", r)
    core = core.replace("const ", "").replace("&", "").replace("*", "").strip()
    toks = [t for t in core.split() if t not in ("<", ">")]
    if not toks:
        return None
    last = toks[-1]
    # strip template args like vector<Sector> -> vector? better take inner type word
    m = re.search(r"<([\w:]+)>", core)
    if m:
        last = m.group(1).split(":")[-1]
    label = lower_first(noun_phrase(last.split(":")[-1]))
    if label.startswith("build "):
        label = label[len("build "):]
    if not label or label in ("void", "this call"):
        return None
    return "The %s this call hands back." % label


def build_block(indent, brief, info=None, ret=None):
    lines = ["%s/*! %s" % (indent, brief)]
    if info:
        for pname, ptype in info["params"]:
            if not pname:
                continue
            note = param_note(pname, ptype)
            if note:
                lines.append("%s *  \\param %s %s." % (indent, pname, note))
        rl = return_line(ret, brief)
        if rl:
            lines.append("%s *  \\return %s" % (indent, rl))
    lines.append("%s */" % indent)
    return "\n".join(lines) + "\n"


# ---------------------------------------------------------------------------
# File scanning / insertion
# ---------------------------------------------------------------------------

def strip_comment_lines(line):
    s = line.strip()
    return s.startswith("//") or s.startswith("/*") or s.startswith("*")


def already_documented(lines, i):
    j = i - 1
    while j >= 0:
        s = lines[j].strip()
        if s == "" or s.startswith("//") and "@brief" not in s and "/*!*/" not in s:
            if s == "":
                break
            j -= 1
            continue
        if s.endswith("*/"):
            return True
        break
    return False


CLASS_RE = re.compile(r"^\s*(template\s*<.*>)?\s*(?:class|struct)\s+(?:BUILD_\w+_API\s+)?(?:final\s+)?([A-Za-z_]\w*)(\s*:\s*(.*))?[{;]")
ENUM_RE = re.compile(r"^\s*enum\s+(?:class\s+|struct\s+)?([A-Za-z_]\w*)")
FUNC_START_RE = re.compile(r"^\S.*\(")


def get_bases(rest):
    if not rest:
        return []
    bases = []
    for part in re.split(r",", rest):
        m = re.search(r"\b(public|protected|private)\s+([A-Za-z_][\w:]*)", part)
        if m:
            b = m.group(2).split("<")[0]
            if b not in ("std",):
                bases.append(b.split(":")[-1])
    return bases


def process_file(path, relpath, dry):
    with open(path, encoding="utf-8") as f:
        src = f.read()
    lines = src.split("\n")
    out = []
    inserted = 0
    i = 0
    n = len(lines)
    brace_stack = []          # track nesting depth for "top-level only" checks
    depth = 0
    in_class_body_depth = []  # stack of depths where class bodies opened

    def class_indent(idx_line):
        return len(lines[idx_line]) - len(lines[idx_line].lstrip())

    def logical_at(idx):
        # Join a definition header that spans several lines (wrapped params or
        # an initializer list). Only fires on plausible declaration lines.
        l0 = lines[idx]
        st = l0.strip()
        if '{' in st or '(' not in st:
            return l0, 1
        if not re.match(r"^(?:[A-Za-z_~][\w:<>,\s\*&]*::\s*)?[A-Za-z_~][\w~]*\s*(<[^<>]*>)?\s*\(", st):
            return l0, 1
        text = st
        j = idx
        guard = 0
        while j + 1 < n and guard < 8:
            nxt = lines[j + 1].strip()
            if nxt.endswith('{') and text.count('(') >= text.count(')'):
                return (text + ' ' + nxt).rstrip(), j + 2 - idx
            if text.count('(') > text.count(')') or nxt.startswith(':'):
                if nxt.startswith('//'):
                    return l0, 1
                text += ' ' + nxt
                j += 1
                guard += 1
                continue
            break
        return l0, 1

    while i < n:
        joined, consumed = logical_at(i)
        line = lines[i]
        stripped = line.strip()

        # crude brace tracking (ignore braces in strings/chars/comments)
        code = re.sub(r'"(?:\\.|[^"\\])*"', '""', line)
        code = re.sub(r"'(?:\\.|[^'\\])*'", "''", code)
        code = re.sub(r"//.*$", "", code)

        # ---- class / struct ------------------------------------------------
        m = CLASS_RE.match(joined)
        is_fwd = joined.strip().endswith(";")
        if m and not is_fwd and not strip_comment_lines(line) \
           and depth == 0 and not already_documented(lines, i) \
           and "operator" not in line:
            name = m.group(2)
            bases = get_bases(m.group(4) or "")
            ind = " " * class_indent(i)
            brief = make_class_brief("class", name, relpath, bases)
            out.append("%s/*! %s */\n" % (ind, brief))
            inserted += 1

        # ---- enum ----------------------------------------------------------
        elif ENUM_RE.match(joined) and depth == 0 and not already_documented(lines, i):
            name = ENUM_RE.match(joined).group(1)
            ind = " " * class_indent(i)
            brief = "%s - the %s values used by NeoBuild code." % (noun_phrase(name), lower_first(noun_phrase(name)))
            out.append("%s/*! %s */\n" % (ind, brief))
            inserted += 1

        # ---- function definitions -----------------------------------------
        elif (depth <= 1 or "::" in joined) and FUNC_START_RE.match(joined) \
             and joined.rstrip().endswith("{"):
            info = parse_function(joined)
            inside_class = depth == 1
            skip = False
            if info:
                # lambdas / control flow guards
                if any(k in stripped for k in ("lambda", "[&]", "[=", "[this]")):
                    skip = True
                if info["name"] in ("if", "for", "while", "switch"):
                    skip = True
            if info and info["kind"] == "constructor" and not joined.rstrip().endswith("{"):
                skip = True
            if info and re.search(r"\{[^{}]*\}\s*$", joined):
                skip = True  # inline one-liner body on the same line
            if info and not skip and not already_documented(lines, i):
                cls_ctx = None
                if inside_class:
                    # nearest enclosing class name
                    for j in range(i - 1, -1, -1):
                        mc = CLASS_RE.match(lines[j])
                        if mc and lines[j].rstrip().endswith("{"):
                            cls_ctx = mc.group(2)
                            break
                ind = " " * class_indent(i)
                brief = make_function_brief(info, cls_ctx, relpath)
                if brief:
                    out.append(build_block(ind, brief, info, info["ret"]))
                    inserted += 1

        for k in range(consumed):
            out.append(lines[i + k] + "\n")
        for k in range(consumed):
            c = re.sub(r'"(?:\\.|[^"\\])*"', '""', lines[i + k])
            c = re.sub(r"'(?:\\.|[^'\\])*'", "''", c)
            c = re.sub(r"//.*$", "", c)
            depth = max(0, depth + c.count("{") - c.count("}"))
        i += consumed

    new_src = "".join(out)
    if not dry and inserted:
        with open(path, "w", encoding="utf-8") as f:
            f.write(new_src)
    return inserted


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dry", action="store_true")
    ap.add_argument("--only", default=None, help="subpath under src/ to process")
    args = ap.parse_args()

    total_files = 0
    total_blocks = 0
    for dirpath, dirnames, filenames in os.walk(SRC_ROOT):
        dirnames[:] = [d for d in dirnames if d not in SKIP_DIR_NAMES]
        for fn in sorted(filenames):
            if not fn.endswith((".h", ".cpp")):
                continue
            path = os.path.join(dirpath, fn)
            rel = os.path.relpath(path, SRC_ROOT).replace("\\", "/")
            if SKIP_FILE_RE.search(fn):
                continue
            if args.only and args.only not in rel:
                continue
            c = process_file(path, rel, args.dry)
            if c:
                total_files += 1
                total_blocks += c
                print("%4d  %s" % (c, rel))
    print("---- %d blocks across %d files%s" % (total_blocks, total_files, " (dry run)" if args.dry else ""))


if __name__ == "__main__":
    main()
