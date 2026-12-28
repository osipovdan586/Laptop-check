# -*- coding: utf-8 -*-
"""Strip wrapping newlines from .ts sources so they match I18n::t() keys."""
from __future__ import annotations

import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LRELEASE = Path(r"F:\Qt\6.10.3\mingw_64\bin\lrelease.exe")
MINGW = Path(r"F:\Qt\Tools\mingw1310_64\bin")
QTBIN = Path(r"F:\Qt\6.10.3\mingw_64\bin")

MESSAGE_RE = re.compile(
    r"<message>\s*<source>(.*?)</source>\s*<translation>(.*?)</translation>\s*</message>",
    re.S,
)

OVERRIDES = {
    "fr": {
        "Scan History": "Historique des analyses",
        "Laptop scan — %1": "Analyse du portable — %1",
        "Language": "Langue",
        "Settings": "Paramètres",
        "Back": "Retour",
        "Scan": "Analyser",
        "Components": "Composants",
        "Laptop information": "Informations sur le portable",
        "No scans yet.": "Aucune analyse pour le moment.",
        "Completed laptop scans on this computer. History stays on this device.":
            "Analyses du portable effectuées sur cet ordinateur. L’historique reste sur cet appareil.",
    },
    "ar": {
        "Scan History": "سجل الفحوصات",
        "Laptop scan — %1": "فحص الحاسوب المحمول — %1",
        "Language": "اللغة",
        "Settings": "الإعدادات",
        "Back": "رجوع",
        "Scan": "فحص",
        "Components": "المكوّنات",
        "Laptop information": "معلومات الحاسوب المحمول",
        "No scans yet.": "لا توجد فحوصات بعد.",
        "Completed laptop scans on this computer. History stays on this device.":
            "فحوصات الحاسوب المحمول المكتملة على هذا الجهاز. يبقى السجل محليًا.",
    },
    "pt": {
        "Scan History": "Histórico de análises",
        "Laptop scan — %1": "Análise do portátil — %1",
        "Language": "Idioma",
        "Settings": "Definições",
        "Back": "Voltar",
        "Scan": "Analisar",
        "Components": "Componentes",
        "Laptop information": "Informações do portátil",
        "No scans yet.": "Ainda não há análises.",
        "Completed laptop scans on this computer. History stays on this device.":
            "Análises do portátil concluídas neste computador. O histórico permanece neste dispositivo.",
    },
    "pl": {
        "Scan History": "Historia skanowań",
        "Laptop scan — %1": "Skan laptopa — %1",
        "Language": "Język",
        "Settings": "Ustawienia",
        "Back": "Wstecz",
        "Scan": "Skanuj",
        "Components": "Podzespoły",
        "Laptop information": "Informacje o laptopie",
        "No scans yet.": "Brak skanowań.",
        "Completed laptop scans on this computer. History stays on this device.":
            "Ukończone skanowania laptopa na tym komputerze. Historia pozostaje na tym urządzeniu.",
    },
}

LANG_BY_FILE = {
    "laptopcheck_fr.ts": "fr",
    "laptopcheck_ar.ts": "ar",
    "laptopcheck_pt.ts": "pt",
    "laptopcheck_pl.ts": "pl",
}

LANG_TAG = {
    "fr": "fr_FR",
    "ar": "ar_SA",
    "pt": "pt_PT",
    "pl": "pl_PL",
}


def xml_escape(text: str) -> str:
    return text.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


def xml_unescape(text: str) -> str:
    return text.replace("&lt;", "<").replace("&gt;", ">").replace("&amp;", "&")


def unwrap(text: str) -> str:
    if text.startswith("\n") and text.endswith("\n") and text.count("\n") >= 2:
        return text[1:-1]
    if text.startswith("\n"):
        return text[1:]
    if text.endswith("\n") and "\n" not in text[:-1]:
        return text[:-1]
    return text


def rebuild(path: Path) -> int:
    raw = path.read_text(encoding="utf-8")
    lang = LANG_BY_FILE[path.name]
    overrides = OVERRIDES[lang]
    pairs = []
    seen = set()
    for match in MESSAGE_RE.finditer(raw):
        source = unwrap(xml_unescape(match.group(1)))
        translation = unwrap(xml_unescape(match.group(2)))
        if source in overrides:
            translation = overrides[source]
        if source in seen:
            continue
        seen.add(source)
        pairs.append((source, translation))

    lines = [
        '<?xml version="1.0" encoding="utf-8"?>',
        "<!DOCTYPE TS>",
        f'<TS version="2.1" language="{LANG_TAG[lang]}">',
        "<context>",
        "    <name>LaptopCheck</name>",
    ]
    for source, translation in pairs:
        lines.append("    <message>")
        lines.append(f"        <source>{xml_escape(source)}</source>")
        lines.append(f"        <translation>{xml_escape(translation)}</translation>")
        lines.append("    </message>")
    lines.extend(["</context>", "</TS>", ""])
    path.write_text("\n".join(lines), encoding="utf-8")
    return len(pairs)


def compile_qm(ts_path: Path) -> None:
    import os

    qm_path = ROOT / "resources" / "i18n" / (ts_path.stem + ".qm")
    qm_path.parent.mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    env["PATH"] = f"{QTBIN};{MINGW};" + env.get("PATH", "")
    completed = subprocess.run(
        [str(LRELEASE), str(ts_path), "-qm", str(qm_path)],
        check=True,
        env=env,
        capture_output=True,
        text=True,
    )
    print(completed.stdout.strip() or completed.stderr.strip())


def main() -> int:
    translations = ROOT / "translations"
    for name in LANG_BY_FILE:
        path = translations / name
        count = rebuild(path)
        print(f"{name}: {count} messages")
        compile_qm(path)
    return 0


if __name__ == "__main__":
    sys.exit(main())
