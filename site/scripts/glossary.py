"""Rebuild src/content/docs/glossary.md from every build step's New words box.

    python3 scripts/glossary.py
"""
import glob
import re

entries = []
for f in sorted(glob.glob("src/content/docs/build/*.mdx")):
    s = open(f).read()
    title = re.search(r"^title: (.+)$", s, re.M).group(1)
    slug = f.split("/")[-1][:-4]
    m = re.search(r'<div class="new-words">(.*?)</div>', s, re.S)
    if m:
        for term, definition in re.findall(r"^- \*\*(.+?)\.\*\* (.+)$", m.group(1), re.M):
            entries.append((term, definition, title, slug))
entries.sort(key=lambda e: e[0].lower())
out = [
    "---",
    "title: Glossary",
    "description: Every new word in the build guide, in plain English, with the step that introduces it.",
    "---",
    "",
    "Every word the build guide introduces, in plain English. Each one links to the step where it first comes up.",
    "",
]
out += [f"**{t}.** {d} *([{title}](../build/{slug}/))*\n" for t, d, title, slug in entries]
open("src/content/docs/glossary.md", "w").write("\n".join(out))
print(f"{len(entries)} terms")
