"""The WiFi setup's page (delivery 68): spike/speedtest_c/portal_page.html
made into spike/speedtest_c/portal_page.h, a C string in flash. The page is
edited as HTML; this is run after. Comments of the page that begin a line
and blank lines are left out, and the blanks a line begins with.

Run from the repository root:
  python3 tools/make_page.py
"""
import re

FROM = "spike/speedtest_c/portal_page.html"
TO = "spike/speedtest_c/portal_page.h"


def main():
    with open(FROM, encoding="ascii") as f:
        page = f.read()
    page = re.sub(r"(?ms)^\s*/\*.*?\*/\s*?\n", "", page)
    lines = [line.strip() for line in page.split("\n")]
    lines = [line for line in lines if line]
    out = [
        "/* portal_page.h - the WiFi setup's page (portal.c). MADE BY",
        "   tools/make_page.py from portal_page.html: change that, not this. */",
        "",
        "#ifndef PORTAL_PAGE_H",
        "#define PORTAL_PAGE_H",
        "",
        "/* The page, closed by a NUL that is not sent. */",
        "static const char portal_page[] =",
    ]
    for line in lines:
        text = line.replace("\\", "\\\\").replace('"', '\\"') + "\\n"
        out.append('    "' + text + '"')
    out[-1] += ";"
    out += ["", "#endif", ""]
    with open(TO, "w", encoding="ascii", newline="\n") as f:
        f.write("\n".join(out))
    print(TO, sum(len(line) + 1 for line in lines), "bytes of page")


main()
