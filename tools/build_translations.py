# -*- coding: utf-8 -*-
"""Generate Qt .ts files from tools/i18n_strings.txt using Argos Translate."""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
STRINGS_FILE = ROOT / "tools" / "i18n_strings.txt"
TRANSLATIONS_DIR = ROOT / "translations"
SEP = "\u241e"

LANGUAGES = {
    "laptopcheck_fr.ts": ("fr_FR", "en", "fr"),
    "laptopcheck_ar.ts": ("ar_SA", "en", "ar"),
    "laptopcheck_pt.ts": ("pt_PT", "en", "pt"),
    "laptopcheck_pl.ts": ("pl_PL", "en", "pl"),
}

# Longest first for greedy replacement
PROTECTED_PHRASES = [
    "AUTOMATICALLY_DETECTED",
    "INSUFFICIENT_DATA",
    "USER_REPORTED",
    "NOT TESTED",
    "LaptopCheck",
    "AUTOMATIC",
    "DETECTED",
    "Bluetooth",
    "UNKNOWN",
    "powercfg",
    "MANUAL",
    "MEDIUM",
    "NVMe",
    "Wi-Fi",
    "Windows",
    "IOCTL",
    "DXGI",
    "ACPI",
    "SMART",
    "HDMI",
    "BIOS",
    "UEFI",
    "GOOD",
    "WMI",
    "TPM",
    "USB",
    "OEM",
    "FCC",
    "SSD",
    "HDD",
    "RAM",
    "CPU",
    "GPU",
    "PDF",
    "HTML",
    "BAD",
]

# LaptopCheck uses %1 … %6 and %n only (see tools/i18n_strings.txt).
PLACEHOLDER_RE = re.compile(r"%(?:[1-6]|n)(?!\d)")
HTML_TAG_RE = re.compile(r"</?(?:b|br|ol|ul|li|i|u|p)(?:\s[^>]*)?>", re.IGNORECASE)

IMMUTABLE = sorted(set(PROTECTED_PHRASES), key=len, reverse=True)

# Argos often skips very short or branded UI labels; override when needed.
GLOSSARY: dict[str, dict[str, str]] = {
    "fr": {"yes": "oui", "no": "non", "Webcam": "Webcam", "match": "correspondance"},
    "ar": {
        "yes": "نعم",
        "no": "لا",
        "Webcam": "كاميرا الويب",
        "match": "تطابق",
        "Audio devices": "أجهزة الصوت",
    },
    "pt": {"yes": "sim", "no": "não", "Webcam": "Webcam", "match": "correspondência"},
    "pl": {"yes": "tak", "no": "nie", "Webcam": "Kamera internetowa", "match": "zgodność"},
}


def load_strings() -> list[str]:
    raw = STRINGS_FILE.read_text(encoding="utf-8")
    return [s for s in raw.split(SEP) if s != ""]


def install_argos(from_code: str, to_code: str) -> None:
    import argostranslate.package

    argostranslate.package.update_package_index()
    installed = {p.to_code for p in argostranslate.package.get_installed_packages() if p.from_code == from_code}
    if to_code in installed:
        return
    available = argostranslate.package.get_available_packages()
    pkg = next((p for p in available if p.from_code == from_code and p.to_code == to_code), None)
    if pkg is None:
        raise RuntimeError(f"No Argos package {from_code}->{to_code}")
    download = pkg.download()
    argostranslate.package.install_from_path(download)


def get_translator(from_code: str, to_code: str):
    import argostranslate.translate

    install_argos(from_code, to_code)
    return argostranslate.translate.get_translation_from_codes(from_code, to_code)


def immutable_spans(text: str) -> list[tuple[int, int, str]]:
    spans: list[tuple[int, int, str]] = []
    for m in PLACEHOLDER_RE.finditer(text):
        spans.append((m.start(), m.end(), m.group(0)))
    for m in HTML_TAG_RE.finditer(text):
        spans.append((m.start(), m.end(), m.group(0)))
    for phrase in IMMUTABLE:
        for m in re.finditer(re.escape(phrase), text):
            spans.append((m.start(), m.end(), m.group(0)))
    spans.sort(key=lambda t: (t[0], -(t[1] - t[0])))
    merged: list[tuple[int, int, str]] = []
    for start, end, value in spans:
        if merged and start < merged[-1][1]:
            continue
        merged.append((start, end, value))
    return merged


def translate_segment(translator, segment: str) -> str:
    if not segment:
        return segment
    if segment.isspace() or len(segment.strip()) <= 2:
        return segment
    try:
        out = translator.translate(segment)
    except Exception:
        out = segment
    return out if out else segment


def placeholders_ok(source: str, translation: str) -> bool:
    return PLACEHOLDER_RE.findall(source) == PLACEHOLDER_RE.findall(translation)


def normalize_placeholder_boundaries(text: str) -> str:
    """Prevent `%2` + `100` becoming an ambiguous `%2100` for Qt and validators."""
    text = re.sub(r"%([1-6])(?=\d)", r"%\1 ", text)
    text = re.sub(r"(?<=\d)%([1-6])(?!\d)", r" %\1", text)
    return text


def translate_segments(translator, source: str) -> str:
    spans = immutable_spans(source)
    if not spans:
        return translate_segment(translator, source)
    parts: list[str] = []
    cursor = 0
    for start, end, token in spans:
        if start > cursor:
            parts.append(translate_segment(translator, source[cursor:start]))
        parts.append(token)
        cursor = end
    if cursor < len(source):
        parts.append(translate_segment(translator, source[cursor:]))
    return "".join(parts)


def glossary_override(to_code: str, source: str, current: str) -> str:
    table = GLOSSARY.get(to_code, {})
    stripped = source.strip()
    if stripped not in table:
        return current
    prefix = source[: len(source) - len(source.lstrip())]
    suffix = source[len(source.rstrip()) :]
    return prefix + table[stripped] + suffix


def translate_string(translator, source: str, to_code: str) -> str:
    if not source.strip():
        return source
    stripped = source.strip()
    if re.fullmatch(r"[SABCDEF]", stripped):
        return source
    if stripped in PROTECTED_PHRASES:
        return source
    if re.fullmatch(r"[\s%0-9.n]+", source):
        return source

    result = translate_segments(translator, source)
    if not placeholders_ok(source, result) and not PLACEHOLDER_RE.search(source):
        result = translate_segment(translator, source)

    result = glossary_override(to_code, source, result)
    if not result:
        result = source
    return normalize_placeholder_boundaries(result)


def xml_escape(text: str) -> str:
    return (
        text.replace("&", "&amp;")
        .replace("<", "&lt;")
        .replace(">", "&gt;")
    )


def build_ts(lang_tag: str, messages: list[tuple[str, str]]) -> str:
    lines = [
        '<?xml version="1.0" encoding="utf-8"?>',
        "<!DOCTYPE TS>",
        f'<TS version="2.1" language="{lang_tag}">',
        "<context>",
        "    <name>LaptopCheck</name>",
    ]
    for source, translation in messages:
        lines.append("    <message>")
        lines.append(f"        <source>{xml_escape(source)}</source>")
        lines.append(f"        <translation>{xml_escape(translation)}</translation>")
        lines.append("    </message>")
    lines.extend(["</context>", "</TS>", ""])
    return "\n".join(lines)


def main() -> int:
    sources = load_strings()
    print(f"Sources: {len(sources)}", flush=True)
    TRANSLATIONS_DIR.mkdir(parents=True, exist_ok=True)

    counts: dict[str, int] = {}
    for filename, (lang_tag, from_c, to_c) in LANGUAGES.items():
        print(f"Translating -> {filename} ({to_c})...", flush=True)
        translator = get_translator(from_c, to_c)
        pairs: list[tuple[str, str]] = []
        for i, src in enumerate(sources):
            tr = translate_string(translator, src, to_c)
            if not tr:
                tr = src
            pairs.append((src, tr))
            if (i + 1) % 200 == 0:
                print(f"  {i + 1}/{len(sources)}", flush=True)
        out_path = TRANSLATIONS_DIR / filename
        out_path.write_text(build_ts(lang_tag, pairs), encoding="utf-8")
        counts[filename] = len(pairs)
        print(f"Wrote {out_path} ({len(pairs)} messages)", flush=True)

    for fn, n in counts.items():
        print(f"COUNT {fn} {n}")
    return 0


if __name__ == "__main__":
    sys.exit(main())