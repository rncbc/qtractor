// qtractorMidiEditView.h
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

#ifndef __qtractorMidiEditView_h
#define __qtractorMidiEditView_h

#include "qtractorScrollView.h"

#include "qtractorCtlEvent.h"
#include "qtractorMidiEvent.h"

#include <QPixmap>
#include <QBrush>


// Forward declarations.
class qtractorMidiEditor;
class qtractorMidiSequence;

class QResizeEvent;
class QMouseEvent;
class QKeyEvent;

class QToolButton;


//----------------------------------------------------------------------------
// qtractorMidiEditView -- MIDI sequence main view widget.

class qtractorMidiEditView : public qtractorScrollView
{
	Q_OBJECT

public:

	// Constructor.
	qtractorMidiEditView(qtractorMidiEditor *pEditor, QWidget *pParent);
	// Destructor.
	~qtractorMidiEditView();

	// Update sequence view content height.
	void updateContentsHeight();
	// Update sequence view content width.
	void updateContentsWidth(int iContentsWidth = 0);

	// Contents update overloaded methods.
	void updateContents(const QRect& rect);
	void updateContents();

	// Current event selection accessors.
	void setEventType(qtractorMidiEvent::EventType eventType);
	qtractorMidiEvent::EventType eventType() const;

	// Single note-on/off handlers.
	void dragNoteOn(int iNote, int iVelocity = 1);
	void dragNoteOff();

	// MIDI input note-on/off handlers.
	void midiNoteOn(int iNote, int iVelocity = 1);
	void midiNoteOff(int iNote);
	void midiNotesClear();

protected:

	// Virtual size hint.
	QSize sizeHint() const { return QSize(480, 240); }

	// Scrollbar/tools layout management.
	void setVBarGeometry(QScrollBar& vbar,
		int x, int y, int w, int h);

	// Resize event handler.
	void resizeEvent(QResizeEvent *pResizeEvent);

	// Draw the track view events.
	void drawEvents(QPainter& painter, int dx, int dy,
		qtractorMidiSequence *pSeq, unsigned long t0,
		unsigned long iTickStart, unsigned long iTickEnd,
		unsigned long iTickEnd2, bool bDrumMode,
		const QColor& fore, const QColor& back, int alpha = 255);

	// Draw the track view
	void drawContents(QPainter& painter, const QRect& rect);

	// Focus lost event.
	void focusOutEvent(QFocusEvent *pFocusEvent);

	// Keyboard event handler (made public explicitly).
	void keyPressEvent(QKeyEvent *pKeyEvent);

	// Handle item selection with mouse.
	void mousePressEvent(QMouseEvent *pMouseEvent);
	void mouseMoveEvent(QMouseEvent *pMouseEvent);
	void mouseReleaseEvent(QMouseEvent *pMouseEvent);

	// Handle zoom with mouse wheel.
	void wheelEvent(QWheelEvent *pWheelEvent);

	// Trap for help/tool-tip and leave events.
	bool eventFilter(QObject *pObject, QEvent *pEvent);

protected slots:

	// To have track view in sync with track list.
	void contentsXMovingSlot(int cx, int cy);
	void contentsYMovingSlot(int cx, int cy);

	// (Re)create the complete track view pixmap.
	void updatePixmap(int cx, int cy);


private:
    struct Note {
        int   id = -1;
        int   velocity = -1;
        QRect rect;

        bool operator==(const Note& other) const {
            return id == other.id;
        }
    };

	// The logical parent binding.
	qtractorMidiEditor *m_pEditor;

	// Local zoom control widgets.
	QToolButton *m_pVzoomIn;
	QToolButton *m_pVzoomOut;
	QToolButton *m_pVzoomReset;

	// Local double-buffering pixmap.
	QPixmap m_pixmap;

	// Current selection holder.
	qtractorMidiEvent::EventType m_eventType;

	// Optional edge-shadow gradient brushes.
	QBrush m_gradLeft;
	QBrush m_gradRight;

	// The current note being keyed on.
	int    m_iNoteOn;
	int    m_iNoteVel;
	QRect  m_rectNote;

	// List of MIDI input notes for showing highlight.
    QList<Note> m_midiNotes;
};


#endif  // __qtractorMidiEditView_h


// end of qtractorMidiEditView.h
