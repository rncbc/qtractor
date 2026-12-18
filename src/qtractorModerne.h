// qtractorModerne.h
//
/****************************************************************************
   Copyright (C) 2026, Subhankar Das. All rights reserved.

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

#ifndef __qtractorModerne_h
#define __qtractorModerne_h

#include <QPalette>
#include <QColor>
#include <QString>
#include <QStyle>
#include <QFont>

class QSettings;
class QApplication;

// Forward reference from generated tokens header.
namespace qtractorModerneTokens { struct TrackStyle; }

namespace qtractorModerne
{

enum Scheme { Dark = 0, Light = 1 };

// Core API ---------------------------------------------------------------------------

// Check if a theme name corresponds to a Moderne scheme.
bool isModerneThemeName ( const QString& name );

// Get the scheme from a Moderne theme name (returns Dark if not Moderne).
Scheme schemeFromThemeName ( const QString& name );

// Initialize Moderne: register palette confs from resources, capture baseline state.
// Call once at application startup before creating main window.
void initialize ( QSettings *settings );

// Apply Moderne theme (Dark or Light). Returns true if applied.
bool apply ( Scheme scheme );

// Deactivate Moderne, restore baseline palette/style/QSS/icons.
// Call when switching away from Moderne to a non-Moderne theme.
void deactivate ();

// Check if Moderne is currently active.
bool isActive ();

// Get the currently active scheme (meaningful only when isActive()).
Scheme activeScheme ();

// Get a Moderne color for the active scheme.
// If Moderne is not active, returns an invalid QColor.
QColor color ( const char *tokenName );

// Get a Moderne metric (integer).
int metric ( const char *tokenName );

// Get a Moderne metric (floating point).
double floatMetric ( const char *tokenName );

// Get track style for the active scheme.
const qtractorModerneTokens::TrackStyle &trackStyle ();

// Get track color by index for the active scheme.
QColor trackColor ( int index );

// Get track color count.
int trackColorCount ();

// Palette registration ---------------------------------------------------------------------------

// Register Moderne palette confs from resource paths.
// Call during initialization.
void registerPalettes ( QSettings *settings );

// Resource paths for palette confs.
constexpr const char *DarkPaletteResource   = ":/palette/Moderne Dark.conf";
constexpr const char *LightPaletteResource  = ":/palette/Moderne Light.conf";

// Icon directory resource paths.
constexpr const char *DarkIconResourceDir   = ":/images/moderne/dark";
constexpr const char *LightIconResourceDir  = ":/images/moderne/light";

// Style sheet resource paths.
constexpr const char *DarkStyleSheetResource  = ":/themes/moderne-dark.qss";
constexpr const char *LightStyleSheetResource = ":/themes/moderne-light.qss";

// Baseline capture/restore ---------------------------------------------------------------------------

// Baseline state captured at initialization.
struct Baseline
{
	QPalette palette;
	QString styleName;
	QString styleSheet;
	QStringList iconPaths;
	QFont font;
};

const Baseline &baseline ();

} // namespace qtractorModerne

#endif // __qtractorModerne_h
