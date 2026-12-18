// qtractorModerne.cpp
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

#include "qtractorModerne.h"
#include "qtractorModerneTokens.h"
#include "qtractorPaletteForm.h"

#include <QApplication>
#include <QSettings>
#include <QStyleFactory>
#include <QFile>
#include <QDir>
#include <QFont>

namespace qtractorModerne
{

static bool s_initialized = false;
static bool s_active = false;
static Scheme s_scheme = Dark;
static Baseline s_baseline;
static QStringList s_moderneThemeNames = { "Moderne Dark", "Moderne Light" };

bool isModerneThemeName ( const QString& name )
{
	return s_moderneThemeNames.contains(name);
}

Scheme schemeFromThemeName ( const QString& name )
{
	if (name == "Moderne Light")
		return Light;
	return Dark;
}

void registerPalettes ( QSettings *settings )
{
	if (!settings)
		return;

	// Register Moderne Dark palette conf from resource.
	qtractorPaletteForm::addNamedPaletteConf(
		settings, "Moderne Dark", DarkPaletteResource);

	// Register Moderne Light palette conf from resource.
	qtractorPaletteForm::addNamedPaletteConf(
		settings, "Moderne Light", LightPaletteResource);
}

void captureBaseline ()
{
	QApplication *app = qApp;
	if (!app)
		return;

	s_baseline.palette = app->palette();
	s_baseline.styleName = app->style() ? app->style()->objectName() : QString();
	s_baseline.styleSheet = app->styleSheet();
	s_baseline.iconPaths = QIcon::fallbackSearchPaths();
	s_baseline.font = app->font();
}

void restoreBaseline ()
{
	QApplication *app = qApp;
	if (!app)
		return;

	app->setPalette(s_baseline.palette);

	if (!s_baseline.styleName.isEmpty()) {
		QStyle *style = QStyleFactory::create(s_baseline.styleName);
		if (style)
			app->setStyle(style);
	} else {
		app->setStyle(QStyleFactory::create("Fusion"));
	}

	app->setStyleSheet(s_baseline.styleSheet);
	QIcon::setFallbackSearchPaths(s_baseline.iconPaths);
	app->setFont(s_baseline.font);
}

void applyPalette ( Scheme scheme )
{
	QApplication *app = qApp;
	if (!app)
		return;

	QPalette pal;
	if (scheme == Dark) {
		qtractorPaletteForm::namedPalette(nullptr, "Moderne Dark", pal);
	} else {
		qtractorPaletteForm::namedPalette(nullptr, "Moderne Light", pal);
	}

	// Apply fixup for dark themes (same logic as qtractorPaletteForm::namedPalette)
	if (scheme == Dark) {
		const QColor& color = pal.window().color();
		const int groups = int(QPalette::Active | QPalette::Inactive) + 1;
		for (int i = 0; i < groups; ++i) {
			const QPalette::ColorGroup cg = QPalette::ColorGroup(i);
			pal.setBrush(cg, QPalette::Light,    color.lighter(140));
			pal.setBrush(cg, QPalette::Midlight, color.lighter(100));
			pal.setBrush(cg, QPalette::Mid,      color.lighter(90));
			pal.setBrush(cg, QPalette::Dark,     color.darker(160));
			pal.setBrush(cg, QPalette::Shadow,   color.darker(180));
		}
		pal.setColorGroup(QPalette::Disabled,
			pal.windowText().color().darker(),
			pal.button(),
			pal.light(),
			pal.dark(),
			pal.mid(),
			pal.text().color().darker(),
			pal.text().color().lighter(),
			pal.base(),
			pal.window());
#if QT_VERSION >= QT_VERSION_CHECK(5, 0, 0)
		pal.setColor(QPalette::Disabled,
			QPalette::Highlight, pal.mid().color());
		pal.setColor(QPalette::Disabled,
			QPalette::ButtonText, pal.mid().color());
#endif
	}

	app->setPalette(pal);
}

void applyStyleSheet ( Scheme scheme )
{
	QApplication *app = qApp;
	if (!app)
		return;

	const char *resource = (scheme == Dark)
		? DarkStyleSheetResource : LightStyleSheetResource;

	QFile file(resource);
	if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
		QString qss = QString::fromUtf8(file.readAll());
		app->setStyleSheet(qss);
	}
}

void applyIcons ( Scheme scheme )
{
	const char *iconDir = (scheme == Dark)
		? DarkIconResourceDir : LightIconResourceDir;

	QStringList paths = QIcon::fallbackSearchPaths();

	// Remove any existing Moderne icon directories.
	paths.removeAll(DarkIconResourceDir);
	paths.removeAll(LightIconResourceDir);

	// Prepend the current Moderne icon directory.
	paths.prepend(iconDir);

	QIcon::setFallbackSearchPaths(paths);
}

void applyStyle ()
{
	QApplication *app = qApp;
	if (!app)
		return;

	// Force Fusion style as the base for Moderne QSS.
	QStyle *style = QStyleFactory::create("Fusion");
	if (style) {
		style->setObjectName("Fusion");
		app->setStyle(style);
	}
}

void initialize ( QSettings *settings )
{
	if (s_initialized)
		return;

	captureBaseline();
	registerPalettes(settings);

	s_initialized = true;
}

bool apply ( Scheme scheme )
{
	if (!s_initialized)
		return false;

	// If already active with same scheme, nothing to do.
	if (s_active && s_scheme == scheme)
		return true;

	// If currently active with different scheme, just re-apply palette/QSS/icons.
	if (s_active) {
		applyPalette(scheme);
		applyStyleSheet(scheme);
		applyIcons(scheme);
		s_scheme = scheme;
		return true;
	}

	// First time activating Moderne.
	applyStyle();
	applyPalette(scheme);
	applyStyleSheet(scheme);
	applyIcons(scheme);

	s_active = true;
	s_scheme = scheme;

	return true;
}

void deactivate ()
{
	if (!s_active)
		return;

	restoreBaseline();
	s_active = false;
}

bool isActive ()
{
	return s_active;
}

Scheme activeScheme ()
{
	return s_scheme;
}

const Baseline &baseline ()
{
	return s_baseline;
}

QColor color ( const char *tokenName )
{
	if (!s_active)
		return QColor();

	// Look up color by token name.
	using namespace qtractorModerneTokens;
	for (int i = 0; i < ColorIdCount; ++i) {
		// Note: This requires string mapping; for now use direct token access.
		// In practice, the C++ code will use the enum directly.
	}

	return QColor();
}

int metric ( const char *tokenName )
{
	if (!s_active)
		return -1;

	using namespace qtractorModerneTokens;
	for (int i = 0; i < IntMetricIdCount; ++i) {
		// Direct enum access is preferred.
	}

	return -1;
}

double floatMetric ( const char *tokenName )
{
	if (!s_active)
		return -1.0;

	using namespace qtractorModerneTokens;
	for (int i = 0; i < FloatMetricIdCount; ++i) {
		// Direct enum access is preferred.
	}

	return -1.0;
}

const qtractorModerneTokens::TrackStyle &trackStyle ()
{
	return qtractorModerneTokens::trackStyle(s_active && s_scheme == Dark);
}

QColor trackColor ( int index )
{
	const char *colorStr = qtractorModerneTokens::trackColor(s_active && s_scheme == Dark, index);
	return QColor(colorStr);
}

int trackColorCount ()
{
	return qtractorModerneTokens::trackColorCount();
}

} // namespace qtractorModerne
