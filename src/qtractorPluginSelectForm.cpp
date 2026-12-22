// qtractorPluginSelectForm.cpp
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

#include "qtractorAbout.h"
#include "qtractorPluginSelectForm.h"
#include "qtractorPluginFactory.h"

#include "qtractorOptions.h"

#include <QApplication>
#include <QHeaderView>
#include <QPushButton>
#include <QToolButton>
#include <QLineEdit>
#include <QListView>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QScrollBar>
#include <QPainter>
#include <QMenu>
#include <QWheelEvent>
#include <QList>
#include <QRegularExpression>

#include <algorithm>

//----------------------------------------------------------------------------
// qtractorPluginSelectForm -- UI wrapper form.


class qtractorTagScrollArea : public QScrollArea
{
public:
	explicit qtractorTagScrollArea(QWidget *pParent = nullptr)
		: QScrollArea(pParent) {}

protected:
	void wheelEvent(QWheelEvent *pEvent) override
	{
		const int iDelta = pEvent->angleDelta().y();
		if (iDelta != 0) {
			QScrollBar *pBar = horizontalScrollBar();
			const int iStep = (iDelta > 0) ? -80 : 80;
			pBar->setValue(qBound(pBar->minimum(), pBar->value() + iStep, pBar->maximum()));
			pEvent->accept();
			return;
		}
		QScrollArea::wheelEvent(pEvent);
	}
};

static void updatePluginTypeComboBox (
	QComboBox *pComboBox, const QList<qtractorPluginType *>& types )
{
	QSet<qtractorPluginType::Hint> hints;
	QListIterator<qtractorPluginType *> iter(types);
	while (iter.hasNext())
		hints.insert(iter.next()->typeHint());

	QListView *pListView = qobject_cast<QListView *>(pComboBox->view());
	if (pListView) {
		for (int i = 1; i < pComboBox->count(); ++i) {
			const qtractorPluginType::Hint hint
				= qtractorPluginType::hintFromText(pComboBox->itemText(i));
			pListView->setRowHidden(i, !hints.contains(hint));
		}
	}

	const int iCurrent = pComboBox->currentIndex();
	if (iCurrent > 0 && pListView && pListView->isRowHidden(iCurrent))
		pComboBox->setCurrentIndex(0);
}


class qtractorPluginSelectItem : public QTreeWidgetItem
{
public:
	explicit qtractorPluginSelectItem(const QStringList& strings)
		: QTreeWidgetItem(strings) {}

	bool operator<(const QTreeWidgetItem& other) const override
	{
		const int iCol = treeWidget() ? treeWidget()->sortColumn() : 0;
		if (iCol == 0) {
			const int iW1 = data(0, Qt::UserRole).toInt();
			const int iW2 = other.data(0, Qt::UserRole).toInt();
			if (iW1 != iW2)
				return iW1 > iW2;
			return QString::localeAwareCompare(text(1), other.text(1)) < 0;
		}
		return QTreeWidgetItem::operator<(other);
	}
};


static QIcon pluginWeightIcon ( int iWeight )
{
	const QString sIconName = (iWeight == 2) ? "pluginFavGreen"
		: (iWeight == 0 ? "pluginFavRed" : "pluginFavYellow");

	return QIcon::fromTheme(sIconName);
}

// Constructor.
qtractorPluginSelectForm::qtractorPluginSelectForm ( QWidget *pParent )
	: QDialog(pParent)
{
	// Setup UI struct...
	m_ui.setupUi(this);

	QWidget *pTagBarContainer = new QWidget(this);
	pTagBarContainer->setObjectName("PluginTagBar");
	pTagBarContainer->setFixedHeight(26);

	QHBoxLayout *pBarLayout = new QHBoxLayout(pTagBarContainer);
	pBarLayout->setContentsMargins(0, 0, 0, 0);
	pBarLayout->setSpacing(2);

	m_pTagLeftBtn = new QToolButton(pTagBarContainer);
	m_pTagLeftBtn->setArrowType(Qt::LeftArrow);
	m_pTagLeftBtn->setAutoRepeat(true);
	m_pTagLeftBtn->setFixedWidth(20);
	m_pTagLeftBtn->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding); // <-- Mismo alto que la barra
	m_pTagLeftBtn->hide();

	m_pTagRightBtn = new QToolButton(pTagBarContainer);
	m_pTagRightBtn->setArrowType(Qt::RightArrow);
	m_pTagRightBtn->setAutoRepeat(true);
	m_pTagRightBtn->setFixedWidth(20);
	m_pTagRightBtn->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding); // <-- Mismo alto que la barra
	m_pTagRightBtn->hide();

	m_pTagScrollArea = new qtractorTagScrollArea(pTagBarContainer);
	m_pTagScrollArea->setWidgetResizable(true);
	m_pTagScrollArea->setFrameShape(QFrame::NoFrame);
	m_pTagScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	m_pTagScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

	m_pTagCloudWidget = new QWidget(m_pTagScrollArea);
	m_pTagCloudWidget->setObjectName("PluginTagCloud");
	m_pTagCloudWidget->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Expanding); // <-- Ocupa todo el alto del scroll
	QHBoxLayout *pTagLayout = new QHBoxLayout(m_pTagCloudWidget);
	pTagLayout->setContentsMargins(0, 0, 0, 0);
	pTagLayout->setSpacing(4);
	pTagLayout->addStretch();
	m_pTagCloudWidget->setLayout(pTagLayout);
	m_pTagScrollArea->setWidget(m_pTagCloudWidget);

	pBarLayout->addWidget(m_pTagLeftBtn);
	pBarLayout->addWidget(m_pTagScrollArea, 1);
	pBarLayout->addWidget(m_pTagRightBtn);

	QObject::connect(m_pTagLeftBtn, SIGNAL(clicked()), SLOT(scrollTagsLeft()));
	QObject::connect(m_pTagRightBtn, SIGNAL(clicked()), SLOT(scrollTagsRight()));

	if (QVBoxLayout *pMainLayout = qobject_cast<QVBoxLayout *>(layout())) {
		int iTableIndex = pMainLayout->indexOf(m_ui.PluginListView);
		if (iTableIndex >= 0) {
			pMainLayout->insertWidget(iTableIndex, pTagBarContainer);
			pMainLayout->setStretchFactor(m_ui.PluginListView, 1); // La tabla se queda todo el espacio libre
		}
	}

	// Window modality (let plugin/tool windows rave around).
	QDialog::setWindowModality(Qt::WindowModal);

	m_pPluginList = nullptr;

	// Populate plugin type hints...
	m_ui.PluginTypeComboBox->addItem(
		qtractorPluginType::textFromHint(qtractorPluginType::Any));
#ifdef CONFIG_LADSPA
	m_ui.PluginTypeComboBox->addItem(
		qtractorPluginType::textFromHint(qtractorPluginType::Ladspa));
#endif
#ifdef CONFIG_DSSI
	m_ui.PluginTypeComboBox->addItem(
		qtractorPluginType::textFromHint(qtractorPluginType::Dssi));
#endif
#ifdef CONFIG_VST2
	m_ui.PluginTypeComboBox->addItem(
		qtractorPluginType::textFromHint(qtractorPluginType::Vst2));
#endif
#ifdef CONFIG_VST3
	m_ui.PluginTypeComboBox->addItem(
		qtractorPluginType::textFromHint(qtractorPluginType::Vst3));
#endif
#ifdef CONFIG_CLAP
	m_ui.PluginTypeComboBox->addItem(
		qtractorPluginType::textFromHint(qtractorPluginType::Clap));
#endif
#ifdef CONFIG_LV2
	m_ui.PluginTypeComboBox->addItem(
		qtractorPluginType::textFromHint(qtractorPluginType::Lv2));
#endif

	QHeaderView *pHeader = m_ui.PluginListView->header();
//	pHeader->setDefaultSectionSize(240);
#if QT_VERSION >= QT_VERSION_CHECK(5, 0, 0)
//	pHeader->setSectionResizeMode(QHeaderView::Custom);
	pHeader->setSectionResizeMode(0, QHeaderView::Fixed);
	pHeader->setSectionsMovable(false);
#else
//	pHeader->setResizeMode(QHeaderView::Custom);
	pHeader->setResizeMode(0, QHeaderView::Fixed);
	pHeader->setMovable(false);
#endif
	pHeader->setStretchLastSection(true);

	QTreeWidgetItem *pHeaderItem = m_ui.PluginListView->headerItem();

	pHeaderItem->setTextAlignment(0, Qt::AlignCenter);	// Fav.
	pHeaderItem->setTextAlignment(1, Qt::AlignLeft);	// Name.
	pHeaderItem->setTextAlignment(6, Qt::AlignLeft);	// Filename.
	pHeaderItem->setTextAlignment(7, Qt::AlignLeft);	// Index.
	pHeaderItem->setTextAlignment(8, Qt::AlignLeft);	// Instances.
	pHeaderItem->setTextAlignment(9, Qt::AlignLeft);	// Type.
	pHeaderItem->setTextAlignment(10, Qt::AlignLeft);	// Tags.

	pHeader->resizeSection(0, 42);						// Fav.
	pHeader->resizeSection(1, 300);						// Name.
	m_ui.PluginListView->resizeColumnToContents(2);		// Audio.
	m_ui.PluginListView->resizeColumnToContents(3);		// MIDI.
	m_ui.PluginListView->resizeColumnToContents(4);		// Controls.
	m_ui.PluginListView->resizeColumnToContents(5);		// Modes.
	pHeader->resizeSection(6, 120);						// Path.
	m_ui.PluginListView->resizeColumnToContents(7);		// Index
	m_ui.PluginListView->resizeColumnToContents(8);		// Instances

	m_ui.PluginListView->setSortingEnabled(true);
	m_ui.PluginListView->sortItems(0, Qt::AscendingOrder);

	m_ui.PluginScanProgressBar->setMaximum(100);
	m_ui.PluginScanProgressBar->hide();

	// Initialize conveniency options...
	qtractorOptions *pOptions = qtractorOptions::getInstance();
	if (pOptions) {
		pOptions->loadComboBoxHistory(m_ui.PluginSearchComboBox);
		m_ui.PluginSearchComboBox->setEditText(
			pOptions->sPluginSearch);
		m_ui.PluginTypeComboBox->setCurrentIndex(pOptions->iPluginType);
	}

	// Let the search begin...
	m_ui.PluginSearchComboBox->setFocus();
	
	adjustSize();

	// Restore last seen dialog position and extent...
	if (pOptions)
		pOptions->loadWidgetGeometry(this, true);

	// UI signal/slot connections...
#if QT_VERSION < QT_VERSION_CHECK(5, 2, 0)
	QObject::connect(m_ui.PluginResetToolButton,
		SIGNAL(clicked()),
		SLOT(reset()));
#else
	m_ui.PluginResetToolButton->hide();
	// Some conveniency cleaner helper...
	m_ui.PluginSearchComboBox->lineEdit()->setClearButtonEnabled(true);
#endif
	QObject::connect(m_ui.PluginSearchComboBox,
		SIGNAL(editTextChanged(const QString&)),
		SLOT(refresh()));
	QObject::connect(m_ui.PluginTypeComboBox,
		SIGNAL(activated(int)),
		SLOT(typeHintChanged(int)));
	QObject::connect(m_ui.PluginListView,
		SIGNAL(itemSelectionChanged()),
		SLOT(stabilize()));
//	QObject::connect(m_ui.PluginListView,
//		SIGNAL(itemActivated(QTreeWidgetItem *, int)),
//		SLOT(accept()));
	QObject::connect(m_ui.PluginListView,
		SIGNAL(itemDoubleClicked(QTreeWidgetItem *, int)),
		SLOT(accept()));
	m_ui.PluginListView->setContextMenuPolicy(Qt::CustomContextMenu);
	QObject::connect(m_ui.PluginListView,
		SIGNAL(customContextMenuRequested(const QPoint&)),
		SLOT(pluginContextMenu(const QPoint&)));
	QObject::connect(m_ui.PluginRescanPushButton,
		SIGNAL(clicked()),
		SLOT(rescan()));
	QObject::connect(m_ui.DialogButtonBox,
		SIGNAL(accepted()),
		SLOT(accept()));
	QObject::connect(m_ui.DialogButtonBox,
		SIGNAL(rejected()),
		SLOT(reject()));

	qtractorPluginFactory *pPluginFactory
		= qtractorPluginFactory::getInstance();
	if (pPluginFactory) {
		QObject::connect(pPluginFactory,
			SIGNAL(scanned(int)),
			SLOT(scanned(int)));
	}

	typeHintChanged(m_ui.PluginTypeComboBox->currentIndex());
}


// Destructor.
qtractorPluginSelectForm::~qtractorPluginSelectForm (void)
{
	// Save other conveniency options, if convenient thought...
	qtractorOptions *pOptions = qtractorOptions::getInstance();
	if (pOptions) {
		pOptions->iPluginType = m_ui.PluginTypeComboBox->currentIndex();
		pOptions->sPluginSearch = m_ui.PluginSearchComboBox->currentText();
		pOptions->saveComboBoxHistory(m_ui.PluginSearchComboBox);
		// Save aslast seen dialog position and extent...
		pOptions->saveWidgetGeometry(this, true);
	}
}


// Base number of channels accessors.
void qtractorPluginSelectForm::setPluginList ( qtractorPluginList *pPluginList )
{
	m_pPluginList = pPluginList;

	refresh();
}

qtractorPluginList *qtractorPluginSelectForm::pluginList (void) const
{
	return m_pPluginList;
}


// Final selection accessors..
int qtractorPluginSelectForm::pluginCount (void) const
{
	return m_selectedItems.count();
}

QString qtractorPluginSelectForm::pluginFilename ( int iPlugin ) const
{
	return m_selectedItems.at(iPlugin)->text(6);
}

unsigned long qtractorPluginSelectForm::pluginIndex ( int iPlugin ) const
{
	return m_selectedItems.at(iPlugin)->text(7).toULong();
}

qtractorPluginType::Hint qtractorPluginSelectForm::pluginTypeHint ( int iPlugin ) const
{
	const QString& sText = m_selectedItems.at(iPlugin)->text(9);
	return qtractorPluginType::hintFromText(sText);
}


// Plugin type hint change slot.
void qtractorPluginSelectForm::typeHintChanged ( int iTypeHint )
{
	qtractorPluginType::Hint typeHint
		= qtractorPluginType::hintFromText(
			m_ui.PluginTypeComboBox->itemText(iTypeHint));
#if 0
	// Rescan not applicable to LV2 plug-in world.
	m_ui.PluginRescanPushButton->setVisible(
		typeHint != qtractorPluginType::Lv2);
#endif
	qtractorPluginFactory *pPluginFactory
		= qtractorPluginFactory::getInstance();
	if (pPluginFactory && pPluginFactory->typeHint() != /* g3n antes: typeHint ahora:*/qtractorPluginType::Any) {
		pPluginFactory->setTypeHint(/* g3n antes: typeHint ahora:*/qtractorPluginType::Any);
		pPluginFactory->clear();
	}

	refresh();
}


// Reset plugin listing.
void qtractorPluginSelectForm::reset (void)
{
	m_selectedTags.clear();
	m_ui.PluginSearchComboBox->lineEdit()->clear();
//	refresh();
}


// Rescan plugin listing.
void qtractorPluginSelectForm::rescan (void)
{
	qtractorPluginFactory *pPluginFactory
		= qtractorPluginFactory::getInstance();
	if (pPluginFactory) {
		const int iTypeHint
			= m_ui.PluginTypeComboBox->currentIndex();
		qtractorPluginType::Hint typeHint
			= qtractorPluginType::hintFromText(
				m_ui.PluginTypeComboBox->itemText(iTypeHint));
		if (QApplication::keyboardModifiers()
			& (Qt::ShiftModifier | Qt::ControlModifier))
			pPluginFactory->clear();
		else
			pPluginFactory->clearAll(typeHint);
		pPluginFactory->setRescan(true);
	}

	refresh();
}


// Refresh plugin listing.
void qtractorPluginSelectForm::refresh (void)
{
	m_ui.PluginListView->clear();

	qtractorPluginFactory *pPluginFactory
		= qtractorPluginFactory::getInstance();
	if (pPluginFactory == nullptr)
		return;

	// FIXME: Should this be a global (singleton) registry?
	if (pPluginFactory->types().isEmpty()) {
		// Tell the world we'll take some time...
		QApplication::setOverrideCursor(QCursor(Qt::WaitCursor));
		m_ui.PluginRescanPushButton->setEnabled(false);
		m_ui.DialogButtonBox->button(QDialogButtonBox::Cancel)->setEnabled(false);
		m_ui.PluginScanProgressBar->show();
		pPluginFactory->scan();
		m_ui.PluginScanProgressBar->hide();
		m_ui.DialogButtonBox->button(QDialogButtonBox::Cancel)->setEnabled(true);
		m_ui.PluginRescanPushButton->setEnabled(true);
		// We're formerly done.
		QApplication::restoreOverrideCursor();
	}

	updatePluginTypeComboBox(
		m_ui.PluginTypeComboBox, pPluginFactory->types());

	if (m_pPluginList == nullptr) {
		stabilize();
		return;
	}

	const unsigned short iChannels = m_pPluginList->channels();
	const bool bMidi = m_pPluginList->isMidi();
	const qtractorPluginType::Hint currentHint
		= qtractorPluginType::hintFromText(
			m_ui.PluginTypeComboBox->currentText());

	QString sSearch = m_ui.PluginSearchComboBox->currentText().simplified();
	const QRegularExpression rx(sSearch.replace(
		QRegularExpression("[\\s]+"), ".*"),
		QRegularExpression::CaseInsensitiveOption);

	QStringList cols;
	QList<QTreeWidgetItem *> items;
	QListIterator<qtractorPluginType *> type_iter(pPluginFactory->types());
	while (type_iter.hasNext()) {
		qtractorPluginType *pType = type_iter.next();
		if (currentHint != qtractorPluginType::Any
			&& pType->typeHint() != currentHint)
			continue;
		const QString& sFilename = pType->filename();
		const QString& sName = pType->name();
		const QString& sTags = pType->tags();
		bool bTagsMatch = true;
		if (!m_selectedTags.isEmpty()) {
			// Como sTags ya viene saneado ("tag1, tag2, tag3"), rodeamos con ", " para coincidencia exacta sin split
			const QString sPaddedTags = ", " + sTags + ", ";
			for (const QString& reqTag : m_selectedTags) {
				if (!sPaddedTags.contains(", " + reqTag + ", ")) {
					bTagsMatch = false;
					break;
				}
			}
		}
		if (bTagsMatch && (rx.pattern().isEmpty()
			|| rx.match(sName).hasMatch()
			|| rx.match(sFilename).hasMatch()
			|| rx.match(sTags).hasMatch())) {
			// Try primary instantiation...
			const int iAudioIns    = pType->audioIns();
			const int iAudioOuts   = pType->audioOuts();
			const int iMidiIns     = pType->midiIns();
			const int iMidiOuts    = pType->midiOuts();
			const int iControlIns  = pType->controlIns();
			const int iControlOuts = pType->controlOuts();
			// All that to check whether it will get properly instantiated.
			const unsigned short iInstances
				= pType->instances(iChannels, bMidi);

			qtractorOptions *pOptions = qtractorOptions::getInstance();
			const QString sWeightKey = sName + '\t' + sFilename;
			const int iWeight = (pOptions ? pOptions->pluginWeights.value(sWeightKey, 1) : 1);

			cols.clear();
			cols << QString(); // Columna 0: Fav
			cols << sName;
			cols << QString("%1:%2").arg(iAudioIns).arg(iAudioOuts);
			cols << QString("%1:%2").arg(iMidiIns).arg(iMidiOuts);
			cols << QString("%1:%2").arg(iControlIns).arg(iControlOuts);
			QStringList modes;
			if (pType->isEditor())
				modes << tr("GUI");
			if (pType->isConfigure())
				modes << tr("EXT");
			if (pType->isRealtime())
				modes << tr("RT");
			if (modes.isEmpty())
				cols << "-";
			else
				cols << modes.join(",");
			cols << sFilename;
			cols << QString::number(pType->index());
			cols << QString::number(iInstances);
			cols << qtractorPluginType::textFromHint(pType->typeHint());
			cols << sTags;
			qtractorPluginSelectItem *pItem = new qtractorPluginSelectItem(cols);
			pItem->setData(0, Qt::UserRole, iWeight);
			pItem->setIcon(0, pluginWeightIcon(iWeight));
			if (iInstances < 1) {
				pItem->setFlags(pItem->flags() & ~Qt::ItemIsSelectable);
				const int iColumnCount = m_ui.PluginListView->columnCount();
				const QPalette& pal = m_ui.PluginListView->palette();
				const QColor& rgbForeground
					= pal.color(QPalette::Disabled, QPalette::WindowText);
				for (int i = 0; i < iColumnCount; ++i)
					pItem->setForeground(i, rgbForeground);
			}
			pItem->setTextAlignment(2, Qt::AlignHCenter);	// Audio
			pItem->setTextAlignment(3, Qt::AlignHCenter);	// MIDI
			pItem->setTextAlignment(4, Qt::AlignHCenter);	// Controls
			pItem->setTextAlignment(5, Qt::AlignHCenter);	// Modes
			items.append(pItem);
		}
	}
	m_ui.PluginListView->addTopLevelItems(items);
	updateTagCloud();

	QHeaderView *pHeader = m_ui.PluginListView->header();
	m_ui.PluginListView->sortItems(
		pHeader->sortIndicatorSection(),
		pHeader->sortIndicatorOrder());

	m_ui.PluginResetToolButton->setEnabled(!rx.pattern().isEmpty());

	stabilize();
}


// Refresh plugin scan progress.
void qtractorPluginSelectForm::scanned ( int iPercent )
{
	m_ui.PluginScanProgressBar->setValue(iPercent);
}


// Stabilize slot.
void qtractorPluginSelectForm::stabilize (void)
{
	m_ui.DialogButtonBox->button(QDialogButtonBox::Ok)->setEnabled(
		!m_ui.PluginListView->selectedItems().isEmpty());
}


// Accept slot.
void qtractorPluginSelectForm::accept (void)
{
	// Are we done?
	m_selectedItems = m_ui.PluginListView->selectedItems();
	if (!m_selectedItems.isEmpty())
		QDialog::accept();
}

void qtractorPluginSelectForm::updateTagCloud (void)
{
	if (m_pTagCloudWidget == nullptr)
		return;

	QHBoxLayout *pLayout = qobject_cast<QHBoxLayout *>(m_pTagCloudWidget->layout());
	if (pLayout == nullptr)
		return;

	// 1. Contar etiquetas en minúsculas desde las filas visibles de la tabla
	QHash<QString, int> tagCounts;
	const int iRowCount = m_ui.PluginListView->topLevelItemCount();
	for (int i = 0; i < iRowCount; ++i) {
		QTreeWidgetItem *pItem = m_ui.PluginListView->topLevelItem(i);
		const QStringList tags = pItem->text(10).split(',', Qt::SkipEmptyParts);
		for (const QString& rawTag : tags) {
			const QString tag = rawTag.trimmed();
			if (!tag.isEmpty())
				tagCounts[tag]++;
		}
	}

	// Asegurar que las etiquetas ya pulsadas sigan visibles
	for (const QString& activeTag : m_selectedTags) {
		if (!tagCounts.contains(activeTag))
			tagCounts[activeTag] = 0;
	}

	// 2. Ocultar todos los botones existentes y sacarlos temporalmente del layout
	for (QPushButton *pBtn : m_tagButtons) {
		pBtn->hide();
		pLayout->removeWidget(pBtn);
	}



	// 3. Lista curada exacta (coincide con qtractorPluginTags.h)
	static const QStringList curatedTags = {
		// 1. Categorías padre
		"instrument",
		"fx",
		"midi",
		"utility",

		// 2. Instrumentos (son pocos, caben todos)
		"synth",
		"sampler",
		"drum",
		"piano",

		// 3. FX esenciales (los más habituales en cualquier mezcla)
		"eq",
		"analyser",
		"filter",
		"compressor",
		"reverb",
		"delay",
		"distortion",
		"chorus",

		// 4. FX de nicho bien localizados
		"guitar",
		"amp",

		// 5. FX secundarios (suben al primer plano al pulsar 'fx')
		"limiter",
		"gate",
		"saturator",
		"phaser",
		"flanger",
		"sidechain",
		"mid-side"
	};


	auto getPriority = [](const QString& tag) -> int {
		return curatedTags.indexOf(tag);
	};

	QList<QPair<int, QString>> sortedTags;
	for (auto it = tagCounts.constBegin(); it != tagCounts.constEnd(); ++it)
		sortedTags.append(qMakePair(it.value(), it.key()));

	std::sort(sortedTags.begin(), sortedTags.end(), [&](const auto& a, const auto& b) {
		const int idxA = getPriority(a.second);
		const int idxB = getPriority(b.second);

		if (idxA != -1 && idxB != -1) {
			if (idxA != idxB)
				return idxA < idxB;
			return a.first > b.first;
		}

		if (idxA != -1) return true;
		if (idxB != -1) return false;

		if (a.first != b.first)
			return a.first > b.first;
		return a.second < b.second;
	});


	// 4. Reutilizar (o crear si es nueva) y mostrar solo las necesarias
	int iShown = 0;
	for (const auto& pair : sortedTags) {
		const QString& tag = pair.second;
		const bool bActive = m_selectedTags.contains(tag);
		if (!bActive && (iShown >= 15 || pair.first < 2))
			continue;

		QPushButton *pBtn = m_tagButtons.value(tag, nullptr);
		if (pBtn == nullptr) {
			pBtn = new QPushButton(m_pTagCloudWidget);
			pBtn->setCheckable(true);
			pBtn->setProperty("tag", tag);

		if (tag == "instrument" || tag == "fx" || tag == "midi" || tag == "utility") {
			QFont font = pBtn->font();
			font.setWeight(QFont::DemiBold); // Más limpio y menos empastado que Bold
			pBtn->setFont(font);
		}

			QObject::connect(pBtn,
				SIGNAL(toggled(bool)),
				SLOT(tagToggled(bool)));

			m_tagButtons.insert(tag, pBtn);
		}

		// Bloquear señales un instante para actualizar el estado visual sin disparar tagToggled
		pBtn->blockSignals(true);
		pBtn->setText(QString("%1 (%2)").arg(tag).arg(pair.first));
		pBtn->adjustSize();
		pBtn->setMinimumWidth(pBtn->sizeHint().width()); // 3. Blinda el ancho real del texto frente a cualquier QSS
		pBtn->setChecked(bActive);
		pBtn->blockSignals(false);

		pLayout->insertWidget(pLayout->count() - 1, pBtn);
		pBtn->show();
		++iShown;
	}
	// Comprobar si el ancho necesario de las etiquetas supera el ancho visible
	pLayout->activate();
	const int iNeededWidth = m_pTagCloudWidget->sizeHint().width();
	const int iVisibleWidth = m_pTagScrollArea->viewport()->width();
	const bool bNeedArrows = (iNeededWidth > iVisibleWidth);

	if (m_pTagLeftBtn && m_pTagRightBtn) {
		m_pTagLeftBtn->setVisible(bNeedArrows);
		m_pTagRightBtn->setVisible(bNeedArrows);
	}
}


void qtractorPluginSelectForm::tagToggled ( bool bChecked )
{
	QPushButton *pBtn = qobject_cast<QPushButton *>(QObject::sender());
	if (pBtn == nullptr)
		return;

	const QString tag = pBtn->property("tag").toString();
	if (bChecked)
		m_selectedTags.insert(tag);
	else
		m_selectedTags.remove(tag);

	refresh();
}

void qtractorPluginSelectForm::scrollTagsLeft (void)
{
	if (m_pTagScrollArea) {
		QScrollBar *pBar = m_pTagScrollArea->horizontalScrollBar();
		pBar->setValue(pBar->value() - 120);
	}
}

void qtractorPluginSelectForm::scrollTagsRight (void)
{
	if (m_pTagScrollArea) {
		QScrollBar *pBar = m_pTagScrollArea->horizontalScrollBar();
		pBar->setValue(pBar->value() + 120);
	}
}


void qtractorPluginSelectForm::pluginContextMenu ( const QPoint& pos )
{
	QTreeWidgetItem *pClickedItem = m_ui.PluginListView->itemAt(pos);
	if (pClickedItem == nullptr)
		return;

	if (!pClickedItem->isSelected()) {
		m_ui.PluginListView->clearSelection();
		pClickedItem->setSelected(true);
	}

	const int iCurrentWeight = pClickedItem->data(0, Qt::UserRole).toInt();

	QMenu menu(this);
	QAction *pActHighlight = menu.addAction(pluginWeightIcon(2), tr("Pinned"));
	QAction *pActNormal    = menu.addAction(pluginWeightIcon(1), tr("Regular"));
	QAction *pActShelve    = menu.addAction(pluginWeightIcon(0), tr("Benched"));

	pActHighlight->setCheckable(true);
	pActNormal->setCheckable(true);
	pActShelve->setCheckable(true);

	pActHighlight->setChecked(iCurrentWeight == 2);
	pActNormal->setChecked(iCurrentWeight == 1);
	pActShelve->setChecked(iCurrentWeight == 0);

	QAction *pSelected = menu.exec(
		m_ui.PluginListView->viewport()->mapToGlobal(pos));
	if (pSelected == nullptr)
		return;

	int iNewWeight = 1;
	if (pSelected == pActHighlight)
		iNewWeight = 2;
	else if (pSelected == pActShelve)
		iNewWeight = 0;

	qtractorOptions *pOptions = qtractorOptions::getInstance();
	const bool bSorting = m_ui.PluginListView->isSortingEnabled();
	m_ui.PluginListView->setSortingEnabled(false);

	const QList<QTreeWidgetItem *> selected = m_ui.PluginListView->selectedItems();
	for (QTreeWidgetItem *pItem : selected) {
		pItem->setData(0, Qt::UserRole, iNewWeight);
		pItem->setIcon(0, pluginWeightIcon(iNewWeight));

		if (pOptions) {
			const QString sKey = pItem->text(1) + '\t' + pItem->text(6);
			if (iNewWeight == 1)
				pOptions->pluginWeights.remove(sKey);
			else
				pOptions->pluginWeights.insert(sKey, iNewWeight);
		}
	}

	m_ui.PluginListView->setSortingEnabled(bSorting);
}


// end of qtractorPluginSelectForm.cpp
