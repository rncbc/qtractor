#!/usr/bin/env python3
"""Update qtractor.qrc to include Moderne theme resources."""
import xml.etree.ElementTree as ET
from pathlib import Path

root = Path("/Users/subhankardas/Downloads/QTractor Moderne/qtractor")
qrc_path = root / "src" / "qtractor.qrc"

# Parse existing qrc
tree = ET.parse(qrc_path)
qresource = tree.getroot()

# Files to add
new_files = [
    # Palette confs
    "palette/Moderne Dark.conf",
    "palette/Moderne Light.conf",
    # QSS themes
    "themes/modern-dark.qss",
    "themes/modern-light.qss",
]

# Add Moderne icons (dark)
dark_icons_dir = root / "src" / "images" / "moderne" / "dark"
for f in sorted(dark_icons_dir.glob("*.svg")):
    new_files.append(f"images/moderne/dark/{f.name}")

# Add Moderne icons (light)
light_icons_dir = root / "src" / "images" / "moderne" / "light"
for f in sorted(light_icons_dir.glob("*.svg")):
    new_files.append(f"images/moderne/light/{f.name}")

# Get existing files to avoid duplicates
existing = set()
for file_elem in qresource.findall("file"):
    existing.add(file_elem.text)

# Add new files
for f in new_files:
    if f not in existing:
        file_elem = ET.SubElement(qresource, "file")
        file_elem.text = f
        file_elem.tail = "\n        "

# Write back with proper formatting
def indent(elem, level=0):
    i = "\n" + level * "    "
    if len(elem):
        if not elem.text or not elem.text.strip():
            elem.text = i + "    "
        if not elem.tail or not elem.tail.strip():
            elem.tail = i
        for child in elem:
            indent(child, level + 1)
        if not elem.tail or not elem.tail.strip():
            elem.tail = i
    else:
        if level and (not elem.tail or not elem.tail.strip()):
            elem.tail = i

indent(qresource)
tree.write(qrc_path, encoding="utf-8", xml_declaration=True)
print(f"Updated qtractor.qrc with {len(new_files)} new files")

if __name__ == "__main__":
    main()