// qtractorPluginTags.cpp
//
/****************************************************************************
   Copyright (C) 2005-2026, rncbc aka Rui Nuno Capela. All rights reserved.

   This program is free software; you can redistribute it and/or
   modify it under the terms of the GNU General Public License
   as published by the Free Software Foundation; either version 2
   of the License, or (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License along
   with this program; if not, write to the Free Software Foundation, Inc.,
   51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.

*****************************************************************************/

#include "qtractorPluginTags.h"

#include <QStringList>
#include <QList>
#include <QHash>
#include <QPair>
#include <QRegularExpression>


//----------------------------------------------------------------------------
// Internal helpers & rules.

static void qtractor_add_unique_tag ( QStringList& tags, const QString& sTag )
{
	if (!tags.contains(sTag))
		tags.append(sTag);
}


static void qtractor_prepend_unique_tag ( QStringList& tags, const QString& sTag )
{
	if (!tags.contains(sTag))
		tags.prepend(sTag);
}


static void qtractor_apply_tag_rules (
	QStringList& tags, const QString& sLowerName,
	const QList<QPair<QString, QString>>& rules )
{
	for (const auto& rule : rules) {
		if (!tags.contains(rule.second) && sLowerName.contains(rule.first))
			tags.append(rule.second);
	}
}


// --- PHASE A: Sanitize original tag list ---
static bool qtractor_sanitize_raw_tags (
	QStringList& cleanTags, const QString& sRawTags )
{
	static const QHash<QString, QString> aliasMap = {
		{ "note-effect", "midi" },
		{ "tools",       "vst3-tools" },
		{ "equaliser",    "eq" },
		{ "equalizer",    "eq" },
		{ "eq",           "eq" },
		{ "paraeq",       "eq" },
		{ "multieq",      "eq" },
		{ "audio-effect", "fx" },
		{ "effect",       "fx" },
		{ "fx",           "fx" },
		{ "synthesizer",  "synth" },
		{ "synth",        "synth" },
		{ "drum-machine", "drum" },
		{ "analyzer",     "analyser" },
		{ "amplifier",    "amp" }
	};

	const QStringList rawList = sRawTags.toLower().split(',', Qt::SkipEmptyParts);
	for (const QString& sRaw : rawList) {
		QString sTag = sRaw.trimmed();
		if (sTag.isEmpty())
			continue;

		sTag = aliasMap.value(sTag, sTag);
		qtractor_add_unique_tag(cleanTags, sTag);
	}

	// Detect if already marked at factory as a pure effect/utility/analyser
	return !cleanTags.contains("instrument")
		&& (cleanTags.contains("fx")
			|| cleanTags.contains("utility")
			|| cleanTags.contains("analyser"));
}


// --- PHASE B1: Infer tags from plug-in name ---
static void qtractor_infer_name_tags (
	QStringList& cleanTags, const QString& sLowerName )
{
	static const QList<QPair<QString, QString>> nameRules = {
		// Synthesis (keywords and notable FOSS / Linux freeware synths)
		{ "synth",        "synth" },
		{ "padthv1",      "synth" },
		{ "synthv1",      "synth" },
		{ "zynadd",       "synth" },
		{ "yoshimi",      "synth" },
		{ "surge xt",     "synth" },
		{ "vital",        "synth" },
		{ "dexed",        "synth" },
		{ "helm",         "synth" },
		{ "odin",         "synth" },
		{ "obxd",         "synth" },
		{ "ob-xd",        "synth" },
		{ "organ",        "synth" },
		{ "hammond",      "synth" },
		{ "setbfree",     "synth" },
		{ "wavetable",    "synth" },
		{ "modular",      "synth" },
		{ "vcv",          "synth" },
		{ "cardinal",     "synth" },
		{ "tal-noise",    "synth" },
		{ "tal-u-no",     "synth" },
		{ "tyrell",       "synth" },
		{ "zebralette",   "synth" },
		{ "podolski",     "synth" },
		{ "triplecheese", "synth" },
		{ "303",          "synth" },

		// FM synthesis / Yamaha chips (OPL, OPN, OPM, OXE)
		{ "oxe",          "synth" },
		{ "adlplug",      "synth" },
		{ "opnplug",      "synth" },
		{ "juceopl",      "synth" },
		{ "ym2612",       "synth" },
		{ "vopm",         "synth" },
		{ "fsvr",         "synth" },

		// Samplers, SoundFonts and drum machines
		{ "sampl",        "sampler" },
		{ "samplv1",      "sampler" },
		{ "drumkv1",      "sampler" },
		{ "loopino",      "sampler" },
		{ "ninjas",       "sampler" },
		{ "fabla",        "sampler" },
		{ "drumlabooh",   "sampler" },
		{ "decent",       "sampler" },
		{ "sf2",          "sf2" },
		{ "soundfont",    "sf2" },
		{ "fluidsynth",   "sf2" },
		{ "sfz",          "sfz" },
		{ "sfizz",        "sfz" },
		{ "liquidsfz",    "sfz" },
		{ "drum",         "drum" },
		{ "lsp sampler",  "drum" },
		{ "lsp multi-sampler",  "drum" },
		{ "fabla",        "drum" },
		{ "drumlabooh",   "drum" },
		{ "geonkick",     "drum" },
		{ "avl",          "drum" },
		{ "hydrogen",     "drum" },
		{ "percuss",      "drum" },
		{ "808",          "drum" },
		{ "909",          "drum" },

		// Pianos and keyboards
		{ "piano",        "piano" },
		{ "rhodes",       "piano" },
		{ "wurl",         "piano" },
		{ "clavi",        "piano" },

		// Dynamics, filtering and EQ
		{ "equal",        "eq" },
		{ " eq",          "eq" },
		{ "eq ",          "eq" },
		{ "-eq",          "eq" },
		{ "(eq)",         "eq" },
		{ "filter",       "filter" },
		{ "compressor",   "compressor" },
		{ "limit",        "limiter" },
		{ "gate",         "gate" },
		{ "sidechain",    "sidechain" },
		{ "side-chain",   "sidechain" },
		{ "side chain",   "sidechain" },
		{ "(sc)",         "sidechain" },

		// Time-based and modulation
		{ "reverb",       "reverb" },
		{ "delay",        "delay" },
		{ "distort",      "distortion" },
		{ "saturat",      "saturator" },
		{ "chorus",       "chorus" },
		{ "phaser",       "phaser" },
		{ "flanger",      "flanger" },

		// Guitar, amps and cabinets
		{ "guitar",       "guitar" },
		{ "guitarix",     "guitar" },
		{ "gx",           "guitar" },
		{ "pedal",        "guitar" },
		{ "stomp",        "guitar" },
		{ "overdrive",    "guitar" },
		{ "fuzz",         "guitar" },
		{ "wah",          "guitar" },
		{ "byod",         "guitar" },
		{ "byod",         "distortion" },
		{ "swanky",       "guitar" },
		{ "swanky",       "amp" },
		{ "preamp",       "amp" },
		{ "amplifier",    "amp" },
		{ " amp",         "amp" },
		{ "amp ",         "amp" },
		{ "cabinet",      "cab" },
		{ "cabsim",       "cab" },

		// Rack, modular and patchbay
		{ "rack",         "rack" },
		{ "carla",        "rack" },
		{ "ingen",        "rack" },
		{ "kushview",     "rack" },
		{ "modular",      "rack" },
		{ "patchbay",     "patchbay" },
		{ "patch-bay",    "patchbay" },
		{ "router",       "patchbay" },
		{ "mixer",        "patchbay" },

		// Advanced stereo imaging
		{ "midside",      "mid-side" },
		{ "mid-side",     "mid-side" },
		{ "mid/side",     "mid-side" },
		{ "m/s",          "mid-side" },
		{ "leftright",    "left-right" },
		{ "left-right",   "left-right" },
		{ "left/right",   "left-right" },
		{ "l/r",          "left-right" },

		// Analysers and metering
		{ "meter",        "analyser" },
		{ "analyser",     "analyser" },
		{ "analyzer",     "analyser" },
		{ "scope",        "analyser" },
		{ "spectrum",     "analyser" },
		{ "goniometer",   "analyser" },
		{ "tuner",        "analyser" }
	};

	qtractor_apply_tag_rules(cleanTags, sLowerName, nameRules);

	if (sLowerName.endsWith("eq"))
		qtractor_add_unique_tag(cleanTags, "eq");

	if (sLowerName.endsWith("amp"))
		qtractor_add_unique_tag(cleanTags, "amp");

	// Match standalone "comp" word (avoids false positives like "Compensator")
	static const QRegularExpression rxComp(QStringLiteral("\\bcomp\\b"));
	if (!cleanTags.contains("compressor") && rxComp.match(sLowerName).hasMatch())
		cleanTags.append("compressor");

	// Match standalone "ep" word for Electric Piano (avoids "Step", "Sweep", "Deep")
	static const QRegularExpression rxEp(QStringLiteral("\\bep\\b"));
	if (!cleanTags.contains("piano") && rxEp.match(sLowerName).hasMatch())
		cleanTags.append("piano");
}
// --- PHASE B2: Hierarchy, conflicts and disambiguation ---
static void qtractor_resolve_tag_hierarchy (
	QStringList& cleanTags, const QString& sLowerName,
	bool bNativeNonInstrument )
{
	// Avoid false instruments by name if already marked as effect/utility/analyser
	if (bNativeNonInstrument) {
		static const QStringList instrumentSubtags = {
			"sf2", "sfz", "sampler", "drum", "synth", "piano"
		};
		for (const QString& sTag : instrumentSubtags)
			cleanTags.removeAll(sTag);
	}
	else {
		// Instrument hierarchy: sf2/sfz -> sampler; (synth/sampler/drum/piano) -> instrument
		if (cleanTags.contains("sf2") || cleanTags.contains("sfz"))
			qtractor_add_unique_tag(cleanTags, "sampler");

		// Samplers are distinct from pure synthesizers
		if (cleanTags.contains("sampler"))
			cleanTags.removeAll("synth");

		if (cleanTags.contains("synth") || cleanTags.contains("sampler")
			|| cleanTags.contains("drum") || cleanTags.contains("piano"))
		{
			qtractor_prepend_unique_tag(cleanTags, "instrument");
		}
	}

	// Disambiguate EQ vs Filter based on explicit plug-in name
	if (sLowerName.contains("filter")) {
		qtractor_add_unique_tag(cleanTags, "filter");
		cleanTags.removeAll("eq");
	}
	else if (cleanTags.contains("eq")) {
		cleanTags.removeAll("filter");
	}

	// Latency/Delay compensators belong to utility, not creative delay or compressor
	if (sLowerName.contains("compensat")) {
		cleanTags.removeAll("delay");
		cleanTags.removeAll("compressor");
		qtractor_prepend_unique_tag(cleanTags, "utility");
	}

	// An analyser is a type of utility
	if (cleanTags.contains("analyser"))
		qtractor_prepend_unique_tag(cleanTags, "utility");

	// Spatial plug-ins are utilities for Qtractor's search taxonomy
	if (cleanTags.contains("spatial"))
		qtractor_prepend_unique_tag(cleanTags, "utility");

	// Carla rack/patchbay host plugins belong to utility rather than fx
	if (sLowerName.contains("carla-"))
		qtractor_prepend_unique_tag(cleanTags, "utility");


	// Add 'melodic' only if it is an actual melodic instrument (not an effect)
	if (cleanTags.contains("instrument")
		&& (cleanTags.contains("synth") || cleanTags.contains("sampler")
			|| cleanTags.contains("piano"))
		&& !cleanTags.contains("drum"))
	{
		qtractor_add_unique_tag(cleanTags, "melodic");
	}
}


// --- PHASE C1: MIDI-exclusive inference rules ---
static void qtractor_infer_midi_tags (
	QStringList& cleanTags, const QString& sName, const QString& sLowerName )
{
	// Fix false positives from audio rules (zero audio outputs != audio instrument/guitar/analyser)
	cleanTags.removeAll("instrument");
	cleanTags.removeAll("guitar");
	cleanTags.removeAll("analyser");

	static const QList<QPair<QString, QString>> midiNameRules = {
		// Filters & Blockers
		{ "blocker",   "filter" },
		{ "remove",    "filter" },
		{ "choke",     "filter" },
		{ "sieve",     "filter" },
		{ "mute",      "filter" },
		{ "kill",      "filter" },
		{ "suppress",  "filter" },
		{ "strip",     "filter" },

		// Routing, Mapping & Merging
		{ "map",       "router" },
		{ "split",     "router" },
		{ "merge",     "router" },
		{ "to cc",     "router" },
		{ "to note",   "router" },
		{ "to pc",     "router" },
		{ "convert",   "router" },
		{ "toggle",    "router" },
		{ "thru",      "router" },
		{ "channel",   "router" },

		// Harmony, Scales & Chords
		{ "scale",     "harmony" },
		{ "chord",     "harmony" },
		{ "harmoniz",  "harmony" },
		{ "voicing",   "harmony" },

		// Arpeggiators & Strummers (explicit strum; "arp" handled safely below)
		{ "strum",     "arp" },
		{ "rasgue",    "arp" },

		// Pitch & Transposition
		{ "transpose", "pitch" },
		{ "octave",    "pitch" },
		{ "shift",     "pitch" },
		{ "detune",    "pitch" },

		// Dynamics & Articulation
		{ "velocity",  "velocity" },
		{ "legato",    "legato" },
		{ "pedal",     "pedal" },
		{ "sostenuto", "pedal" },
		{ "sustain",   "pedal" },

		// Timing & Sequencers
		{ "seq",       "sequencer" },
		{ "step",      "sequencer" },
		{ "pattern",   "sequencer" },
		{ "euclid",    "sequencer" },
		{ "looper",    "sequencer" },
		{ "phrase",    "sequencer" },
		{ "riff",      "sequencer" },
		{ "melod",     "sequencer" },
		{ "generat",   "sequencer" },
		{ "beat",      "sequencer" },
		{ "drum",      "sequencer" },
		{ "drum",      "drum" },
		{ "beat",      "drum" },
		{ "echo",      "delay" },
		{ "delay",     "delay" },
		{ "quantiz",   "quantize" },
		{ "humaniz",   "quantize" },
		{ "swing",     "quantize" },
		{ "groove",    "quantize" },
		{ "clock",     "sync" },
		{ "sync",      "sync" },

		// Modulation & CC Generators
		{ "lfo",       "modulator" },
		{ "random",    "modulator" },

		// Monitoring & Diagnostics
		{ "monitor",   "monitor" },
		{ "meter",     "monitor" }
	};

	qtractor_apply_tag_rules(cleanTags, sLowerName, midiNameRules);

	// Safe "arp" match: catches Arp, Arpeggiator, QMidiArp, BlueARP; skips Sharp & Warp
	static const QRegularExpression rxArp(QStringLiteral("(?:^|[^a-z])arp"));
	if (sName.contains(QStringLiteral("Arp")) || rxArp.match(sLowerName).hasMatch()) {
		qtractor_add_unique_tag(cleanTags, "arp");
		qtractor_add_unique_tag(cleanTags, "sequencer");
	}
}
// --- PHASE C2: Append channel configuration tags ---
static void qtractor_apply_channel_tags (
	QStringList& cleanTags, const QString& sLowerName, int iAudioOuts )
{
	if (iAudioOuts == 0) {
		const bool bAudioUtility = !sLowerName.contains("midi")
			&& (cleanTags.contains("analyser") || sLowerName.contains("compensat"));

		if (!bAudioUtility)
			qtractor_add_unique_tag(cleanTags, "midi");
	}
	else {
		cleanTags.removeAll("mono");
		cleanTags.removeAll("stereo");
		cleanTags.removeAll("multichannel");

		if (iAudioOuts == 1) {
			cleanTags.append("mono");
		}
		else if (iAudioOuts == 2) {
			if (!cleanTags.contains("mid-side")
				&& !cleanTags.contains("left-right"))
			{
				cleanTags.append("stereo");
			}
		}
		else {
			cleanTags.append("multichannel");
		}
	}
}


// --- PHASE D: Single mutually-exclusive parent category at the start ---
static void qtractor_finalize_parent_tag (
	QStringList& cleanTags, const QString& sName, const QString& sLowerName )
{
	// Resolve ambiguous VST3 "tools" category before choosing parent
	if (cleanTags.removeAll("vst3-tools") > 0 && !cleanTags.contains("midi")) {
		if (sLowerName.startsWith("midi") || sLowerName.contains("to midi")
			|| sLowerName.contains("arpegg") || sLowerName.contains("chord")
			|| sLowerName.contains("scale") || sLowerName.contains("strum")
			|| sLowerName.contains("euclid") || sLowerName.contains("humaniz")
			|| sLowerName.contains("note echo") || sLowerName.contains("riff")
			|| sLowerName.contains("beat gen") || sLowerName.contains("trigger"))
		{
			qtractor_add_unique_tag(cleanTags, "midi");
		}
		else {
			qtractor_add_unique_tag(cleanTags, "utility");
		}
	}

	static const QStringList parentPriority = {
		"instrument",
		"midi",
		"utility",
		"fx"
	};

	QString sChosenParent = "fx";
	for (const QString& sParent : parentPriority) {
		if (cleanTags.contains(sParent)) {
			sChosenParent = sParent;
			break;
		}
	}

	for (const QString& sParent : parentPriority)
		cleanTags.removeAll(sParent);

	// Enrich MIDI plug-ins and strip any dummy audio channel tags
	if (sChosenParent == "midi") {
		qtractor_infer_midi_tags(cleanTags, sName, sLowerName);
		cleanTags.removeAll("mono");
		cleanTags.removeAll("stereo");
		cleanTags.removeAll("multichannel");
		cleanTags.removeAll("mid-side");
		cleanTags.removeAll("left-right");
	}

	cleanTags.prepend(sChosenParent);
}


//----------------------------------------------------------------------------
// qtractor_sanitize_tags -- Unified plug-in tags sanitizer & enricher.

QString qtractor_sanitize_tags (
	const QString& sRawTags, const QString& sName, int iAudioOuts )
{
	QStringList cleanTags;
	const QString sLowerName = sName.toLower();

	const bool bNativeNonInstrument
		= qtractor_sanitize_raw_tags(cleanTags, sRawTags);

	qtractor_infer_name_tags(cleanTags, sLowerName);
	qtractor_resolve_tag_hierarchy(cleanTags, sLowerName, bNativeNonInstrument);
	qtractor_apply_channel_tags(cleanTags, sLowerName, iAudioOuts);
	qtractor_finalize_parent_tag(cleanTags, sName, sLowerName);

	return cleanTags.join(", ");
}

// end of qtractorPluginTags.cpp
