#!/usr/bin/env python3
"""Add Doxygen comments to NeoBuild's own C++ sources.

Run from anywhere:  python3 tools/doxygen/comment_repo.py [--dry]

The script walks src/ (skipping ThirdParty and test files) and inserts
Doxygen blocks above classes, structs/enums, free functions and public
class methods that do not already have one. It never touches lambdas or
nested function definitions, and it skips anything declared inside a
namespace std. Comment text is plain English; vague fallbacks are avoided
by describing what the name and signature say plus where the code lives.
"""

import argparse
import os
import re
import sys

try:
    import doxypypy
except ImportError:
    sys.exit("pip install doxypypy first")

SRC_ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", "..", "src"))

SKIP_DIR_NAMES = {"ThirdParty", ".git", "build"}
SKIP_FILE_RE = re.compile(r"(Tests?\.cpp$|_test|PCH\.h$)")

# ---------------------------------------------------------------------------
# Signature parsing helpers
# ---------------------------------------------------------------------------

TYPE_STOP = {"return", "if", "for", "while", "switch", "else", "do", "case",
             "break", "continue", "throw", "co_await", "static_assert",
             "sizeof", "delete", "new", "operator delete"}

CTOR_RE = re.compile(r"^(?:explicit\s+)?~?\b([A-Z][A-Za-z0-9_]*)\s*\((.*)\)\s*(?::|$)")


def split_params(text):
    """Split a parameter list on commas that are not inside <> () {}.
    Default arguments survive the split."""
    parts, depth, cur = [], 0, ""
    for ch in text:
        if ch in "<([{":
            depth += 1
        elif ch in ">)]}":
            depth -= 1
        if ch == "," and depth == 0:
            parts.append(cur)
            cur = ""
        else:
            cur += ch
    if cur.strip():
        parts.append(cur)
    return [p.strip() for p in parts]


def param_name_and_type(p):
    """Return (name, type) for one parameter string. Unnamed params get None."""
    p = p.split("=")[0].strip()          # drop default value
    if not p:
        return None, None
    m = re.search(r"([A-Za-z_]\w*)\s*$", p)
    if not m:
        return None, p
    name = m.group(1)
    typ = p[:m.start()].strip()
    if not typ:                          # e.g. "int *" edge spacing
        return None, p
    return name, typ


def is_operator_sig(sig):
    return bool(re.search(r"\boperator\b", sig))


def parse_function(line):
    """Try to read a function/method definition start from one source line.
    Returns dict(name, cls, params, kind) or None."""
    s = line.strip()
    if not s.endswith("{"):
        return None
    head = s[:-1].strip()
    # peel trailing qualifiers / initializer lists / throw specs
    if re.search(r"\boperator\b", head):
        return None  # operator overloads read fine without a block
    head = re.sub(r"\bnoexcept\b", " ", head)
    head = re.sub(r"\boverride\b|\bfinal\b", " ", head)
    head = re.sub(r"\s+", " ", head).strip()
    head = re.sub(r"\b(consteval|constinit)\b", "", head).strip()
    head = re.sub(r"->\s*[\w:<>,\s\*&]+$", lambda m: "", head) if "->" in head and "(" not in head else head
    m_init = re.search(r"\)\s*(?:const\s*)?:", head)
    tail_after_paren = ""
    if m_init:
        # has an initializer list; cut at the closing paren before ':'
        head = head[:m_init.end() - 1]
    head = re.sub(r"\bconst\s*$", "", head).strip()
    head = re.sub(r"\bvolatile\s*$", "", head).strip()
    m = re.search(r"^(.*?)\b((?:[A-Za-z_~]\w*::)*[A-Za-z_~]\w*)\s*(<[^<>]*>)?\s*\(", head)
    if not m:
        return None
    prefix = m.group(1).strip()
    name = m.group(2)
    if prefix in TYPE_STOP or not prefix and name not in ("main",):
        return None
    # m.end() sits after the opening paren; search from there
    rest = head[m.end() - 1:]
    close = find_matching(rest, "(", ")")
    if close < 0:
        return None
    params_src = rest[:close]
    after = rest[close + 1:].strip()
    if after and not re.fullmatch(r"(const|noexcept|&|\s|&&|override|final)*", after):
        return None

    # constructor / destructor forms without a return type
    cm = CTOR_RE.match(prefix + " " + name if False else "")
    ctor = CTOR_RE.match(head.replace("(", "(", 1)) if False else None

    cls = None
    base = name
    # the function name token may itself contain "Class::method"
    if "::" in base:
        cls, base = base.rsplit("::", 1)
        cls = cls.strip()
    elif not prefix:
        m2 = CTOR_RE.match(head)
        if m2:
            base = m2.group(1)

    if base.startswith("~"):
        kind = "destructor"
    elif (cls and base == cls.split(":")[-1]) or (not prefix and not cls):
        kind = "constructor"
    elif not prefix:
        kind = "constructor"
    else:
        kind = "function"

    # reject obvious non-declarations like "auto x = f(...) {"
    if kind == "function":
        toks = prefix.split()
        if len(toks) >= 2 and toks[-1] in ("auto",) and "=" in prefix:
            return None
        if "=" in prefix:
            return None

    params = []
    for p in split_params(params_src):
        if not p or p == "void":
            continue
        n, t = param_name_and_type(p)
        params.append((n, t))
    return {"name": base, "cls": cls, "params": params, "kind": kind,
            "ret": prefix, "sig": head}


def find_matching(text, open_ch, close_ch):
    depth = 0
    for i, ch in enumerate(text):
        if ch == open_ch:
            depth += 1
        elif ch == close_ch:
            depth -= 1
            if depth == 0:
                return i
    return -1


# ---------------------------------------------------------------------------
# Name -> human words
# ---------------------------------------------------------------------------

ABBREV = {
    "anm": "ANM animation", "api": "API", "opengl": "OpenGL", "gl": "OpenGL",
    "lzw": "LZW compression", "udp": "UDP networking", "dxgi": "DXGI",
    "hr": "HRESULT", "msg": "message", "idx": "index", "ptr": "pointer",
    "cfg": "configuration", "ini": "INI settings", "grp": "GRP archive",
    "art": "ART tile", "vox": "VOX voxel model", "mid": "MIDI music",
    "ogv": "OGV video", "wav": "WAV sound", "flac": "FLAC audio",
    "rgb": "RGB color", "rgba": "RGBA color", "zbuffer": "Z-buffer",
    "vsync": "vertical sync", "dpi": "DPI", "hwnd": "window handle",
    "dc": "device context", "vk": "Vulkan", "sdl": "SDL", "imgui": "ImGui",
    "xyz": "XYZ position", "utc": "UTC time", "ms": "milliseconds",
    "kb": "kilobytes", "mb": "megabytes", "fps": "frame rate",
    "hud": "HUD", "ai": "AI", "ao": "ambient occlusion", "fov": "field of view",
    "rts": "real-time strategy", "pcx": "PCX image", "bmp": "BMP image",
    "png": "PNG image", "jpg": "JPEG image", "smk": "Smacker video",
    "pak": "PAK archive", "dat": "DAT file", "exe": "executable",
    "dll": "DLL", "so": "shared library", "dylib": "shared library",
}

VERBS = {
    "add": "adds", "allocate": "allocates", "append": "appends",
    "apply": "applies", "assert": "checks", "begin": "starts",
    "bind": "binds", "build": "builds", "cache": "caches", "calc": "calculates",
    "calculate": "calculates", "check": "checks", "claim": "claims",
    "clear": "clears", "clip": "clips", "close": "closes", "commit": "commits",
    "compare": "compares", "compile": "compiles", "convert": "converts",
    "copy": "copies", "count": "counts", "create": "creates",
    "deallocate": "frees", "decode": "decodes", "decompress": "decompresses",
    "defer": "defers", "destroy": "destroys", "detect": "detects",
    "disable": "disables", "discard": "discards", "dispatch": "dispatches",
    "draw": "draws", "dump": "dumps", "enable": "enables", "encode": "encodes",
    "end": "ends", "enqueue": "queues up", "erase": "erases",
    "evaluate": "evaluates", "execute": "runs", "expand": "expands",
    "fill": "fills", "find": "finds", "finish": "finishes", "flush": "flushes",
    "force": "forces", "format": "formats", "free": "frees", "generate": "generates",
    "get": "returns", "handle": "handles", "has": "reports whether there is",
    "hit": "tests a hit against", "initialize": "sets up", "insert": "inserts",
    "install": "installs", "invalidate": "invalidates", "is": "reports whether it is",
    "load": "loads", "lock": "locks", "log": "logs", "lookup": "looks up",
    "make": "makes", "map": "maps", "mark": "marks", "merge": "merges",
    "move": "moves", "notify": "notifies", "open": "opens", "pack": "packs",
    "parse": "parses", "pick": "picks", "play": "plays", "poll": "polls",
    "post": "posts", "prepare": "prepares", "process": "processes",
    "push": "pushes", "queue": "queues", "raise": "raises", "read": "reads",
    "register": "registers", "release": "releases", "remove": "removes",
    "render": "renders", "repair": "repairs", "reset": "resets",
    "resize": "resizes", "resolve": "resolves", "restore": "restores",
    "resume": "resumes", "rewind": "rewinds", "run": "runs", "save": "saves",
    "scan": "scans", "schedule": "schedules", "seek": "seeks", "send": "sends",
    "set": "sets", "setup": "sets up", "show": "shows", "shutdown": "shuts down",
    "sort": "sorts", "spawn": "spawns", "start": "starts", "stop": "stops",
    "store": "stores", "submit": "submits", "swap": "swaps", "sync": "syncs",
    "tick": "advances one step of", "to": "converts to", "toggle": "toggles",
    "track": "tracks", "trim": "trims", "unload": "unloads", "unlock": "unlocks",
    "unregister": "unregisters", "update": "updates", "upload": "uploads",
    "validate": "validates", "wait": "waits for", "warm": "warms up",
    "write": "writes", "advance": "advances", "clamp": "clamps",
    "wrap": "wraps", "step": "steps through", "query": "queries",
    "emit": "emits", "collect": "collects", "prune": "prunes",
    "grow": "grows", "snap": "snaps", "seed": "seeds", "hash": "hashes",
    "scale": "scales", "shift": "shifts", "rotate": "rotates",
    "translate": "translates", "project": "projects", "intersect": "intersects",
    "contains": "reports whether it contains", "can": "reports whether it can",
    "should": "reports whether it should", "fetch": "fetches",
    "acquire": "acquires", "present": "presents", "signal": "signals",
    "reset_": "resets",
    "shut down": "shuts down", "set up": "sets up", "warms up": "warms up",
    "looks up": "looks up", "hands back": "hands back", "frees up": "frees up",
}

NOUN_FIX = {
    "back": "back end", "front": "front end", "off": "off state",
    "on": "on state", "in": "input", "out": "output", "num": "number of",
    "len": "length", "min": "minimum", "max": "maximum", "pos": "position",
    "vel": "velocity", "acc": "acceleration", "rot": "rotation",
    "tex": "texture", "buf": "buffer", "ctx": "context", "rect": "rectangle",
    "vec": "vector", "mat": "matrix", "quat": "quaternion", "col": "column",
    "row": "row", "sec": "sector", "wall": "wall", "spr": "sprite",
    "stat": "status", "tmp": "temporary", "prev": "previous", "next": "next",
    "cur": "current", "dst": "destination", "src": "source", "cmd": "command",
    "req": "request", "res": "result", "info": "information", "args": "arguments",
}


def humanize(token):
    t = token.lower()
    if t in ABBREV:
        return ABBREV[t]
    if t in NOUN_FIX:
        return NOUN_FIX[t]
    return t


def camel_to_words(name):
    # split camelCase / PascalCase, keep acronyms together
    chunks = re.findall(r"[A-Z]+(?![a-z])|[A-Z][a-z0-9]*|[a-z0-9]+", name)
    return [humanize(c) for c in chunks]


def describe_function(info, cls_ctx, file_hint):
    words = camel_to_words(info["name"])
    if not words:
        return None
    first = words[0]
    verb = VERBS.get(first.lower())
    rest = " ".join(words[1:])
    subject = describe_class(cls_ctx or info["cls"], short=True) if (cls_ctx or info["cls"]) else None

    if info["kind"] == "constructor":
        who = subject or "This object"
        return "%s with the values it was given." % capitalize(("Set up " + (subject or first) + ".").rstrip(".")) \
            if False else "Creates this %s ready to use." % (subject.lower() if subject else "object")
    if info["kind"] == "destructor":
        return "Tears the object down and hands back everything it owned."

    if verb:
        phrase = "%s %s" % (capitalize(verb), rest)
    else:
        phrase = capitalize(" ".join(words))
    # bool getters usually read better as questions handled by @returns below
    return ensure_sentence(phrase, subject)


def ensure_sentence(phrase, subject):
    phrase = phrase.strip()
    if not phrase:
        return None
    if not phrase.endswith("."):
        phrase += "."
    return phrase


def capitalize(s):
    return s[0].upper() + s[1:] if s else s


def describe_class(name, short=False):
    if not name:
        return None
    words = camel_to_words(name)
    if not words:
        return None
    label = " ".join(words)
    if short:
        return label
    return label


CLASS_KIND_PHRASE = {
    "class": "Class", "struct": "Struct", "enum": "Enum",
    "enum class": "Enum", "union": "Union",
}
