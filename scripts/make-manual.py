#!/usr/bin/env python3
# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

"""Turns docs/MANUAL.md into the page the plug-in opens from its menu.

    scripts/make-manual.py            writes "Assets/Manual/Cnoidal Manual.html"
    scripts/make-manual.py --check    exits with 1 if that file is out of date

The page is built into the plug-in, so run this after editing the manual and before building.
It understands the Markdown the manual uses (headings, paragraphs, lists, tables, code, bold,
links) and nothing more; it needs only Python 3.
"""
import html
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SOURCE = ROOT / "docs" / "MANUAL.md"
TARGET = ROOT / "Assets" / "Manual" / "Cnoidal Manual.html"

STYLE = """
:root { color-scheme: light dark; --paper: #f1ece1; --ink: #18283a; --slate: #5a6573; --buoy: #d9481c; --buoy-text: #a8370f; --rule: #c5c6c4; --code: #e7e1d4; }
@media (prefers-color-scheme: dark) { :root { --paper: #0f1820; --ink: #e8e2d4; --slate: #8e99a6; --buoy: #ff6b3d; --buoy-text: #ff8a63; --rule: #3a4550; --code: #1a2631; } }
* { box-sizing: border-box; }
body { margin: 0; background: var(--paper); color: var(--ink); font: 16px/1.6 "IBM Plex Sans", "IBM Plex Sans Condensed", -apple-system, "Segoe UI", Helvetica, Arial, sans-serif; }
main { max-width: 860px; margin: 0 auto; padding: 56px 28px 96px; }
h1 { font: 600 30px/1.2 "IBM Plex Mono", ui-monospace, "SF Mono", Menlo, Consolas, monospace; margin: 0 0 20px; padding-bottom: 14px; border-bottom: 1.5px solid var(--ink); }
h2 { font-size: 15px; letter-spacing: 0.14em; text-transform: uppercase; margin: 56px 0 12px; padding-bottom: 8px; border-bottom: 1px solid var(--rule); }
h3 { font-size: 16px; margin: 32px 0 8px; }
p { margin: 12px 0; }
a { color: var(--buoy-text); text-decoration: none; }
a:hover { text-decoration: underline; }
strong { font-weight: 600; }
code { font: 13.5px/1.4 "IBM Plex Mono", ui-monospace, "SF Mono", Menlo, Consolas, monospace; background: var(--code); padding: 1px 5px; }
ul, ol { padding-left: 24px; margin: 12px 0; }
li { margin: 5px 0; }
li::marker { color: var(--slate); }
table { border-collapse: collapse; width: 100%; margin: 16px 0; font-size: 15px; }
th { text-align: left; font-size: 11.5px; letter-spacing: 0.09em; text-transform: uppercase; color: var(--slate); font-weight: 500; }
th, td { padding: 8px 12px 8px 0; border-bottom: 1px solid var(--rule); vertical-align: top; }
td:first-child { white-space: nowrap; font-weight: 600; }
nav ul { columns: 2; list-style: none; padding: 0; }
@media (max-width: 640px) { nav ul { columns: 1; } td:first-child { white-space: normal; } }
@media print { :root { --paper: #ffffff; --ink: #111111; --slate: #555555; --buoy-text: #a8370f; --rule: #cccccc; --code: #eeeeee; } }
"""


def slug(text: str) -> str:
    """The anchor GitHub gives a heading, so links written for one work in the other."""
    text = re.sub(r"[^\w\- ]", "", text.strip().lower())
    return text.replace(" ", "-")


def inline(text: str) -> str:
    """Code spans, bold and links inside a line of text."""
    parts = re.split(r"(`[^`]*`)", text)
    out = []
    for part in parts:
        if len(part) >= 2 and part.startswith("`") and part.endswith("`"):
            out.append("<code>" + html.escape(part[1:-1], quote=False) + "</code>")
            continue
        part = html.escape(part, quote=False)
        part = re.sub(r"\*\*(.+?)\*\*", r"<strong>\1</strong>", part)
        part = re.sub(r"\[([^\]]+)\]\(([^)\s]+)\)", lambda m: '<a href="%s">%s</a>' % (html.escape(m.group(2)), m.group(1)), part)
        # <https://...>, a bare address in angle brackets (escaped by now), is a link too
        part = re.sub(r"&lt;(https?://[^\s&]+)&gt;", lambda m: '<a href="%s">%s</a>' % (m.group(1), m.group(1)), part)
        out.append(part)
    return "".join(out)


def cells(row: str):
    return [c.strip() for c in row.strip().strip("|").split("|")]


def convert(markdown: str) -> str:
    lines = markdown.split("\n")
    out = []
    i = 0
    first_list = True

    def is_bullet(s):
        return re.match(r"^- ", s) is not None

    def is_number(s):
        return re.match(r"^\d+\. ", s) is not None

    while i < len(lines):
        line = lines[i]

        if not line.strip():
            i += 1
            continue

        heading = re.match(r"^(#{1,3}) (.+)$", line)
        if heading:
            level = len(heading.group(1))
            text = heading.group(2).strip()
            out.append('<h%d id="%s">%s</h%d>' % (level, slug(text), inline(text), level))
            i += 1
            continue

        if line.startswith("|") and i + 1 < len(lines) and re.match(r"^\|[\s:|-]+\|$", lines[i + 1].strip()):
            head = cells(line)
            i += 2
            rows = []
            while i < len(lines) and lines[i].startswith("|"):
                rows.append(cells(lines[i]))
                i += 1
            out.append("<table><thead><tr>" + "".join("<th>%s</th>" % inline(c) for c in head) + "</tr></thead><tbody>")
            for row in rows:
                out.append("<tr>" + "".join("<td>%s</td>" % inline(c) for c in row) + "</tr>")
            out.append("</tbody></table>")
            continue

        if is_bullet(line) or is_number(line):
            ordered = is_number(line)
            items = []
            while i < len(lines) and (is_bullet(lines[i]) or is_number(lines[i]) or (lines[i].startswith("  ") and items)):
                if is_bullet(lines[i]) or is_number(lines[i]):
                    items.append(re.sub(r"^(- |\d+\. )", "", lines[i]).strip())
                else:
                    items[-1] += " " + lines[i].strip()
                i += 1
                # a blank line followed by another item of the same list keeps the list going
                if i + 1 < len(lines) and not lines[i].strip() and (is_number(lines[i + 1]) if ordered else is_bullet(lines[i + 1])):
                    i += 1
            tag = "ol" if ordered else "ul"
            body = "<%s>" % tag + "".join("<li>%s</li>" % inline(item) for item in items) + "</%s>" % tag
            if first_list and not ordered:
                body = "<nav>" + body + "</nav>"          # the first list is the table of contents
            first_list = False
            out.append(body)
            continue

        paragraph = [line.strip()]
        i += 1
        while i < len(lines) and lines[i].strip() and not lines[i].startswith(("#", "|")) and not is_bullet(lines[i]) and not is_number(lines[i]):
            paragraph.append(lines[i].strip())
            i += 1
        out.append("<p>%s</p>" % inline(" ".join(paragraph)))

    return "\n".join(out)


def build() -> str:
    body = convert(SOURCE.read_text(encoding="utf-8"))
    return ("<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n"
            "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n"
            "<title>Cnoidal user manual</title>\n<style>" + STYLE + "</style>\n</head>\n<body>\n<main>\n"
            + body + "\n</main>\n</body>\n</html>\n")


def main() -> int:
    page = build()
    if "--check" in sys.argv[1:]:
        current = TARGET.read_text(encoding="utf-8") if TARGET.exists() else ""
        if current != page:
            print("%s is out of date: run scripts/make-manual.py" % TARGET.relative_to(ROOT))
            return 1
        print("The manual page is up to date.")
        return 0
    TARGET.parent.mkdir(parents=True, exist_ok=True)
    TARGET.write_text(page, encoding="utf-8")
    print("Wrote %s (%d bytes)" % (TARGET.relative_to(ROOT), len(page.encode("utf-8"))))
    return 0


if __name__ == "__main__":
    sys.exit(main())
