"""The licenses on the panel (delivery 112): licenses/index.txt and the texts
it names made into PicoPanel/licenses_data.h - what "System", "Licenses" lists
and shows (licenses.c, textui.c), const data in the firmware's flash. The list
is made from index.txt, not from one in code (licenses/README.md).

Each text is in the header once, whoever names it (apache-2.0.txt has three);
its bytes are as they are in its file, but that a line ends with a newline
alone. Bytes beyond ASCII are written as escapes: the header is ASCII, the
text is not changed.

Run from the repository root after licenses/ has changed:
  python3 tools/make_licenses.py
"""

FROM = "licenses/index.txt"
TO = "PicoPanel/licenses_data.h"
# Files of one license at most: with its heading and a blank line between the
# two they are textui.h's TEXTUI_PARTS.
FILES_MAX = 2


def literal(data):
    """A text's bytes as C string literals, a line of the text each."""
    out = []
    for line in data.split(b"\n"):
        text = ""
        for b in line + b"\n":
            c = chr(b)
            if c == "\\":
                text += "\\\\"
            elif c == '"':
                text += '\\"'
            elif c == "\n":
                text += "\\n"
            elif c == "?":
                text += "\\?"            # never a trigraph
            elif 32 <= b < 127:
                text += c
            else:
                text += "\\%03o" % b      # three digits: what follows is not taken for more
        out.append('    "' + text + '"')
    return out


def main():
    rows = []
    with open(FROM, encoding="ascii") as f:
        for line in f:
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            show, name, kind, files = [part.strip() for part in line.split("|")]
            if show not in ("must", "may"):
                raise SystemExit("index.txt: %r is neither must nor may" % show)
            files = files.split()
            if not 1 <= len(files) <= FILES_MAX:
                raise SystemExit("index.txt: %s names %d files" % (name, len(files)))
            rows.append((show, name, kind, files))
    texts = []                           # each file once, in the order first named
    for row in rows:
        for name in row[3]:
            if name not in texts:
                texts.append(name)
    out = [
        "/* licenses_data.h - the licenses the panel shows (licenses.c). MADE BY",
        "   tools/make_licenses.py from licenses/index.txt and the texts it names:",
        "   change those, not this. The texts are their files' bytes. */",
        "",
        "#ifndef LICENSES_DATA_H",
        "#define LICENSES_DATA_H",
        "",
        '#include "licenses.h"',
        "",
    ]
    total = 0
    for i, name in enumerate(texts):
        with open("licenses/" + name, "rb") as f:
            data = f.read().replace(b"\r\n", b"\n")
        if data.endswith(b"\n"):
            data = data[:-1]             # literal() closes the last line again
        total += len(data) + 1
        out.append("/* licenses/%s. */" % name)
        out.append("static const char license_text_%d[] =" % i)
        out += literal(data)
        out[-1] += ";"
        out.append("")
    for i, (show, name, kind, files) in enumerate(rows):
        out.append("/* What stands over %s's: its name, its kind, a blank line. */" % name)
        out.append("static const char license_head_%d[] =" % i)
        out += literal((name + "\n" + kind + "\n").encode("ascii"))
        out[-1] += ";"
        out.append("")
    out.append("/* A blank line between two texts of one license. */")
    out.append('static const char license_between[] = "\\n";')
    out.append("")
    out.append("/* The licenses, in index.txt's order. */")
    out.append("static const license_t license_list[] = {")
    for i, (show, name, kind, files) in enumerate(rows):
        parts = ["{license_head_%d, sizeof license_head_%d - 1}" % (i, i)]
        for n, name_of in enumerate(files):
            t = texts.index(name_of)
            if n > 0:
                parts.append("{license_between, sizeof license_between - 1}")
            parts.append("{license_text_%d, sizeof license_text_%d - 1}" % (t, t))
        text = name.replace("\\", "\\\\").replace('"', '\\"')
        out.append('    {"%s", %s, %d, {%s}},' % (text, "true" if show == "must" else "false", len(parts),
                                                ", ".join(parts)))
    out.append("};")
    out += ["", "#endif", ""]
    with open(TO, "w", encoding="ascii", newline="\n") as f:
        f.write("\n".join(out))
    print(TO, len(rows), "licenses,", len(texts), "texts,", total, "bytes of them")


main()
