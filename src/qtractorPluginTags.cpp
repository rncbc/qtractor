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
#include <QPair>
#include <QRegularExpression>


//----------------------------------------------------------------------------
// qtractor_sanitize_tags -- Unified plug-in tags sanitizer & enricher.

//----------------------------------------------------------------------------
// qtractor_sanitize_tags -- Unified plug-in tags sanitizer & enricher.

QString qtractor_sanitize_tags (
	const QString& sRawTags, const QString& sName, int iAudioOuts )
{
	QStringList cleanTags;

	// --- PHASE A: Sanitize original tag list ---
	const QStringList rawList = sRawTags.toLower().split(',', Qt::SkipEmptyParts);
	for (const QString& raw : rawList) {
		QString t = raw.trimmed();
		if (t.isEmpty())
			continue;

		// Concept unification
		if (t == "equaliser" || t == "equalizer" || t == "eq"
			|| t == "paraeq" || t == "multieq")
			t = "eq";
		else if (t == "audio-effect" || t == "effect" || t == "fx")
			t = "fx";
		else if (t == "synthesizer" || t == "synth")
			t = "synth";
		else if (t == "drum-machine")
			t = "drum";
		else if (t == "analyzer")
			t = "analyser";
		else if (t == "amplifier")
			t = "amp";

		if (!cleanTags.contains(t))
			cleanTags.append(t);
	}

	// Detect if already marked at factory as a pure effect/utility/analyser
	const bool bNativeNonInstrument = !cleanTags.contains("instrument")
		&& (cleanTags.contains("fx")
			|| cleanTags.contains("utility")
			|| cleanTags.contains("analyser"));

	// --- PHASE B: Infer tags from plug-in name ---
	const QString sLowerName = sName.toLower();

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
		{ "ep ",          "piano" },
		{ " ep",          "piano" },
		{ "ep-",          "piano" },
		{ "-ep",          "piano" },
		{ "(ep)",         "piano" },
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
		{ "matrix",       "patchbay" },
		{ "router",       "patchbay" },
		{ "splitter",     "patchbay" },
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

	for (const auto& rule : nameRules) {
		if (!cleanTags.contains(rule.second) && sLowerName.contains(rule.first))
			cleanTags.append(rule.second);
	}

	if (!cleanTags.contains("eq") && sLowerName.endsWith("eq"))
		cleanTags.append("eq");

	if (!cleanTags.contains("amp") && sLowerName.endsWith("amp"))
		cleanTags.append("amp");

	// Match standalone "comp" word (avoids false positives like "Compensator")
	static const QRegularExpression rxComp(QStringLiteral("\\bcomp\\b"));
	if (!cleanTags.contains("compressor") && rxComp.match(sLowerName).hasMatch())
		cleanTags.append("compressor");

	// Avoid false instruments by name if already marked as effect/utility/analyser
	if (bNativeNonInstrument) {
		cleanTags.removeAll("sf2");
		cleanTags.removeAll("sfz");
		cleanTags.removeAll("sampler");
		cleanTags.removeAll("drum");
		cleanTags.removeAll("synth");
		cleanTags.removeAll("piano");
	}
	else {
		// Instrument hierarchy: sf2/sfz -> sampler; (synth/sampler/drum/piano) -> instrument
		if ((cleanTags.contains("sf2") || cleanTags.contains("sfz"))
			&& !cleanTags.contains("sampler"))
		{
			cleanTags.append("sampler");
		}

		// Samplers are distinct from pure synthesizers
		if (cleanTags.contains("sampler"))
			cleanTags.removeAll("synth");

		if ((cleanTags.contains("synth") || cleanTags.contains("sampler")
			|| cleanTags.contains("drum") || cleanTags.contains("piano"))
			&& !cleanTags.contains("instrument"))
		{
			cleanTags.prepend("instrument");
		}
	}

	// Disambiguate EQ vs Filter based on explicit plug-in name
	if (sLowerName.contains("filter")) {
		if (!cleanTags.contains("filter"))
			cleanTags.append("filter");
		cleanTags.removeAll("eq");
	}
	else if (cleanTags.contains("eq")) {
		cleanTags.removeAll("filter");
	}

	// Latency/Delay compensators belong to utility, not creative delay or compressor
	if (sLowerName.contains("compensat")) {
		cleanTags.removeAll("delay");
		cleanTags.removeAll("compressor");
		if (!cleanTags.contains("utility"))
			cleanTags.prepend("utility");
	}

	// An analyser is a type of utility
	if (cleanTags.contains("analyser") && !cleanTags.contains("utility"))
		cleanTags.prepend("utility");

	// Add 'melodic' if it is a synth/sampler/piano and not a drum machine
	if ((cleanTags.contains("synth") || cleanTags.contains("sampler") || cleanTags.contains("piano"))
		&& !cleanTags.contains("drum")
		&& !cleanTags.contains("melodic"))
	{
		cleanTags.append("melodic");
	}

	// --- PHASE C: Append channel configuration tags (always at the end) ---
	if (iAudioOuts == 0) {
		if (!cleanTags.contains("midi")
			&& !cleanTags.contains("analyser")
			&& !cleanTags.contains("utility"))
			cleanTags.append("midi");
	}
	else {
		cleanTags.removeAll("mono");
		cleanTags.removeAll("stereo");
		cleanTags.removeAll("multichannel");

		if (iAudioOuts == 1)
			cleanTags.append("mono");
		else if (iAudioOuts == 2) {
			if (!cleanTags.contains("mid-side") && !cleanTags.contains("left-right"))
				cleanTags.append("stereo");
		}
		else
			cleanTags.append("multichannel");
	}

	// --- PHASE D: Single mutually-exclusive parent category at the start ---
	static const QStringList parentPriority = {
		"instrument",
		"utility",
		"midi",
		"fx"
	};

	QString chosenParent = "fx";
	for (const QString& parent : parentPriority) {
		if (cleanTags.contains(parent)) {
			chosenParent = parent;
			break;
		}
	}

	for (const QString& parent : parentPriority)
		cleanTags.removeAll(parent);

	cleanTags.prepend(chosenParent);

	return cleanTags.join(", ");
}

