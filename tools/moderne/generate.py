#!/usr/bin/env python3
"""Generate all QTractor Moderne theme artifacts from tokens.json.

Single source of truth: src/themes/moderne/tokens.json
Generated outputs:
  src/palette/Moderne Dark.conf, src/palette/Moderne Light.conf
  src/themes/moderne-dark.qss, src/themes/moderne-light.qss
  src/qtractorModerneTokens.h
  src/images/moderne/{dark,light}/*.svg

Usage:
  tools/moderne/generate.py            # (re)generate outputs in place
  tools/moderne/generate.py --check    # verify outputs are up to date
"""

import argparse
import json
import re
import sys
import urllib.parse
from pathlib import Path

HEX_RE = re.compile(r"^#[0-9a-fA-F]{6}$")
PLACEHOLDER_RE = re.compile(r"\{\{\s*([cmt])\.([A-Za-z0-9_]+)\s*\}\}")
IDENT_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")


def hex_to_rgb(hex_color):
    if not HEX_RE.match(hex_color):
        raise ValueError("invalid color: %r" % (hex_color,))
    return int(hex_color[1:], 16)


def hex_to_argb(hex_color):
    return 0xFF000000 | hex_to_rgb(hex_color)


def pascal(name):
    if not IDENT_RE.match(name):
        raise ValueError("invalid token name: %r" % (name,))
    return name[0].upper() + name[1:]


def c_string(value):
    return json.dumps(value)


def c_float(value):
    text = ("%.6f" % float(value)).rstrip("0").rstrip(".")
    if "." not in text:
        text += ".0"
    return text


def load_tokens(root):
    tokens_path = root / "src" / "themes" / "moderne" / "tokens.json"
    with tokens_path.open("r", encoding="utf-8") as f:
        tokens = json.load(f)
    validate_tokens(tokens)
    return tokens


def validate_tokens(tokens):
    schemes = tokens.get("schemes", {})
    if set(schemes) != {"dark", "light"}:
        raise ValueError("tokens.schemes must define exactly 'dark' and 'light'")
    color_keys = None
    for scheme_id, scheme in schemes.items():
        colors = scheme.get("colors", {})
        if not colors:
            raise ValueError("scheme %s has no colors" % scheme_id)
        for key, value in colors.items():
            if not IDENT_RE.match(key):
                raise ValueError("bad color key %r" % key)
            if not HEX_RE.match(value):
                raise ValueError("bad color %s.%s=%r" % (scheme_id, key, value))
        if color_keys is None:
            color_keys = set(colors)
        elif color_keys != set(colors):
            raise ValueError(
                "color key mismatch between schemes: %s"
                % sorted(color_keys ^ set(colors))
            )

    metrics = tokens.get("metrics", {})
    for key, value in metrics.items():
        if not IDENT_RE.match(key):
            raise ValueError("bad metric key %r" % key)
        if not isinstance(value, (int, float)) or isinstance(value, bool):
            raise ValueError("metric %s must be numeric" % key)
        if value < 0:
            raise ValueError("metric %s must be non-negative" % key)

    typography = tokens.get("typography", {})
    for key, value in typography.items():
        if not IDENT_RE.match(key):
            raise ValueError("bad typography key %r" % key)
        if isinstance(value, str):
            if key.endswith("FontFamily"):
                if not value:
                    raise ValueError("empty font family %s" % key)
            elif key.endswith("FontWeight"):
                pass
            else:
                raise ValueError("unexpected string typography token %s" % key)
        elif not isinstance(value, (int, float)) or isinstance(value, bool):
            raise ValueError("typography %s must be numeric or string" % key)
        elif value < 0:
            raise ValueError("typography %s must be non-negative" % key)

    roles = tokens.get("paletteRoles", {})
    if not roles:
        raise ValueError("paletteRoles missing")
    for role, slots in roles.items():
        if not IDENT_RE.match(role):
            raise ValueError("bad palette role %r" % role)
        if len(slots) != 3:
            raise ValueError("palette role %s must map to 3 colors" % role)
        for slot in slots:
            if slot.startswith("#"):
                if not HEX_RE.match(slot):
                    raise ValueError("bad literal color %r in role %s" % (slot, role))
            elif slot not in color_keys:
                raise ValueError("unknown color %r in role %s" % (slot, role))

    glyphs = tokens.get("iconGlyphs", {})
    tones = tokens.get("iconTones", {})
    if set(tones) != {"dark", "light"}:
        raise ValueError("iconTones must define dark and light")
    for scheme_id, palette in tones.items():
        for tone, value in palette.items():
            if not HEX_RE.match(value):
                raise ValueError("bad tone %s.%s=%r" % (scheme_id, tone, value))
    for glyph_name, parts in glyphs.items():
        if not parts:
            raise ValueError("glyph %s has no parts" % glyph_name)
        for part in parts:
            if not isinstance(part, str) or not part:
                raise ValueError("glyph %s has invalid part" % glyph_name)
            if "<" in part and not (part.startswith("<") and part.endswith("/>")):
                raise ValueError("glyph %s has malformed element: %r" % (glyph_name, part))
    icons = tokens.get("icons", {})
    if not icons:
        raise ValueError("icons missing")
    for icon_name, spec in list(icons.items()) + list(
        tokens.get("qssAssets", {}).items()
    ):
        if "/" in icon_name or "\\" in icon_name or not icon_name:
            raise ValueError("bad icon name %r" % icon_name)
        glyph = spec.get("glyph")
        tone = spec.get("tone")
        if glyph not in glyphs:
            raise ValueError("icon %s references unknown glyph %r" % (icon_name, glyph))
        if tone not in tones["dark"]:
            raise ValueError("icon %s references unknown tone %r" % (icon_name, tone))

    tracks = tokens.get("tracks", {})
    for scheme_id in ("dark", "light"):
        palette = tracks.get("palette", {}).get(scheme_id, [])
        if not palette:
            raise ValueError("tracks.palette.%s missing" % scheme_id)
        for color in palette:
            if not HEX_RE.match(color):
                raise ValueError("bad track color %r" % color)
        style = tracks.get("style", {}).get(scheme_id, {})
        for key in (
            "laneAlpha",
            "clipAlpha",
            "audioMode",
            "audioContent",
            "audioDarken",
            "audioAlpha",
            "midiMode",
            "midiDarken",
            "midiAlpha",
            "labelMode",
            "labelColor",
            "labelAlpha",
            "numberColor",
        ):
            if key not in style:
                raise ValueError("tracks.style.%s.%s missing" % (scheme_id, key))
        for key in ("audioContent", "labelColor", "numberColor"):
            if not HEX_RE.match(style[key]):
                raise ValueError("tracks.style.%s.%s invalid" % (scheme_id, key))


def build_palette_conf(tokens, scheme_id):
    scheme = tokens["schemes"][scheme_id]
    label = scheme["label"]
    colors = scheme["colors"]
    lines = ["[ColorThemes]"]
    key_prefix = urllib.parse.quote(label, safe="") + "\\"
    for role, slots in tokens["paletteRoles"].items():
        resolved = []
        for slot in slots:
            resolved.append(slot if slot.startswith("#") else colors[slot])
        lines.append("%s%s=%s" % (key_prefix, role, ", ".join(resolved)))
    return "\n".join(lines) + "\n"


def build_qss(tokens, scheme_id, template):
    scheme = tokens["schemes"][scheme_id]
    colors = scheme["colors"]
    metrics = tokens["metrics"]
    typography = tokens["typography"]

    def substitute(match):
        kind, key = match.group(1), match.group(2)
        if kind == "c":
            if key not in colors:
                raise ValueError("template references unknown color %r" % key)
            return colors[key]
        if kind == "m":
            if key not in metrics:
                raise ValueError("template references unknown metric %r" % key)
            value = metrics[key]
            if isinstance(value, float) and not value.is_integer():
                return ("%.4f" % value).rstrip("0").rstrip(".")
            return str(int(value))
        if kind == "t":
            if key not in typography:
                raise ValueError("template references unknown typography %r" % key)
            value = typography[key]
            if isinstance(value, float) and not value.is_integer():
                return ("%.4f" % value).rstrip("0").rstrip(".")
            return str(value)
        raise ValueError("unknown placeholder kind %r" % kind)

    qss = template.replace("{{scheme}}", scheme["label"])
    qss = PLACEHOLDER_RE.sub(substitute, qss)
    if "{{" in qss or "}}" in qss:
        leftover = re.search(r"\{\{[^}]*\}\}", qss)
        raise ValueError(
            "unresolved template placeholder: %s"
            % (leftover.group(0) if leftover else "unbalanced braces")
        )
    return qss


def build_svg(tokens, scheme_id, glyph_name, tone_name):
    tone = tokens["iconTones"][scheme_id][tone_name]
    stroke = tokens["metrics"]["iconStrokeWidth"]
    stroke_text = ("%.4f" % float(stroke)).rstrip("0").rstrip(".")
    if "." not in stroke_text:
        stroke_text += ".0"
    parts = tokens["iconGlyphs"][glyph_name]
    lines = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24"'
        ' viewBox="0 0 24 24" fill="none" stroke="%s" stroke-width="%s"'
        ' stroke-linecap="round" stroke-linejoin="round">' % (tone, stroke_text)
    ]
    for part in parts:
        if part.startswith("<"):
            element = part
        else:
            element = '<path d="%s"/>' % part
        element = element.replace("currentColor", tone)
        lines.append("  " + element)
    lines.append("</svg>")
    return "\n".join(lines) + "\n"


def build_tokens_header(tokens):
    colors = tokens["schemes"]["dark"]["colors"]
    color_keys = list(colors.keys())
    metric_keys = list(tokens["metrics"].keys())
    typography = tokens["typography"]
    typo_keys = [
        key
        for key, value in typography.items()
        if not isinstance(value, str) and not key.endswith("FontWeight")
    ]
    weight_keys = [key for key in typography if key.endswith("FontWeight")]
    family_keys = [key for key in typography if key.endswith("FontFamily")]

    out = []
    out.append("// Generated from src/themes/moderne/tokens.json by tools/moderne/generate.py.")
    out.append("// Do not edit this file directly; edit tokens.json and regenerate.")
    out.append("#ifndef QTRACTOR_MODERNE_TOKENS_H")
    out.append("#define QTRACTOR_MODERNE_TOKENS_H")
    out.append("")
    out.append("#include <QColor>")
    out.append("#include <QRgb>")
    out.append("")
    out.append("namespace qtractorModerneTokens")
    out.append("{")
    out.append("")
    out.append("enum Scheme { Dark = 0, Light = 1 };")
    out.append("")
    out.append("enum ColorId {")
    for i, key in enumerate(color_keys):
        out.append("\t%s%s%s" % (pascal(key), " = %d" % i if i == 0 else "", ","))
    out.append("\tColorIdCount")
    out.append("};")
    out.append("")
    out.append("inline QRgb color ( bool dark, ColorId id )")
    out.append("{")
    out.append("\tstatic const QRgb table[2][ColorIdCount] = {")
    for scheme_id in ("dark", "light"):
        palette = tokens["schemes"][scheme_id]["colors"]
        out.append("\t\t{")
        for i, key in enumerate(color_keys):
            out.append(
                "\t\t\t0x%08XU%s // %s"
                % (hex_to_argb(palette[key]), "," if i + 1 < len(color_keys) else "", key)
            )
        out.append("\t\t}%s" % ("," if scheme_id == "dark" else ""))
    out.append("\t};")
    out.append("\treturn table[dark ? 0 : 1][id];")
    out.append("}")
    out.append("")
    out.append("inline QColor qcolor ( bool dark, ColorId id )")
    out.append("{")
    out.append("\treturn QColor::fromRgb(color(dark, id));")
    out.append("}")
    out.append("")
    int_metrics = [
        k for k in metric_keys
        if not isinstance(tokens["metrics"][k], float) or float(tokens["metrics"][k]).is_integer()
    ]
    float_metrics = [
        k for k in metric_keys
        if isinstance(tokens["metrics"][k], float) and not float(tokens["metrics"][k]).is_integer()
    ]

    if int_metrics:
        out.append("enum IntMetricId {")
        for i, key in enumerate(int_metrics):
            out.append("\t%s%s%s" % (pascal(key), " = %d" % i if i == 0 else "", ","))
        out.append("\tIntMetricIdCount")
        out.append("};")
        out.append("")
        out.append("inline int intMetric ( IntMetricId id )")
        out.append("{")
        out.append("\tstatic const int table[IntMetricIdCount] = {")
        for i, key in enumerate(int_metrics):
            out.append(
                "\t\t%d%s // %s"
                % (int(tokens["metrics"][key]), "," if i + 1 < len(int_metrics) else "", key)
            )
        out.append("\t};")
        out.append("\treturn table[id];")
        out.append("}")
        out.append("")
    if float_metrics:
        out.append("enum FloatMetricId {")
        for i, key in enumerate(float_metrics):
            out.append("\t%s%s%s" % (pascal(key), " = %d" % i if i == 0 else "", ","))
        out.append("\tFloatMetricIdCount")
        out.append("};")
        out.append("")
        out.append("inline double floatMetric ( FloatMetricId id )")
        out.append("{")
        out.append("\tstatic const double table[FloatMetricIdCount] = {")
        for i, key in enumerate(float_metrics):
            out.append(
                "\t\t%s%s // %s"
                % (c_float(tokens["metrics"][key]), "," if i + 1 < len(float_metrics) else "", key)
            )
        out.append("\t};")
        out.append("\treturn table[id];")
        out.append("}")
        out.append("")
    if typo_keys:
        out.append("enum TypographyId {")
        for i, key in enumerate(typo_keys):
            out.append("\t%s%s%s" % (pascal(key), " = %d" % i if i == 0 else "", ","))
        out.append("\tTypographyIdCount")
        out.append("};")
        out.append("")
        out.append("inline double typography ( TypographyId id )")
        out.append("{")
        out.append("\tstatic const double table[TypographyIdCount] = {")
        for i, key in enumerate(typo_keys):
            out.append(
                "\t\t%s%s // %s"
                % (c_float(typography[key]), "," if i + 1 < len(typo_keys) else "", key)
            )
        out.append("\t};")
        out.append("\treturn table[id];")
        out.append("}")
        out.append("")
    if weight_keys:
        out.append("enum FontWeightId {")
        for i, key in enumerate(weight_keys):
            out.append("\t%s%s%s" % (pascal(key), " = %d" % i if i == 0 else "", ","))
        out.append("\tFontWeightIdCount")
        out.append("};")
        out.append("")
        out.append("inline int fontWeight ( FontWeightId id )")
        out.append("{")
        out.append("\tstatic const int table[FontWeightIdCount] = {")
        for i, key in enumerate(weight_keys):
            out.append(
                "\t\t%d%s // %s"
                % (int(typography[key]), "," if i + 1 < len(weight_keys) else "", key)
            )
        out.append("\t};")
        out.append("\treturn table[id];")
        out.append("}")
        out.append("")
    if family_keys:
        out.append("enum FontFamilyId {")
        for i, key in enumerate(family_keys):
            out.append("\t%s%s%s" % (pascal(key), " = %d" % i if i == 0 else "", ","))
        out.append("\tFontFamilyIdCount")
        out.append("};")
        out.append("")
        out.append("inline const char *fontFamily ( FontFamilyId id )")
        out.append("{")
        out.append("\tstatic const char *const table[FontFamilyIdCount] = {")
        for i, key in enumerate(family_keys):
            out.append(
                "\t\t%s%s // %s"
                % (
                    c_string(typography[key]),
                    "," if i + 1 < len(family_keys) else "",
                    key,
                )
            )
        out.append("\t};")
        out.append("\treturn table[id];")
        out.append("}")
        out.append("")

    out.append("struct TrackStyle")
    out.append("{")
    out.append("\tdouble laneAlpha;")
    out.append("\tdouble clipAlpha;")
    out.append("\tdouble audioAlpha;")
    out.append("\tdouble audioDarken;")
    out.append("\tdouble midiDarken;")
    out.append("\tdouble midiAlpha;")
    out.append("\tdouble labelAlpha;")
    out.append("\tconst char *audioMode;")
    out.append("\tconst char *audioContent;")
    out.append("\tconst char *midiMode;")
    out.append("\tconst char *labelMode;")
    out.append("\tconst char *labelColor;")
    out.append("\tconst char *numberColor;")
    out.append("};")
    out.append("")
    out.append("inline const TrackStyle &trackStyle ( bool dark )")
    out.append("{")
    out.append("\tstatic const TrackStyle table[2] = {")
    for scheme_id in ("dark", "light"):
        s = tokens["tracks"]["style"][scheme_id]
        out.append("\t\t{")
        out.append("\t\t\t%s, %s, %s, %s, %s, %s, %s," % (
            c_float(s["laneAlpha"]),
            c_float(s["clipAlpha"]),
            c_float(s["audioAlpha"]),
            c_float(s["audioDarken"]),
            c_float(s["midiDarken"]),
            c_float(s["midiAlpha"]),
            c_float(s["labelAlpha"]),
        ))
        out.append("\t\t\t%s, %s, %s, %s," % (
            c_string(s["audioMode"]),
            c_string(s["audioContent"]),
            c_string(s["midiMode"]),
            c_string(s["labelMode"]),
        ))
        out.append("\t\t\t%s, %s" % (
            c_string(s["labelColor"]),
            c_string(s["numberColor"]),
        ))
        out.append("\t\t}%s" % ("," if scheme_id == "dark" else ""))
    out.append("\t};")
    out.append("\treturn table[dark ? 0 : 1];")
    out.append("}")
    out.append("")
    out.append("inline const char *trackColor ( bool dark, int index )")
    out.append("{")
    out.append("\tstatic const char *const darkColors[] = {")
    dark_colors = tokens["tracks"]["palette"]["dark"]
    for i, color in enumerate(dark_colors):
        out.append(
            "\t\t%s%s"
            % (c_string(color), "," if i + 1 < len(dark_colors) else "")
        )
    out.append("\t};")
    out.append("\tstatic const char *const lightColors[] = {")
    light_colors = tokens["tracks"]["palette"]["light"]
    for i, color in enumerate(light_colors):
        out.append(
            "\t\t%s%s"
            % (c_string(color), "," if i + 1 < len(light_colors) else "")
        )
    out.append("\t};")
    out.append("\tconst int count = %d;" % len(dark_colors))
    out.append("\tif (index < 0)")
    out.append("\t\tindex = 0;")
    out.append("\treturn (dark ? darkColors : lightColors)[index % count];")
    out.append("}")
    out.append("")
    out.append("inline int trackColorCount()")
    out.append("{")
    out.append("\treturn %d;" % len(dark_colors))
    out.append("}")
    out.append("")
    out.append("} // namespace qtractorModerneTokens")
    out.append("")
    out.append("#endif // QTRACTOR_MODERNE_TOKENS_H")
    out.append("")
    return "\n".join(out)


def build_outputs(root):
    tokens = load_tokens(root)
    template_path = root / "src" / "themes" / "moderne" / "template.qss"
    template = template_path.read_text(encoding="utf-8")

    outputs = {}
    for scheme_id, scheme in tokens["schemes"].items():
        label = scheme["label"]
        outputs["src/palette/%s.conf" % label] = build_palette_conf(tokens, scheme_id)
        outputs["src/themes/moderne-%s.qss" % scheme_id] = build_qss(
            tokens, scheme_id, template
        )
        for icon_name, spec in sorted(tokens["icons"].items()):
            outputs["src/images/moderne/%s/%s.svg" % (scheme_id, icon_name)] = build_svg(
                tokens, scheme_id, spec["glyph"], spec["tone"]
            )
        for asset_name, spec in sorted(tokens["qssAssets"].items()):
            outputs["src/images/moderne/%s/%s.svg" % (scheme_id, asset_name)] = build_svg(
                tokens, scheme_id, spec["glyph"], spec["tone"]
            )
    outputs["src/qtractorModerneTokens.h"] = build_tokens_header(tokens)
    return tokens, outputs


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--root",
        default=str(Path(__file__).resolve().parents[2]),
        help="repository root (default: derived from script location)",
    )
    parser.add_argument(
        "--check",
        action="store_true",
        help="verify generated files match tokens.json without writing",
    )
    args = parser.parse_args(argv)
    root = Path(args.root).resolve()

    _, outputs = build_outputs(root)

    if args.check:
        problems = []
        for rel, content in sorted(outputs.items()):
            path = root / rel
            if not path.is_file():
                problems.append("missing: %s" % rel)
                continue
            if path.read_bytes() != content.encode("utf-8"):
                problems.append("out of date: %s" % rel)
        generated_dirs = [root / "src" / "images" / "moderne" / "dark",
                          root / "src" / "images" / "moderne" / "light"]
        for directory in generated_dirs:
            if directory.is_dir():
                for path in sorted(directory.glob("*.svg")):
                    rel = path.relative_to(root).as_posix()
                    if rel not in outputs:
                        problems.append("unexpected generated file: %s" % rel)
        if problems:
            for problem in problems:
                print(problem, file=sys.stderr)
            print("moderne: %d generated file(s) out of date" % len(problems), file=sys.stderr)
            return 1
        print("moderne: %d generated files are up to date" % len(outputs))
        return 0

    for rel, content in sorted(outputs.items()):
        path = root / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        data = content.encode("utf-8")
        if path.is_file() and path.read_bytes() == data:
            continue
        if not path.is_file() or path.read_bytes() != data:
            tmp = path.with_name(path.name + ".tmp")
            tmp.write_bytes(data)
            tmp.replace(path)
    # Remove stale generated SVG files.
    generated_dirs = [root / "src" / "images" / "moderne" / "dark",
                      root / "src" / "images" / "moderne" / "light"]
    for directory in generated_dirs:
        if directory.is_dir():
            for path in sorted(directory.glob("*.svg")):
                rel = path.relative_to(root).as_posix()
                if rel not in outputs:
                    path.unlink()
    tokens = load_tokens(root)
    print(
        "moderne: wrote %d files (icons: %d x 2 schemes, colors: %d, metrics: %d)"
        % (
            len(outputs),
            len(tokens["icons"]),
            len(tokens["schemes"]["dark"]["colors"]),
            len(tokens["metrics"]),
        )
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
