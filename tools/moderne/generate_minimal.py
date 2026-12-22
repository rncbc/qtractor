#!/usr/bin/env python3
"""Generate minimal Moderne theme package: icons, palette confs, QSS."""
import json
import os
from pathlib import Path

# Color tokens
DARK = {
    "window": "#1b1c22", "panel": "#25272f", "panelAlt": "#2f323c", "panelActive": "#3a3d49",
    "rowCurrent": "#3d404c", "border": "#14151a", "borderSubtle": "#3a3d49", "text": "#e4e6ee",
    "textStrong": "#ffffff", "textMuted": "#a3a7b8", "textDisabled": "#6b7088", "icon": "#d0d3e0",
    "iconMuted": "#8b90a3", "accent": "#7684f7", "accentBright": "#8d99ff", "accentText": "#14151a",
    "accentSoft": "#4a54a8", "accentWash": "#2a2e44", "selection": "#4a54a8", "selectionText": "#ffffff",
    "inputBg": "#1e2027", "inputBgAlt": "#1b1c22", "baseAlt": "#1a1b21", "buttonBg": "#3a3d49",
    "buttonHover": "#444856", "buttonPressed": "#2f323c", "buttonText": "#e4e6ee",
    "buttonPrimaryBg": "#7684f7", "buttonPrimaryHover": "#8d99ff", "buttonPrimaryText": "#14151a",
    "toolbarButtonActiveBg": "#3a3d49", "toolbarButtonActiveText": "#ffffff", "green": "#6cc5a1",
    "greenStrong": "#2fa84f", "red": "#ff6b6b", "redStrong": "#d64545", "yellow": "#e8d23a",
    "folder": "#e8b84a", "blue": "#4aa3ff", "cyan": "#4fc3c3", "meterGreen": "#3fd07a",
    "meterYellow": "#e8d23a", "meterRed": "#ff5a5a", "meterBack": "#14151a", "lcdBg": "#111217",
    "lcdText": "#7be0a8", "lcdBorder": "#3a3d49", "playhead": "#ff5a5a", "loop": "#4aa3ff",
    "editHead": "#8d99ff", "gridLine": "#2a2d37", "gridLineStrong": "#3a3d49", "laneBg": "#1e2027",
    "laneBgAlt": "#22242c", "trackCurrent": "#3d404c", "trackSelected": "#4a54a8",
    "trackHeaderBg": "#25272f", "pluginDotActive": "#3fd07a", "pluginDotInactive": "#4a4e60",
    "connectAccent": "#7684f7", "connectGreen": "#6cc5a1", "connectYellow": "#e8b84a",
    "tooltipBg": "#2f323c", "tooltipText": "#e4e6ee", "chipYellowBg": "#e8d23a", "chipYellowText": "#14151a",
    "chipRedBg": "#d64545", "chipRedText": "#ffffff", "chipGreenBg": "#2fa84f", "chipGreenText": "#ffffff",
    "chipBlueBg": "#4aa3ff", "chipBlueText": "#14151a", "scrollHandle": "#4a4e60", "scrollHandleHover": "#5a5e70",
    "scrollTrack": "#1e2027", "splitterHandle": "#14151a", "midiNote": "#7684f7", "midiNoteSelected": "#aeb6ff",
    "midiVelocity": "#3fd07a", "midiVelocitySelected": "#aeb6ff", "midiKeyWhite": "#ffffff",
    "midiKeyBlack": "#1b1c22", "midiKeyText": "#5b6074", "midiKeyBorder": "#3a3d49",
    "midiGridLine": "#24262e", "midiRowAlt": "#20222a", "midiBg": "#1b1c22", "mixerStripBg": "#25272f",
    "mixerStripSelectedBg": "#2f323c", "mixerPluginBg": "#1e2027", "mixerControlBg": "#3a3d49",
    "mixerFaderTrack": "#111217", "mixerMeterBg": "#14151a", "mixerKnob": "#7684f7",
    "mixerMonitorOnBg": "#2fa84f", "mixerMonitorOnText": "#ffffff", "mixerValueBg": "#111217",
    "mixerValueText": "#7be0a8", "paletteLight": "#4a4e60", "paletteMidlight": "#3a3d49",
    "paletteMid": "#2a2c35", "paletteDark": "#14151a", "paletteShadow": "#14151a",
    "white": "#ffffff",
}

LIGHT = {
    "window": "#f6f7fa", "panel": "#eceef3", "panelAlt": "#dde0ea", "panelActive": "#dfe2ea",
    "rowCurrent": "#d3d8f5", "border": "#c9ccd6", "borderSubtle": "#d3d6e0", "text": "#1d1f27",
    "textStrong": "#1d1f27", "textMuted": "#5b6074", "textDisabled": "#9aa0b5", "icon": "#3a3e4d",
    "iconMuted": "#6a6f84", "accent": "#7684f7", "accentBright": "#4f5fe0", "accentText": "#ffffff",
    "accentSoft": "#d8dcf8", "accentWash": "#eceefe", "selection": "#4a54a8", "selectionText": "#ffffff",
    "inputBg": "#ffffff", "inputBgAlt": "#fbfbfd", "baseAlt": "#fbfbfd", "buttonBg": "#dfe2ea",
    "buttonHover": "#d3d6e0", "buttonPressed": "#c9ccd6", "buttonText": "#1d1f27",
    "buttonPrimaryBg": "#7684f7", "buttonPrimaryHover": "#6472f0", "buttonPrimaryText": "#ffffff",
    "toolbarButtonActiveBg": "#d8dcf8", "toolbarButtonActiveText": "#1d1f27", "green": "#1f9d6e",
    "greenStrong": "#2fa84f", "red": "#d64545", "redStrong": "#d64545", "yellow": "#c98a10",
    "folder": "#c98a10", "blue": "#1f6fe0", "cyan": "#2b6b6b", "meterGreen": "#3fd07a",
    "meterYellow": "#e8d23a", "meterRed": "#ff5a5a", "meterBack": "#14151a", "lcdBg": "#111217",
    "lcdText": "#7be0a8", "lcdBorder": "#c9ccd6", "playhead": "#ff5a5a", "loop": "#4aa3ff",
    "editHead": "#4f5fe0", "gridLine": "#dfe2ea", "gridLineStrong": "#c9ccd6", "laneBg": "#f6f7fa",
    "laneBgAlt": "#f0f1f6", "trackCurrent": "#d3d8f5", "trackSelected": "#4a54a8",
    "trackHeaderBg": "#eceef3", "pluginDotActive": "#1f9d6e", "pluginDotInactive": "#c9ccd6",
    "connectAccent": "#7684f7", "connectGreen": "#1f9d6e", "connectYellow": "#c98a10",
    "tooltipBg": "#dde0ea", "tooltipText": "#1d1f27", "chipYellowBg": "#e8d23a", "chipYellowText": "#14151a",
    "chipRedBg": "#d64545", "chipRedText": "#ffffff", "chipGreenBg": "#2fa84f", "chipGreenText": "#ffffff",
    "chipBlueBg": "#1f6fe0", "chipBlueText": "#ffffff", "scrollHandle": "#b9bdcc", "scrollHandleHover": "#9aa0b5",
    "scrollTrack": "#f6f7fa", "splitterHandle": "#d3d6e0", "midiNote": "#7684f7", "midiNoteSelected": "#aeb6ff",
    "midiVelocity": "#1f9d6e", "midiVelocitySelected": "#aeb6ff", "midiKeyWhite": "#ffffff",
    "midiKeyBlack": "#2b2d36", "midiKeyText": "#5b6074", "midiKeyBorder": "#c9ccd6",
    "midiGridLine": "#e3e5ee", "midiRowAlt": "#f1f2f7", "midiBg": "#ffffff", "mixerStripBg": "#eceef3",
    "mixerStripSelectedBg": "#dde0ea", "mixerPluginBg": "#ffffff", "mixerControlBg": "#dfe2ea",
    "mixerFaderTrack": "#ffffff", "mixerMeterBg": "#14151a", "mixerKnob": "#7684f7",
    "mixerMonitorOnBg": "#2fa84f", "mixerMonitorOnText": "#ffffff", "mixerValueBg": "#111217",
    "mixerValueText": "#7be0a8", "paletteLight": "#ffffff", "paletteMidlight": "#f0f1f6",
    "paletteMid": "#d3d6e0", "paletteDark": "#c9ccd6", "paletteShadow": "#b9bdcc",
    "white": "#ffffff",
}

STROKE_WIDTH = "1.7"

# Load glyphs from JSON
with open(Path(__file__).parent / "glyphs.json", "r") as f:
    GLYPHS = json.load(f)

ICONS = {
    "clipEdit": ("clipPencil", "icon"),
    "clipNew": ("clipPlus", "icon"),
    "clipProperties": ("sliders", "icon"),
    "clipRecord": ("clipRecord", "red"),
    "document-open": ("folderOpen", "icon"),
    "editCopy": ("copy", "icon"),
    "editCut": ("scissors", "icon"),
    "editDelete": ("trash", "icon"),
    "editModeDraw": ("pencil", "accent"),
    "editModeOff": ("cursor", "icon"),
    "editModeOn": ("cursor", "accent"),
    "editPaste": ("copy", "icon"),
    "editRedo": ("redo", "icon"),
    "editSelectClip": ("selectClip", "icon"),
    "editSelectCurve": ("selectCurve", "icon"),
    "editSelectRange": ("selectRange", "icon"),
    "editSelectRect": ("selectRect", "icon"),
    "editUndo": ("undo", "icon"),
    "fadeIn": ("fadeIn", "accent"),
    "fadeOut": ("fadeOut", "accent"),
    "fileNew": ("file", "icon"),
    "fileOpen": ("folder", "icon"),
    "fileSave": ("save", "icon"),
    "formAccept": ("check", "green"),
    "formAdd": ("plus", "green"),
    "formColor": ("palette", "icon"),
    "formConnect": ("link", "green"),
    "formCreate": ("filePlus", "green"),
    "formDisconnect": ("unlink", "red"),
    "formDisconnectAll": ("unlinkAll", "red"),
    "formEdit": ("pencil", "icon"),
    "formMoveDown": ("chevronDown", "icon"),
    "formMoveUp": ("chevronUp", "icon"),
    "formOpen": ("folderOpen", "icon"),
    "formRefresh": ("refresh", "icon"),
    "formReject": ("x", "red"),
    "formRemove": ("minus", "red"),
    "formSave": ("save", "icon"),
    "helpShortcuts": ("keyboard", "icon"),
    "itemAudioClientIn": ("clientIn", "green"),
    "itemAudioClientOut": ("clientOut", "green"),
    "itemAudioFile": ("audioFile", "green"),
    "itemAudioPortIn": ("portIn", "green"),
    "itemAudioPortOut": ("portOut", "green"),
    "itemAudioPortPhysIn": ("portPhysIn", "green"),
    "itemAudioPortPhysOut": ("portPhysOut", "green"),
    "itemBeat": ("note", "icon"),
    "itemCdUp": ("arrowUpInto", "icon"),
    "itemChannel": ("channel", "icon"),
    "itemClear": ("eraser", "icon"),
    "itemControllers": ("sliders", "accent"),
    "itemFile": ("file", "icon"),
    "itemGroup": ("folder", "folder"),
    "itemGroupOpen": ("folderOpen", "folder"),
    "itemHome": ("home", "icon"),
    "itemInstrument": ("music", "icon"),
    "itemLedDim": ("led", "yellow"),
    "itemLedOff": ("led", "muted"),
    "itemLedOn": ("led", "green"),
    "itemMidiClientIn": ("clientIn", "yellow"),
    "itemMidiClientOut": ("clientOut", "yellow"),
    "itemMidiFile": ("midiFile", "yellow"),
    "itemMidiPortIn": ("portIn", "yellow"),
    "itemMidiPortOut": ("portOut", "yellow"),
    "itemNone": ("modeNone", "muted"),
    "itemNotes": ("note", "icon"),
    "itemNrpns": ("sliders", "green"),
    "itemPatches": ("grid", "icon"),
    "itemProperty": ("fileProperty", "icon"),
    "itemReset": ("undo", "icon"),
    "itemRpns": ("sliders", "yellow"),
    "itemSessionFile": ("sessionFile", "accent"),
    "pluginEdit": ("pencil", "icon"),
    "pluginProperties": ("gear", "icon"),
    "pluginSelect": ("plug", "accent"),
    "qtractorAudioEditor": ("windowAudio", "primary"),
    "qtractorConnections": ("connections", "primary"),
    "qtractorMidiEditor": ("windowMidi", "primary"),
    "qtractorMixer": ("windowMixer", "primary"),
    "qtractorPlugin": ("windowPlugin", "primary"),
    "qtractorTracks": ("windowTracks", "primary"),
    "trackAdd": ("plusBox", "green"),
    "trackAudio": ("waveform", "green"),
    "trackCurveCapture": ("curveCapture", "accent"),
    "trackCurveEnabled": ("curve", "green"),
    "trackCurveNone": ("curveNone", "muted"),
    "trackCurveProcess": ("curveProcess", "accent"),
    "trackIconBass1": ("guitar", "accent"),
    "trackIconBass2": ("guitar", "accent"),
    "trackIconDrums1": ("drums", "icon"),
    "trackIconDrums2": ("drums", "icon"),
    "trackIconGuitar1": ("guitar", "icon"),
    "trackIconGuitar2": ("guitar", "icon"),
    "trackIconMicrophone1": ("microphone", "icon"),
    "trackIconMicrophone2": ("microphone", "icon"),
    "trackIconPiano1": ("piano", "icon"),
    "trackIconPiano2": ("piano", "icon"),
    "trackIconSpeaker1": ("speaker", "icon"),
    "trackIconTrumpet1": ("trumpet", "icon"),
    "trackIconViolin1": ("violin", "icon"),
    "trackMidi": ("piano", "yellow"),
    "trackMidiOff": ("pianoOff", "muted"),
    "trackMidiOn": ("piano", "yellow"),
    "trackProperties": ("sliders", "icon"),
    "trackRemove": ("minusBox", "red"),
    "transportAutoBackward": ("autoBackward", "icon"),
    "transportBackward": ("backward", "primary"),
    "transportContinue": ("continuePlay", "green"),
    "transportCountIn": ("countIn", "accent"),
    "transportFastForward": ("fastforward", "primary"),
    "transportFollow": ("follow", "accent"),
    "transportForward": ("forward", "primary"),
    "transportLoop": ("loop", "accent"),
    "transportMetro": ("metro", "yellow"),
    "transportModeFull": ("modeFull", "green"),
    "transportModeMaster": ("modeMaster", "accent"),
    "transportModeNone": ("modeNone", "muted"),
    "transportModeSlave": ("modeSlave", "yellow"),
    "transportPanic": ("panic", "yellow"),
    "transportPause": ("pause", "accent"),
    "transportPlay": ("play", "playText"),
    "transportPunch": ("punch", "red"),
    "transportRecord": ("record", "red"),
    "transportRewind": ("rewind", "primary"),
    "transportStop": ("stop", "icon"),
    "viewConnections": ("connections", "icon"),
    "viewDrumMode": ("drums", "yellow"),
    "viewEvents": ("sliders", "icon"),
    "viewFileSystem": ("folderOpen", "folder"),
    "viewFiles": ("folder", "folder"),
    "viewMessages": ("message", "icon"),
    "viewMixer": ("windowMixer", "icon"),
    "viewPreview": ("eye", "icon"),
    "viewSessionList": ("list", "icon"),
    "viewZoomIn": ("zoomIn", "icon"),
    "viewZoomOut": ("zoomOut", "icon"),
    "viewZoomReset": ("zoomReset", "icon"),
    "viewZoomTool": ("zoomTool", "accent"),
}

QSS_ASSETS = {
    "qss-check": ("check", "playText"),
    "qss-dash": ("minus", "playText"),
    "qss-radio-dot": ("dot", "playText"),
    "qss-chevron-down": ("chevronDown", "icon"),
    "qss-chevron-up": ("chevronUp", "icon"),
    "qss-close": ("x", "icon"),
    "qss-float": ("window", "icon"),
}

DARK_TONES = {
    "icon": DARK["icon"], "muted": DARK["iconMuted"], "accent": DARK["accentBright"],
    "primary": DARK["accent"], "green": DARK["green"], "red": DARK["red"],
    "yellow": DARK["yellow"], "folder": DARK["folder"], "blue": DARK["blue"],
    "cyan": DARK["cyan"], "white": "#ffffff", "playText": DARK["accentText"],
}
LIGHT_TONES = {
    "icon": LIGHT["icon"], "muted": LIGHT["iconMuted"], "accent": LIGHT["accentBright"],
    "primary": LIGHT["accent"], "green": LIGHT["green"], "red": LIGHT["red"],
    "yellow": LIGHT["yellow"], "folder": LIGHT["folder"], "blue": LIGHT["blue"],
    "cyan": LIGHT["cyan"], "white": "#ffffff", "playText": LIGHT["accentText"],
}

def build_svg(scheme_colors, tone_name, glyph_name):
    tone = scheme_colors[tone_name]
    parts = GLYPHS[glyph_name]
    lines = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24"'
        ' viewBox="0 0 24 24" fill="none" stroke="%s" stroke-width="%s"'
        ' stroke-linecap="round" stroke-linejoin="round">' % (tone, STROKE_WIDTH)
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

def build_palette_conf(scheme_colors, label):
    lines = ["[ColorThemes]"]
    prefix = label.replace(" ", "%20") + "\\"
    roles = {
        "Window": ["window", "window", "window"],
        "WindowText": ["text", "text", "textDisabled"],
        "Button": ["panel", "panel", "panel"],
        "ButtonText": ["text", "text", "textDisabled"],
        "Light": ["paletteLight", "paletteLight", "paletteLight"],
        "Midlight": ["paletteMidlight", "paletteMidlight", "paletteMidlight"],
        "Dark": ["paletteDark", "paletteDark", "paletteDark"],
        "Mid": ["paletteMid", "paletteMid", "paletteMid"],
        "Text": ["text", "text", "textDisabled"],
        "BrightText": ["white", "white", "white"],
        "Base": ["inputBg", "inputBg", "inputBg"],
        "AlternateBase": ["baseAlt", "baseAlt", "baseAlt"],
        "Shadow": ["paletteShadow", "paletteShadow", "paletteShadow"],
        "Highlight": ["selection", "selection", "selection"],
        "HighlightedText": ["selectionText", "selectionText", "selectionText"],
        "Link": ["accentBright", "accentBright", "textDisabled"],
        "LinkVisited": ["accent", "accent", "textDisabled"],
        "ToolTipBase": ["tooltipBg", "tooltipBg", "tooltipBg"],
        "ToolTipText": ["tooltipText", "tooltipText", "textDisabled"],
        "PlaceholderText": ["textMuted", "textMuted", "textDisabled"],
        "NoRole": ["#000000", "#000000", "#000000"],
    }
    for role, slots in roles.items():
        resolved = [slots[0] if slots[0].startswith("#") else scheme_colors[slots[0]],
                    slots[1] if slots[1].startswith("#") else scheme_colors[slots[1]],
                    slots[2] if slots[2].startswith("#") else scheme_colors[slots[2]]]
        lines.append("%s%s=%s" % (prefix, role, ", ".join(resolved)))
    return "\n".join(lines) + "\n"

DARK_QSS = """/*
 * QTractor Moderne — Moderne Dark style sheet.
 * Generated minimal theme package.
 */

QWidget { color: #e4e6ee; selection-background-color: #4a54a8; selection-color: #ffffff; }
QWidget:disabled { color: #6b7088; }
QMainWindow, QDialog { background-color: #1b1c22; }
QMainWindow::separator { background-color: #14151a; width: 1px; height: 1px; }

QMenuBar { background-color: #25272f; color: #e4e6ee; border: 0; border-bottom: 1px solid #14151a; padding: 0 14px; min-height: 30px; }
QMenuBar::item { background-color: transparent; color: #e4e6ee; padding: 5px 10px; margin: 0; border-radius: 4px; }
QMenuBar::item:selected { background-color: #3a3d49; }
QMenuBar::item:pressed { background-color: #2f323c; }
QMenu { background-color: #2f323c; color: #e4e6ee; border: 1px solid #14151a; padding: 4px; }
QMenu::item { padding: 5px 22px 5px 10px; border-radius: 4px; background-color: transparent; }
QMenu::item:selected { background-color: #7684f7; color: #14151a; }
QMenu::item:disabled { color: #6b7088; }
QMenu::separator { height: 1px; background-color: #3a3d49; margin: 4px 10px; }
QMenu::indicator { width: 16px; height: 16px; }

QToolBar { background-color: #25272f; color: #e4e6ee; border: 0; border-bottom: 1px solid #14151a; spacing: 2px; padding: 0 8px; min-height: 46px; }
QToolBar::separator { background-color: #3a3d49; width: 1px; margin: 5px 4px; }
QToolBar QToolButton { background-color: transparent; color: #d0d3e0; border: 0; border-radius: 5px; padding: 0; margin: 0; min-width: 34px; min-height: 34px; }
QToolBar QToolButton:hover { background-color: #3a3d49; }
QToolBar QToolButton:pressed, QToolBar QToolButton:checked { background-color: #3a3d49; color: #ffffff; }
QToolBar QToolButton:disabled { color: #6b7088; }
QToolBar QToolButton::menu-indicator { image: none; width: 0; }
QToolBar QToolButton#transportPlayButton { background-color: #7684f7; border-radius: 5px; }
QToolBar QToolButton#transportPlayButton:hover { background-color: #8d99ff; }
QToolBar QToolButton#transportPlayButton:pressed { background-color: #7684f7; }

QToolBar QComboBox { background-color: #1e2027; color: #e4e6ee; border: 1px solid #3a3d49; border-radius: 5px; padding: 0 8px; min-height: 28px; }
QToolBar#timeToolbar { padding: 0 8px; }
QToolBar#timeToolbar QAbstractSpinBox { background-color: #111217; color: #7be0a8; border: 1px solid #3a3d49; border-radius: 5px; padding: 5px 12px; font-family: "monospace"; font-size: 19px; font-weight: 500; selection-background-color: #7be0a8; selection-color: #111217; }
QToolBar#timeToolbar QAbstractSpinBox::up-button, QToolBar#timeToolbar QAbstractSpinBox::down-button { width: 0; border: 0; background: transparent; }

QPushButton { background-color: #3a3d49; color: #e4e6ee; border: 1px solid transparent; border-radius: 5px; padding: 4px 14px; min-height: 28px; font-weight: 500; }
QPushButton:hover { background-color: #444856; }
QPushButton:pressed { background-color: #2f323c; }
QPushButton:default { background-color: #7684f7; color: #14151a; font-weight: 600; }
QPushButton:default:hover { background-color: #8d99ff; }
QPushButton:disabled { color: #6b7088; }
QPushButton:flat { background-color: transparent; }
QPushButton::menu-indicator { subcontrol-origin: padding; subcontrol-position: right center; right: 4px; }

QToolButton { background-color: transparent; color: #d0d3e0; border: 1px solid transparent; border-radius: 5px; padding: 3px; }
QToolButton:hover { background-color: #3a3d49; }
QToolButton:pressed, QToolButton:checked { background-color: #3a3d49; color: #ffffff; }
QToolButton:disabled { color: #6b7088; }
QToolButton::menu-indicator { image: none; }

QLineEdit, QTextEdit, QPlainTextEdit, QTextBrowser, QSpinBox, QDoubleSpinBox, QComboBox { background-color: #1e2027; color: #e4e6ee; border: 1px solid #3a3d49; border-radius: 5px; selection-background-color: #4a54a8; selection-color: #ffffff; }
QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox { min-height: 28px; padding: 0 10px; }
QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus, QComboBox:on { border-color: #7684f7; }
QLineEdit:disabled, QTextEdit:disabled, QPlainTextEdit:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled, QComboBox:disabled { color: #6b7088; background-color: #1a1b21; }
QComboBox { padding-right: 22px; }
QComboBox::drop-down { border: 0; background: transparent; width: 22px; subcontrol-origin: padding; subcontrol-position: top right; }
QComboBox::down-arrow { image: url(:/images/moderne/dark/qss-chevron-down.svg); width: 12px; height: 12px; }
QComboBox QAbstractItemView { background-color: #2f323c; color: #e4e6ee; border: 1px solid #14151a; selection-background-color: #4a54a8; selection-color: #ffffff; outline: 0; }
QSpinBox::up-button, QDoubleSpinBox::up-button { subcontrol-origin: border; subcontrol-position: top right; width: 16px; border: 0; background: transparent; }
QSpinBox::down-button, QDoubleSpinBox::down-button { subcontrol-origin: border; subcontrol-position: bottom right; width: 16px; border: 0; background: transparent; }
QSpinBox::up-arrow, QDoubleSpinBox::up-arrow { image: url(:/images/moderne/dark/qss-chevron-up.svg); width: 10px; height: 10px; }
QSpinBox::down-arrow, QDoubleSpinBox::down-arrow { image: url(:/images/moderne/dark/qss-chevron-down.svg); width: 10px; height: 10px; }

QCheckBox, QRadioButton { spacing: 8px; color: #e4e6ee; background-color: transparent; }
QCheckBox::indicator, QRadioButton::indicator { width: 16px; height: 16px; border: 1px solid #3a3d49; background-color: #1e2027; }
QCheckBox::indicator { border-radius: 4px; }
QRadioButton::indicator { border-radius: 8px; }
QCheckBox::indicator:hover, QRadioButton::indicator:hover { border-color: #7684f7; }
QCheckBox::indicator:checked { background-color: #7684f7; border-color: #7684f7; image: url(:/images/moderne/dark/qss-check.svg); }
QCheckBox::indicator:indeterminate { background-color: #7684f7; border-color: #7684f7; image: url(:/images/moderne/dark/qss-dash.svg); }
QRadioButton::indicator:checked { background-color: #7684f7; border-color: #7684f7; image: url(:/images/moderne/dark/qss-radio-dot.svg); }
QCheckBox::indicator:disabled, QRadioButton::indicator:disabled { border-color: #14151a; background-color: #1a1b21; }

QSlider::groove:horizontal { height: 4px; background-color: #1e2027; border-radius: 2px; }
QSlider::sub-page:horizontal { background-color: #7684f7; border-radius: 2px; }
QSlider::handle:horizontal { width: 12px; height: 12px; margin: -5px 0; border-radius: 6px; background-color: #7684f7; }
QSlider::groove:vertical { width: 4px; background-color: #1e2027; border-radius: 2px; }
QSlider::add-page:vertical { background-color: #7684f7; border-radius: 2px; }
QSlider::handle:vertical { width: 12px; height: 12px; margin: 0 -5px; border-radius: 6px; background-color: #7684f7; }

QTabWidget::pane { background-color: #1b1c22; border: 1px solid #14151a; border-radius: 4px; top: -1px; }
QTabBar { background-color: transparent; }
QTabBar::tab { background-color: transparent; color: #a3a7b8; border: 0; border-bottom: 2px solid transparent; border-top-left-radius: 5px; border-top-right-radius: 5px; padding: 8px 14px; margin-right: 2px; font-weight: 500; }
QTabBar::tab:hover { color: #e4e6ee; background-color: #3a3d49; }
QTabBar::tab:selected { background-color: #2f323c; color: #e4e6ee; border-bottom: 2px solid #7684f7; }
QTabBar::tab:disabled { color: #6b7088; }
QDockWidget QTabBar::tab:selected { border-bottom: 0; border-top: 2px solid #7684f7; }
QDockWidget QTabBar::tab { border-radius: 0; padding: 6px 14px; }

QAbstractItemView, QTreeView, QTreeWidget, QListView, QTableView, QColumnView { background-color: #1e2027; alternate-background-color: #1a1b21; color: #e4e6ee; border: 0; outline: 0; selection-background-color: #4a54a8; selection-color: #ffffff; }
QTreeView::item, QListView::item, QTableView::item { min-height: 21px; padding: 2px 4px; border: 0; border-radius: 4px; }
QTreeView::item:hover, QListView::item:hover, QTableView::item:hover { background-color: #2a2e44; }
QTreeView::item:selected, QListView::item:selected, QTableView::item:selected { background-color: #4a54a8; color: #ffffff; }
QTreeView::branch { background-color: transparent; }
QHeaderView { background-color: #25272f; border: 0; }
QHeaderView::section { background-color: #25272f; color: #a3a7b8; border: 0; border-bottom: 1px solid #14151a; padding: 5px 8px; font-weight: 500; }
QTableView QTableCornerButton::section { background-color: #25272f; border: 0; border-bottom: 1px solid #14151a; }
QListWidget { padding: 2px; }

QDockWidget { color: #e4e6ee; border: 0; titlebar-close-icon: url(:/images/moderne/dark/qss-close.svg); titlebar-normal-icon: url(:/images/moderne/dark/qss-float.svg); }
QDockWidget::title { background-color: #25272f; color: #a3a7b8; border: 0; border-bottom: 1px solid #14151a; padding: 6px 8px; text-align: left; font-weight: 600; min-height: 26px; }
QDockWidget::close-button, QDockWidget::float-button { background-color: transparent; border: 0; padding: 0; width: 16px; height: 16px; }
QDockWidget::close-button:hover, QDockWidget::float-button:hover { background-color: #3a3d49; border-radius: 4px; }
QDockWidget::close-button { image: url(:/images/moderne/dark/qss-close.svg); }
QDockWidget::float-button { image: url(:/images/moderne/dark/qss-float.svg); }
QDockWidget > QWidget { background-color: #25272f; }

QGroupBox { background-color: transparent; border: 1px solid #3a3d49; border-radius: 6px; margin-top: 10px; padding: 14px; padding-top: 18px; color: #e4e6ee; }
QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 14px; padding: 0 6px; background-color: #1b1c22; color: #a3a7b8; font-size: 10px; font-weight: 600; }
QFrame[frameShape="4"], QFrame[frameShape="5"] { color: #3a3d49; }

QScrollBar:vertical { background-color: #1e2027; width: 21px; margin: 0; border: 0; }
QScrollBar::handle:vertical { background-color: #4a4e60; border-radius: 4px; min-height: 24px; margin: 5px; }
QScrollBar::handle:vertical:hover { background-color: #5a5e70; }
QScrollBar:horizontal { background-color: #1e2027; height: 21px; margin: 0; border: 0; }
QScrollBar::handle:horizontal { background-color: #4a4e60; border-radius: 4px; min-width: 24px; margin: 5px; }
QScrollBar::handle:horizontal:hover { background-color: #5a5e70; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; border: 0; background: transparent; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
QAbstractScrollArea::corner { background-color: #1e2027; border: 0; }

QSplitter::handle { background-color: #14151a; }
QSplitter::handle:horizontal { width: 2px; }
QSplitter::handle:vertical { height: 2px; }

QStatusBar { background-color: #25272f; color: #a3a7b8; border: 0; border-top: 1px solid #14151a; min-height: 28px; }
QStatusBar::item { border: 0; }
QStatusBar QLabel { padding: 2px 12px; border-radius: 3px; margin: 0 2px; }
QStatusBar QProgressBar { margin: 0 10px; }
QProgressBar { background-color: #1e2027; color: #e4e6ee; border: 1px solid #3a3d49; border-radius: 4px; text-align: center; }
QProgressBar::chunk { background-color: #7684f7; border-radius: 4px; }

QToolTip { background-color: #2f323c; color: #e4e6ee; border: 1px solid #14151a; padding: 4px 8px; }

QLabel { background-color: transparent; }
QLabel:disabled { color: #6b7088; }
QTextEdit, QPlainTextEdit { padding: 6px; }
QScrollArea { background-color: transparent; border: 0; }

qtractorConnectForm { background-color: #25272f; }
qtractorConnectForm QSplitter::handle { background-color: #14151a; }
qtractorConnectorView { background-color: #1e2027; color: #e4e6ee; border: 0; }
QPushButton#AudioConnectPushButton, QPushButton#MidiConnectPushButton { background-color: #7684f7; color: #14151a; font-weight: 600; }
QPushButton#AudioConnectPushButton:hover, QPushButton#MidiConnectPushButton:hover { background-color: #8d99ff; }
QPushButton#AudioDisconnectPushButton, QPushButton#MidiDisconnectPushButton, QPushButton#AudioDisconnectAllPushButton, QPushButton#MidiDisconnectAllPushButton, QPushButton#AudioRefreshPushButton, QPushButton#MidiRefreshPushButton { background-color: #3a3d49; color: #e4e6ee; }

QTreeWidget#BusListView { background-color: #1e2027; border: 1px solid #3a3d49; border-radius: 4px; }
QPushButton#DeletePushButton { color: #ff6b6b; }
QPushButton#CreatePushButton { font-weight: 600; }

QTabWidget#OptionsTabWidget::pane, QTabWidget#ToolTabWidget::pane, QTabWidget#BusTabWidget::pane, QTabWidget#ConnectTabWidget::pane { background-color: #1b1c22; }
QDialogButtonBox QPushButton { min-width: 64px; }

qtractorMidiEditorForm QToolBar { min-height: 44px; }

QMainWindow#qtractorMixer { background-color: #25272f; }
"""

LIGHT_QSS = """/*
 * QTractor Moderne — Moderne Light style sheet.
 * Generated minimal theme package.
 */

QWidget { color: #1d1f27; selection-background-color: #4a54a8; selection-color: #ffffff; }
QWidget:disabled { color: #9aa0b5; }
QMainWindow, QDialog { background-color: #f6f7fa; }
QMainWindow::separator { background-color: #c9ccd6; width: 1px; height: 1px; }

QMenuBar { background-color: #eceef3; color: #1d1f27; border: 0; border-bottom: 1px solid #c9ccd6; padding: 0 14px; min-height: 30px; }
QMenuBar::item { background-color: transparent; color: #1d1f27; padding: 5px 10px; margin: 0; border-radius: 4px; }
QMenuBar::item:selected { background-color: #dfe2ea; }
QMenuBar::item:pressed { background-color: #dde0ea; }
QMenu { background-color: #dde0ea; color: #1d1f27; border: 1px solid #c9ccd6; padding: 4px; }
QMenu::item { padding: 5px 22px 5px 10px; border-radius: 4px; background-color: transparent; }
QMenu::item:selected { background-color: #7684f7; color: #ffffff; }
QMenu::item:disabled { color: #9aa0b5; }
QMenu::separator { height: 1px; background-color: #d3d6e0; margin: 4px 10px; }
QMenu::indicator { width: 16px; height: 16px; }

QToolBar { background-color: #eceef3; color: #1d1f27; border: 0; border-bottom: 1px solid #c9ccd6; spacing: 2px; padding: 0 8px; min-height: 46px; }
QToolBar::separator { background-color: #d3d6e0; width: 1px; margin: 5px 4px; }
QToolBar QToolButton { background-color: transparent; color: #3a3e4d; border: 0; border-radius: 5px; padding: 0; margin: 0; min-width: 34px; min-height: 34px; }
QToolBar QToolButton:hover { background-color: #dfe2ea; }
QToolBar QToolButton:pressed, QToolBar QToolButton:checked { background-color: #d8dcf8; color: #1d1f27; }
QToolBar QToolButton:disabled { color: #9aa0b5; }
QToolBar QToolButton::menu-indicator { image: none; width: 0; }
QToolBar QToolButton#transportPlayButton { background-color: #7684f7; border-radius: 5px; }
QToolBar QToolButton#transportPlayButton:hover { background-color: #6472f0; }
QToolBar QToolButton#transportPlayButton:pressed { background-color: #7684f7; }

QToolBar QComboBox { background-color: #ffffff; color: #1d1f27; border: 1px solid #d3d6e0; border-radius: 5px; padding: 0 8px; min-height: 28px; }
QToolBar#timeToolbar { padding: 0 8px; }
QToolBar#timeToolbar QAbstractSpinBox { background-color: #111217; color: #7be0a8; border: 1px solid #c9ccd6; border-radius: 5px; padding: 5px 12px; font-family: "monospace"; font-size: 19px; font-weight: 500; selection-background-color: #7be0a8; selection-color: #111217; }
QToolBar#timeToolbar QAbstractSpinBox::up-button, QToolBar#timeToolbar QAbstractSpinBox::down-button { width: 0; border: 0; background: transparent; }

QPushButton { background-color: #dfe2ea; color: #1d1f27; border: 1px solid transparent; border-radius: 5px; padding: 4px 14px; min-height: 28px; font-weight: 500; }
QPushButton:hover { background-color: #d3d6e0; }
QPushButton:pressed { background-color: #c9ccd6; }
QPushButton:default { background-color: #7684f7; color: #ffffff; font-weight: 600; }
QPushButton:default:hover { background-color: #6472f0; }
QPushButton:disabled { color: #9aa0b5; }
QPushButton:flat { background-color: transparent; }
QPushButton::menu-indicator { subcontrol-origin: padding; subcontrol-position: right center; right: 4px; }

QToolButton { background-color: transparent; color: #3a3e4d; border: 1px solid transparent; border-radius: 5px; padding: 3px; }
QToolButton:hover { background-color: #dfe2ea; }
QToolButton:pressed, QToolButton:checked { background-color: #d8dcf8; color: #1d1f27; }
QToolButton:disabled { color: #9aa0b5; }
QToolButton::menu-indicator { image: none; }

QLineEdit, QTextEdit, QPlainTextEdit, QTextBrowser, QSpinBox, QDoubleSpinBox, QComboBox { background-color: #ffffff; color: #1d1f27; border: 1px solid #d3d6e0; border-radius: 5px; selection-background-color: #4a54a8; selection-color: #ffffff; }
QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox { min-height: 28px; padding: 0 10px; }
QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus, QComboBox:on { border-color: #7684f7; }
QLineEdit:disabled, QTextEdit:disabled, QPlainTextEdit:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled, QComboBox:disabled { color: #9aa0b5; background-color: #fbfbfd; }
QComboBox { padding-right: 22px; }
QComboBox::drop-down { border: 0; background: transparent; width: 22px; subcontrol-origin: padding; subcontrol-position: top right; }
QComboBox::down-arrow { image: url(:/images/moderne/light/qss-chevron-down.svg); width: 12px; height: 12px; }
QComboBox QAbstractItemView { background-color: #dde0ea; color: #1d1f27; border: 1px solid #c9ccd6; selection-background-color: #4a54a8; selection-color: #ffffff; outline: 0; }
QSpinBox::up-button, QDoubleSpinBox::up-button { subcontrol-origin: border; subcontrol-position: top right; width: 16px; border: 0; background: transparent; }
QSpinBox::down-button, QDoubleSpinBox::down-button { subcontrol-origin: border; subcontrol-position: bottom right; width: 16px; border: 0; background: transparent; }
QSpinBox::up-arrow, QDoubleSpinBox::up-arrow { image: url(:/images/moderne/light/qss-chevron-up.svg); width: 10px; height: 10px; }
QSpinBox::down-arrow, QDoubleSpinBox::down-arrow { image: url(:/images/moderne/light/qss-chevron-down.svg); width: 10px; height: 10px; }

QCheckBox, QRadioButton { spacing: 8px; color: #1d1f27; background-color: transparent; }
QCheckBox::indicator, QRadioButton::indicator { width: 16px; height: 16px; border: 1px solid #d3d6e0; background-color: #ffffff; }
QCheckBox::indicator { border-radius: 4px; }
QRadioButton::indicator { border-radius: 8px; }
QCheckBox::indicator:hover, QRadioButton::indicator:hover { border-color: #7684f7; }
QCheckBox::indicator:checked { background-color: #7684f7; border-color: #7684f7; image: url(:/images/moderne/light/qss-check.svg); }
QCheckBox::indeterminate { background-color: #7684f7; border-color: #7684f7; image: url(:/images/moderne/light/qss-dash.svg); }
QRadioButton::indicator:checked { background-color: #7684f7; border-color: #7684f7; image: url(:/images/moderne/light/qss-radio-dot.svg); }
QCheckBox::indicator:disabled, QRadioButton::indicator:disabled { border-color: #c9ccd6; background-color: #fbfbfd; }

QSlider::groove:horizontal { height: 4px; background-color: #ffffff; border-radius: 2px; }
QSlider::sub-page:horizontal { background-color: #7684f7; border-radius: 2px; }
QSlider::handle:horizontal { width: 12px; height: 12px; margin: -5px 0; border-radius: 6px; background-color: #7684f7; }
QSlider::groove:vertical { width: 4px; background-color: #ffffff; border-radius: 2px; }
QSlider::add-page:vertical { background-color: #7684f7; border-radius: 2px; }
QSlider::handle:vertical { width: 12px; height: 12px; margin: 0 -5px; border-radius: 6px; background-color: #7684f7; }

QTabWidget::pane { background-color: #f6f7fa; border: 1px solid #c9ccd6; border-radius: 4px; top: -1px; }
QTabBar { background-color: transparent; }
QTabBar::tab { background-color: transparent; color: #5b6074; border: 0; border-bottom: 2px solid transparent; border-top-left-radius: 5px; border-top-right-radius: 5px; padding: 8px 14px; margin-right: 2px; font-weight: 500; }
QTabBar::tab:hover { color: #1d1f27; background-color: #dfe2ea; }
QTabBar::tab:selected { background-color: #dde0ea; color: #1d1f27; border-bottom: 2px solid #7684f7; }
QTabBar::tab:disabled { color: #9aa0b5; }
QDockWidget QTabBar::tab:selected { border-bottom: 0; border-top: 2px solid #7684f7; }
QDockWidget QTabBar::tab { border-radius: 0; padding: 6px 14px; }

QAbstractItemView, QTreeView, QTreeWidget, QListView, QTableView, QColumnView { background-color: #ffffff; alternate-background-color: #fbfbfd; color: #1d1f27; border: 0; outline: 0; selection-background-color: #4a54a8; selection-color: #ffffff; }
QTreeView::item, QListView::item, QTableView::item { min-height: 21px; padding: 2px 4px; border: 0; border-radius: 4px; }
QTreeView::item:hover, QListView::item:hover, QTableView::item:hover { background-color: #eceefe; }
QTreeView::item:selected, QListView::item:selected, QTableView::item:selected { background-color: #4a54a8; color: #ffffff; }
QTreeView::branch { background-color: transparent; }
QHeaderView { background-color: #eceef3; border: 0; }
QHeaderView::section { background-color: #eceef3; color: #5b6074; border: 0; border-bottom: 1px solid #c9ccd6; padding: 5px 8px; font-weight: 500; }
QTableView QTableCornerButton::section { background-color: #eceef3; border: 0; border-bottom: 1px solid #c9ccd6; }
QListWidget { padding: 2px; }

QDockWidget { color: #1d1f27; border: 0; titlebar-close-icon: url(:/images/moderne/light/qss-close.svg); titlebar-normal-icon: url(:/images/moderne/light/qss-float.svg); }
QDockWidget::title { background-color: #eceef3; color: #5b6074; border: 0; border-bottom: 1px solid #c9ccd6; padding: 6px 8px; text-align: left; font-weight: 600; min-height: 26px; }
QDockWidget::close-button, QDockWidget::float-button { background-color: transparent; border: 0; padding: 0; width: 16px; height: 16px; }
QDockWidget::close-button:hover, QDockWidget::float-button:hover { background-color: #dfe2ea; border-radius: 4px; }
QDockWidget::close-button { image: url(:/images/moderne/light/qss-close.svg); }
QDockWidget::float-button { image: url(:/images/moderne/light/qss-float.svg); }
QDockWidget > QWidget { background-color: #eceef3; }

QGroupBox { background-color: transparent; border: 1px solid #d3d6e0; border-radius: 6px; margin-top: 10px; padding: 14px; padding-top: 18px; color: #1d1f27; }
QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 14px; padding: 0 6px; background-color: #f6f7fa; color: #5b6074; font-size: 10px; font-weight: 600; }
QFrame[frameShape="4"], QFrame[frameShape="5"] { color: #d3d6e0; }

QScrollBar:vertical { background-color: #f6f7fa; width: 21px; margin: 0; border: 0; }
QScrollBar::handle:vertical { background-color: #b9bdcc; border-radius: 4px; min-height: 24px; margin: 5px; }
QScrollBar::handle:vertical:hover { background-color: #9aa0b5; }
QScrollBar:horizontal { background-color: #f6f7fa; height: 21px; margin: 0; border: 0; }
QScrollBar::handle:horizontal { background-color: #b9bdcc; border-radius: 4px; min-width: 24px; margin: 5px; }
QScrollBar::handle:horizontal:hover { background-color: #9aa0b5; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; border: 0; background: transparent; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
QAbstractScrollArea::corner { background-color: #f6f7fa; border: 0; }

QSplitter::handle { background-color: #d3d6e0; }
QSplitter::handle:horizontal { width: 2px; }
QSplitter::handle:vertical { height: 2px; }

QStatusBar { background-color: #eceef3; color: #5b6074; border: 0; border-top: 1px solid #c9ccd6; min-height: 28px; }
QStatusBar::item { border: 0; }
QStatusBar QLabel { padding: 2px 12px; border-radius: 3px; margin: 0 2px; }
QStatusBar QProgressBar { margin: 0 10px; }
QProgressBar { background-color: #ffffff; color: #1d1f27; border: 1px solid #d3d6e0; border-radius: 4px; text-align: center; }
QProgressBar::chunk { background-color: #7684f7; border-radius: 4px; }

QToolTip { background-color: #dde0ea; color: #1d1f27; border: 1px solid #c9ccd6; padding: 4px 8px; }

QLabel { background-color: transparent; }
QLabel:disabled { color: #9aa0b5; }
QTextEdit, QPlainTextEdit { padding: 6px; }
QScrollArea { background-color: transparent; border: 0; }

qtractorConnectForm { background-color: #eceef3; }
qtractorConnectForm QSplitter::handle { background-color: #c9ccd6; }
qtractorConnectorView { background-color: #ffffff; color: #1d1f27; border: 0; }
QPushButton#AudioConnectPushButton, QPushButton#MidiConnectPushButton { background-color: #7684f7; color: #ffffff; font-weight: 600; }
QPushButton#AudioConnectPushButton:hover, QPushButton#MidiConnectPushButton:hover { background-color: #6472f0; }
QPushButton#AudioDisconnectPushButton, QPushButton#MidiDisconnectPushButton, QPushButton#AudioDisconnectAllPushButton, QPushButton#MidiDisconnectAllPushButton, QPushButton#AudioRefreshPushButton, QPushButton#MidiRefreshPushButton { background-color: #dfe2ea; color: #1d1f27; }

QTreeWidget#BusListView { background-color: #ffffff; border: 1px solid #d3d6e0; border-radius: 4px; }
QPushButton#DeletePushButton { color: #d64545; }
QPushButton#CreatePushButton { font-weight: 600; }

QTabWidget#OptionsTabWidget::pane, QTabWidget#ToolTabWidget::pane, QTabWidget#BusTabWidget::pane, QTabWidget#ConnectTabWidget::pane { background-color: #f6f7fa; }
QDialogButtonBox QPushButton { min-width: 64px; }

qtractorMidiEditorForm QToolBar { min-height: 44px; }

QMainWindow#qtractorMixer { background-color: #eceef3; }
"""

def main():
    root = Path("/Users/subhankardas/Downloads/QTractor Moderne/qtractor")
    
    # Create directories
    (root / "src" / "images" / "moderne" / "dark").mkdir(parents=True, exist_ok=True)
    (root / "src" / "images" / "moderne" / "light").mkdir(parents=True, exist_ok=True)
    (root / "src" / "palette").mkdir(parents=True, exist_ok=True)
    (root / "src" / "themes").mkdir(parents=True, exist_ok=True)
    
    # Generate icons
    all_icons = {**ICONS, **QSS_ASSETS}
    for name, (glyph, tone) in all_icons.items():
        dark_svg = build_svg(DARK_TONES, tone, glyph)
        light_svg = build_svg(LIGHT_TONES, tone, glyph)
        (root / "src" / "images" / "moderne" / "dark" / f"{name}.svg").write_text(dark_svg)
        (root / "src" / "images" / "moderne" / "light" / f"{name}.svg").write_text(light_svg)
    
    # Generate palette confs
    (root / "src" / "palette" / "Moderne Dark.conf").write_text(build_palette_conf(DARK, "Moderne Dark"))
    (root / "src" / "palette" / "Moderne Light.conf").write_text(build_palette_conf(LIGHT, "Moderne Light"))
    
    # Generate QSS
    (root / "src" / "themes" / "modern-dark.qss").write_text(DARK_QSS)
    (root / "src" / "themes" / "modern-light.qss").write_text(LIGHT_QSS)
    
    print("Generated minimal theme package:")
    print(f"  Icons: {len(all_icons)} x 2 schemes = {len(all_icons)*2} SVG files")
    print(f"  Palettes: 2 conf files")
    print(f"  QSS: 2 theme files")

if __name__ == "__main__":
    main()