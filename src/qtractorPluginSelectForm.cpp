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
#include <QLabel>
#include <QList>
#include <QRegularExpression>
#include <QStyleOptionButton>

#include <algorithm>

//----------------------------------------------------------------------------
// qtractorPluginSelectForm -- UI wrapper form.


class qtractorTagScrollArea : public QScrollArea
{
public:
	explicit qtractorTagScrollArea ( QWidget *pParent = nullptr )
		: QScrollArea(pParent), m_pLeftBtn(nullptr), m_pRightBtn(nullptr) {}

	void setArrowButtons ( QToolButton *pLeft, QToolButton *pRight )
	{
		m_pLeftBtn = pLeft;
		m_pRightBtn = pRight;
	}

	void updateArrows (void)
	{
		if (!m_pLeftBtn || !m_pRightBtn || !widget() || !widget()->layout())
			return;
		QLayout *pLayout = widget()->layout();
		pLayout->invalidate();
		pLayout->activate();
		const bool bNeedArrows = (pLayout->sizeHint().width() > viewport()->width());
		m_pLeftBtn->setVisible(bNeedArrows);
		m_pRightBtn->setVisible(bNeedArrows);
	}

protected:
	void resizeEvent ( QResizeEvent *pEvent ) override
	{
		QScrollArea::resizeEvent(pEvent);
		updateArrows();
	}

	void wheelEvent ( QWheelEvent *pEvent ) override
	{
		const int iDelta = pEvent->angleDelta().y();
		if (iDelta != 0) {
			if (QScrollBar *pBar = horizontalScrollBar()) {
				const int iStep = (iDelta > 0) ? -80 : 80;
				pBar->setValue(qBound(pBar->minimum(), pBar->value() + iStep, pBar->maximum()));
				pEvent->accept();
				return;
			}
		}
		QScrollArea::wheelEvent(pEvent);
	}

private:
	QToolButton *m_pLeftBtn;
	QToolButton *m_pRightBtn;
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

	m_pTagBarContainer = new QWidget(this);
	m_pTagBarContainer->setObjectName("PluginTagBar");
	m_pTagBarContainer->setFixedHeight(26);

	QHBoxLayout *pBarLayout = new QHBoxLayout(m_pTagBarContainer);
	pBarLayout->setContentsMargins(0, 0, 0, 0);
	pBarLayout->setSpacing(2);

	m_pTagLeftBtn = new QToolButton(m_pTagBarContainer);
	m_pTagLeftBtn->setArrowType(Qt::LeftArrow);
	m_pTagLeftBtn->setAutoRepeat(true);
	m_pTagLeftBtn->setFixedWidth(20);
	m_pTagLeftBtn->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
	m_pTagLeftBtn->hide();

	m_pTagRightBtn = new QToolButton(m_pTagBarContainer);
	m_pTagRightBtn->setArrowType(Qt::RightArrow);
	m_pTagRightBtn->setAutoRepeat(true);
	m_pTagRightBtn->setFixedWidth(20);
	m_pTagRightBtn->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
	m_pTagRightBtn->hide();

	qtractorTagScrollArea *pTagScrollArea = new qtractorTagScrollArea(m_pTagBarContainer);
	pTagScrollArea->setArrowButtons(m_pTagLeftBtn, m_pTagRightBtn);
	m_pTagScrollArea = pTagScrollArea;
	m_pTagScrollArea->setWidgetResizable(true);
	m_pTagScrollArea->setFrameShape(QFrame::NoFrame);
	m_pTagScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	m_pTagScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

	m_pTagCloudWidget = new QWidget(m_pTagScrollArea);
	m_pTagCloudWidget->setObjectName("PluginTagCloud");
	m_pTagCloudWidget->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Expanding);
	QHBoxLayout *pTagLayout = new QHBoxLayout(m_pTagCloudWidget);
	pTagLayout->setContentsMargins(0, 0, 0, 0);
	pTagLayout->setSpacing(4);
	pTagLayout->addStretch();
	m_pTagCloudWidget->setLayout(pTagLayout);
	m_pTagScrollArea->setWidget(m_pTagCloudWidget);

	m_pTagInfoLabel = new QLabel(m_pTagBarContainer);
	m_pTagInfoLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
	m_pTagInfoLabel->setContentsMargins(6, 0, 6, 0);
	m_pTagInfoLabel->setAutoFillBackground(true);
	QPalette pal = m_pTagInfoLabel->palette();
	pal.setColor(QPalette::Window, QColor(255, 220, 0, 153));
	pal.setColor(QPalette::WindowText, QColor(0, 0, 0, 153));
	m_pTagInfoLabel->setPalette(pal);
	QFont infoFont = font();
	if (infoFont.pointSize() > 1)
		infoFont.setPointSize(infoFont.pointSize() - 1);
	else if (infoFont.pixelSize() > 1)
		infoFont.setPixelSize(infoFont.pixelSize() - 1);
	m_pTagInfoLabel->setFont(infoFont);
	m_pTagInfoLabel->hide();

	pBarLayout->addWidget(m_pTagLeftBtn);
	pBarLayout->addWidget(m_pTagScrollArea, 1);
	pBarLayout->addWidget(m_pTagRightBtn);
	pBarLayout->addWidget(m_pTagInfoLabel);
	pBarLayout->addStretch();

	if (QVBoxLayout *pMainLayout = qobject_cast<QVBoxLayout *>(layout())) {
		int iTableIndex = pMainLayout->indexOf(m_ui.PluginListView);
		if (iTableIndex >= 0) {
			pMainLayout->insertWidget(iTableIndex, m_pTagBarContainer);
			pMainLayout->setStretchFactor(m_ui.PluginListView, 1);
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
	QObject::connect(m_pTagLeftBtn,
		SIGNAL(clicked()),
		SLOT(scrollTagsLeft()));
	QObject::connect(m_pTagRightBtn,
		SIGNAL(clicked()),
		SLOT(scrollTagsRight()));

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
	if (pPluginFactory && pPluginFactory->typeHint() != qtractorPluginType::Any) {
		pPluginFactory->setTypeHint(qtractorPluginType::Any);
		pPluginFactory->clear();
	}

	refresh();
}


// Reset plugin listing.
void qtractorPluginSelectForm::reset (void)
{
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

struct PluginSearchQuery {
	QSet<QString> tags;
	QString freeText;
};

static PluginSearchQuery parsePluginSearch ( const QString& sRawSearch )
{
	PluginSearchQuery query;
	QStringList freeWords;
	const QStringList tokens = sRawSearch.split(
		QRegularExpression("\\s+"), Qt::SkipEmptyParts);

	for (const QString& token : tokens) {
		if (token.startsWith('#') && token.length() > 1)
			query.tags.insert(token.mid(1).toLower());
		else
			freeWords.append(token);
	}

	query.freeText = freeWords.join(' ');
	return query;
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

	const PluginSearchQuery query = parsePluginSearch(
		m_ui.PluginSearchComboBox->currentText());

	QString sSearch = query.freeText;
	const QRegularExpression rx(sSearch.replace(
		QRegularExpression("[\\s]+"), ".*"),
		QRegularExpression::CaseInsensitiveOption);

	qtractorOptions *pOptions = qtractorOptions::getInstance();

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
		if (!query.tags.isEmpty()) {
			// Pad sanitized tags ("tag1, tag2") with ", " for exact token match
			const QString sPaddedTags = ", " + sTags.toLower() + ", ";
			for (const QString& sReqTag : query.tags) {
				if (!sPaddedTags.contains(", " + sReqTag + ", ")) {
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

			const QString sWeightKey = sName + '\t' + sFilename;
			const int iWeight = (pOptions ? pOptions->pluginWeight(sWeightKey) : 1);

			cols.clear();
			cols << QString(); // Column 0: Fav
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
	updateTagCloud(query.tags, !query.freeText.isEmpty());

	QHeaderView *pHeader = m_ui.PluginListView->header();
	m_ui.PluginListView->sortItems(
		pHeader->sortIndicatorSection(),
		pHeader->sortIndicatorOrder());

	m_ui.PluginResetToolButton->setEnabled(
		!query.tags.isEmpty() || !rx.pattern().isEmpty());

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

//----------------------------------------------------------------------
// Static helpers for tag cloud sorting & styling
//----------------------------------------------------------------------

static int tagPriority ( const QString& sTag )
{
	static const QStringList s_curatedTags = {
		"instrument", "fx", "midi", "utility",
		"synth", "sampler", "melodic", "drum",
		"harmony", "arp", "sequencer", "router",
		"eq", "reverb", "delay", "chorus", "pitch",
		"compressor", "limiter", "amp", "guitar",
		"filter", "modulator", "analyser", "spatial", "monitor"
	};
	return s_curatedTags.indexOf(sTag);
}

static bool isParentTag ( const QString& sTag )
{
	return (sTag == "instrument" || sTag == "fx"
		|| sTag == "midi" || sTag == "utility");
}

static void styleTagButton ( QPushButton *pButton, const QWidget *pParent )
{
	QFont font = pParent->font();
	if (font.pointSize() > 1)
		font.setPointSize(font.pointSize() - 1);
	else if (font.pixelSize() > 1)
		font.setPixelSize(font.pixelSize() - 1);

	pButton->setFont(font);
}

//----------------------------------------------------------------------
// Main tag cloud update
//----------------------------------------------------------------------

void qtractorPluginSelectForm::updateTagCloud (
	const QSet<QString>& activeTags, bool bHasFreeText )
{
	if (m_pTagCloudWidget == nullptr || m_pTagBarContainer == nullptr)
		return;

	QHBoxLayout *pLayout = qobject_cast<QHBoxLayout *>(m_pTagCloudWidget->layout());
	if (pLayout == nullptr)
		return;

	// 1. Count tags from visible table rows (excluding already active tags)
	constexpr int iTagsColumn = 10;
	QHash<QString, int> tagCounts;
	bool bAnyTagInRows = false;
	const int iRowCount = m_ui.PluginListView->topLevelItemCount();
	for (int i = 0; i < iRowCount; ++i) {
		QTreeWidgetItem *pItem = m_ui.PluginListView->topLevelItem(i);
		const QStringList tags = pItem->text(iTagsColumn).split(',', Qt::SkipEmptyParts);
		for (const QString& rawTag : tags) {
			const QString sTag = rawTag.trimmed().toLower();
			if (!sTag.isEmpty()) {
				bAnyTagInRows = true;
				if (!activeTags.contains(sTag))
					++tagCounts[sTag];
			}
		}
	}

	// 2. Hide all cached buttons and detach them from layout (except trailing stretch)
	for (QPushButton *pBtn : m_tagButtons)
		pBtn->hide();

	while (pLayout->count() > 1) {
		QLayoutItem *pItem = pLayout->takeAt(0);
		delete pItem;
	}

	// 3. Filter and sort candidate tags
	const bool bInitialState = (activeTags.isEmpty() && !bHasFreeText);

	QList<QPair<int, QString>> sortedTags;
	sortedTags.reserve(tagCounts.size());
	for (auto it = tagCounts.constBegin(); it != tagCounts.constEnd(); ++it) {
		const QString& sTag = it.key();
		const bool bParent = isParentTag(sTag);

		if (bInitialState) {
			// Initial state: show only root categories
			if (!bParent)
				continue;
		} else {
			// Active filter: hide unselected root categories
			if (bParent)
				continue;
			if (it.value() < 1)
				continue;
		}
		sortedTags.append(qMakePair(it.value(), sTag));
	}

	std::sort(sortedTags.begin(), sortedTags.end(),
		[](const QPair<int, QString>& a, const QPair<int, QString>& b) {
			const int iPrioA = tagPriority(a.second);
			const int iPrioB = tagPriority(b.second);
			if (iPrioA != -1 && iPrioB != -1)
				return (iPrioA != iPrioB) ? (iPrioA < iPrioB) : (a.first > b.first);
			if (iPrioA != -1)
				return true;
			if (iPrioB != -1)
				return false;
			return (a.first != b.first) ? (a.first > b.first) : (a.second < b.second);
		});

	// 4. Populate layout with uniform #tag buttons
	int iShown = 0;
	for (const auto& pair : sortedTags) {
		if (iShown >= 15)
			break;

		const QString& sTag = pair.second;
		QPushButton *pBtn = m_tagButtons.value(sTag, nullptr);
		if (pBtn == nullptr) {
			pBtn = new QPushButton(m_pTagCloudWidget);
			pBtn->setProperty("tag", sTag);
			QObject::connect(pBtn,
				SIGNAL(clicked()),
				SLOT(tagClicked()));
			m_tagButtons.insert(sTag, pBtn);
		}

		styleTagButton(pBtn, m_pTagCloudWidget);
		pBtn->setText(QString("#%1").arg(sTag));
		pBtn->setToolTip(pair.first == 1
			? tr("1 plugin")
			: tr("%1 plugins").arg(pair.first));

		QStyleOptionButton opt;
		opt.initFrom(pBtn);
		const int iTextWidth = pBtn->fontMetrics().horizontalAdvance(pBtn->text());
		const int iMargin = pBtn->style()->pixelMetric(QStyle::PM_ButtonMargin, &opt, pBtn)
			+ pBtn->style()->pixelMetric(QStyle::PM_DefaultFrameWidth, &opt, pBtn) * 2;
		pBtn->setFixedWidth(iTextWidth + iMargin + 8);

		pLayout->insertWidget(pLayout->count() - 1, pBtn);
		pBtn->show();
		++iShown;
	}

	// 5. Handle empty tag bar with contextual hints (avoids layout jump)
	if (iShown > 0) {
		m_pTagInfoLabel->hide();
		m_pTagScrollArea->show();

		if (QScrollBar *pBar = m_pTagScrollArea->horizontalScrollBar())
			pBar->setValue(0);

		static_cast<qtractorTagScrollArea *>(m_pTagScrollArea)->updateArrows();
	} else {
		m_pTagScrollArea->hide();
		m_pTagLeftBtn->hide();
		m_pTagRightBtn->hide();

		if (iRowCount == 0) {
			m_pTagInfoLabel->setText(
				tr("Info: No plugins match the current search."));
		} else if (!bAnyTagInRows) {
			m_pTagInfoLabel->setText(
				tr("Info: Rescan plugins to populate tags."));
		} else if (iRowCount < 5) {
			m_pTagInfoLabel->setText(
				tr("Info: All available tags applied."));
		} else {
			m_pTagInfoLabel->setText(
				tr("Info: Use the search box to narrow down results."));
		}
		m_pTagInfoLabel->show();
	}
}


void qtractorPluginSelectForm::tagClicked (void)
{
	QPushButton *pBtn = qobject_cast<QPushButton *>(QObject::sender());
	if (pBtn == nullptr)
		return;

	const QString sTagToken = "#" + pBtn->property("tag").toString();
	QLineEdit *pLineEdit = m_ui.PluginSearchComboBox->lineEdit();
	if (pLineEdit == nullptr)
		return;

	QString sCurrent = pLineEdit->text();
	if (!sCurrent.isEmpty() && !sCurrent.endsWith(' '))
		sCurrent += ' ';
	sCurrent += sTagToken + ' ';

	pLineEdit->setText(sCurrent);
	pLineEdit->setFocus();
	pLineEdit->deselect();
	pLineEdit->setCursorPosition(sCurrent.length());

	if (qtractorOptions *pOptions = qtractorOptions::getInstance())
		pOptions->saveComboBoxHistory(m_ui.PluginSearchComboBox);

}

void qtractorPluginSelectForm::scrollTagsLeft (void)
{
	if (m_pTagScrollArea) {
		if (QScrollBar *pBar = m_pTagScrollArea->horizontalScrollBar())
			pBar->setValue(pBar->value() - 120);
	}
}

void qtractorPluginSelectForm::scrollTagsRight (void)
{
	if (m_pTagScrollArea) {
		if (QScrollBar *pBar = m_pTagScrollArea->horizontalScrollBar())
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
	QAction *pActPinned  = menu.addAction(pluginWeightIcon(2), tr("Pinned"));
	QAction *pActRegular = menu.addAction(pluginWeightIcon(1), tr("Regular"));
	QAction *pActBenched = menu.addAction(pluginWeightIcon(0), tr("Benched"));

	pActPinned->setCheckable(true);
	pActRegular->setCheckable(true);
	pActBenched->setCheckable(true);

	pActPinned->setChecked(iCurrentWeight == 2);
	pActRegular->setChecked(iCurrentWeight == 1);
	pActBenched->setChecked(iCurrentWeight == 0);

	QAction *pSelected = menu.exec(
		m_ui.PluginListView->viewport()->mapToGlobal(pos));
	if (pSelected == nullptr)
		return;

	int iNewWeight = 1;
	if (pSelected == pActPinned)
		iNewWeight = 2;
	else if (pSelected == pActBenched)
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
			pOptions->setPluginWeight(sKey, iNewWeight);
		}
	}

	m_ui.PluginListView->setSortingEnabled(bSorting);
}

// end of qtractorPluginSelectForm.cpp
