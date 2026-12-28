# -*- coding: utf-8 -*-
import re
from pathlib import Path

ROOT = Path(r"F:\projects\диагностика ноутов\src")
PATTERN = re.compile(r'I18n::t\(\s*"((?:\\.|[^"\\])*)"', re.S)


def unescape(value: str) -> str:
    return (
        value.replace(r"\n", "\n")
        .replace(r"\t", "\t")
        .replace(r"\"", '"')
        .replace(r"\\", "\\")
    )


def main() -> None:
    found = []
    seen = set()
    for path in list(ROOT.rglob("*.cpp")) + list(ROOT.rglob("*.h")):
        text = path.read_text(encoding="utf-8")
        for match in PATTERN.finditer(text):
            source = unescape(match.group(1))
            if source not in seen:
                seen.add(source)
                found.append(source)
    out = Path(r"F:\projects\диагностика ноутов\tools\i18n_strings.txt")
    out.write_text("\u241e".join(found), encoding="utf-8")
    print(f"COUNT {len(found)}")
    print(f"WROTE {out}")


if __name__ == "__main__":
    main()
