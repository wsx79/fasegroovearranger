#!/usr/bin/env python3
"""Text with accents or symbols must reach the interface as UTF-8.

juce::String(const char*) reads one byte per character: an accented letter, a
dot or a dash written that way is shown as two or three wrong characters, and
its translation is never found. This check reads every source file and fails on
a literal, or on a std::string's c_str(), that goes that way.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
LITERAL = re.compile(r'"(?:[^"\\\n]|\\.)*"')
# What reads UTF-8: the named constructors, a literal added to a String that is
# already there, and the two-language helpers of the native windows.
SAFE_BEFORE = re.compile(r'(fromUTF8|CharPointer_UTF8|joinIntoString|\btext|\bloc)\s*\($|<<\s*$')
HELPER = re.compile(r'(?:\bui::loc|\bloc|\btext)\s*\(\s*(?:"(?:[^"\\\n]|\\.)*"\s*)+,\s*$')
C_STR = re.compile(r'(?:juce::String\s*\(|\.add\(|"name"\s*,\s*)([\w.\[\]()>-]*?)\.c_str\(\)')


def code_part(line: str) -> str:
    """The line without its // comment (quotes respected)."""
    quoted = False
    for i, ch in enumerate(line):
        if ch == '"' and (i == 0 or line[i - 1] != "\\"):
            quoted = not quoted
        elif not quoted and line.startswith("//", i):
            return line[:i]
    return line


def check(path: pathlib.Path) -> list[str]:
    problems = []
    before = ""  # the end of the lines above, for calls written on several lines
    for number, raw in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        line = code_part(raw)
        for match in LITERAL.finditer(line):
            if match.group(0).isascii():
                continue
            left = (before + line[: match.start()]).rstrip()
            right = line[match.end():].lstrip()
            if HELPER.search(left + (" " if left.endswith(",") else "")) or HELPER.search(left):
                continue
            # "…"+String builds the first String from the plain literal.
            added = re.search(r'\+=?\s*$', left)
            if added and not (left.endswith("+=") and right.startswith("+")):
                continue
            if SAFE_BEFORE.search(left) and not added:
                continue
            if re.search(r'fromUTF8\([^()]*$', left):
                continue
            problems.append(f"{path.relative_to(ROOT)}:{number}: {match.group(0)[:60]}")
        if any(not found.group(1).endswith("Hash") for found in C_STR.finditer(line)):  # a hash is hexadecimal
            problems.append(f"{path.relative_to(ROOT)}:{number}: c_str() read as ASCII")
        before = (before + line + " ")[-4000:]
    return problems


def main() -> int:
    files = sorted(p for p in (ROOT / "Source").rglob("*") if p.suffix in {".cpp", ".h"})
    problems = [item for path in files for item in check(path)]
    for item in problems:
        print("FAIL", item)
    print(f"{'FAIL' if problems else 'PASS'} text encoding: {len(files)} source files, {len(problems)} problems")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
