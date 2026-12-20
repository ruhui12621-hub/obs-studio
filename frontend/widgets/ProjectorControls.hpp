// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "OBSProjector.hpp"
#include <QCryptographicHash>
#include <QDir>
#include <QLocalSocket>
#include <QMouseEvent>
#include <QPainter>
#include <QTimer>
#include <QtEndian>

namespace {
QString controllerPipe()
{
	const auto user = QCryptographicHash::hash(QDir::homePath().toUtf8(), QCryptographicHash::Sha256).toHex();
	return QStringLiteral("ChiakiForge.Projector.v1.") + QString::fromLatin1(user);
}

// Separate, input-transparent tool window above the native Direct3D display.
// The projector receives all mouse events, including releases outside the bar.
class ProjectorBar final : public QWidget {
public:
	explicit ProjectorBar(QWidget *owner)
		: QWidget(owner, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus |
					 Qt::WindowTransparentForInput)
	{
		setAttribute(Qt::WA_TranslucentBackground);
		setAttribute(Qt::WA_ShowWithoutActivating);
		setAttribute(Qt::WA_TransparentForMouseEvents);
		setAttribute(Qt::WA_QuitOnClose, false);
	}

	int hovered = -1;
	int pressed = -1;
	QRect button(int i) const
	{
		const int span = (width() - 16) / 4;
		return QRect(10 + i * span, 9, span - 4, height() - 18);
	}
	int hit(QPoint global) const
	{
		for (int i = 0; i < 4; ++i)
			if (button(i).contains(mapFromGlobal(global)))
				return i;
		return -1;
	}

protected:
	void paintEvent(QPaintEvent *) override
	{
		QPainter p(this);
		p.setRenderHint(QPainter::Antialiasing);
		p.setPen(QColor(255, 255, 255, 65));
		p.setBrush(QColor(13, 19, 31, 215));
		p.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 26, 26);
		const char *labels[] = {"Create", "PS", "Touchpad", "Options"};
		for (int i = 0; i < 4; ++i) {
			QRect box = button(i);
			p.setPen(Qt::NoPen);
			p.setBrush(pressed == i ? QColor(42, 112, 237) : hovered == i ? QColor(74, 92, 124)
							: i == 1 ? QColor(38, 77, 146) : QColor(255, 255, 255, 18));
			p.drawRoundedRect(box, 18, 18);
			QFont face = font();
			face.setPixelSize(i == 1 ? 18 : 14);
			face.setBold(i == 1);
			p.setFont(face);
			p.setPen(Qt::white);
			p.drawText(box, Qt::AlignCenter, QString::fromLatin1(labels[i]));
		}
	}
};

class ProjectorControls final : public QObject {
	OBSProjector *view;
	ProjectorBar *bar;
	QLocalSocket pipe;
	QTimer retry, idle, heartbeat;
	bool online = false;
	bool tracking = false;
	char held = 0;
	QPointF last;

	bool eligible() const
	{
		return view->isVisible() && view->isFullScreen() && !view->isMinimized() && view->GetMonitor() >= 0;
	}

	QRectF videoRect() const
	{
		OBSSource src = view->GetSource();
		obs_video_info info{};
		if (!src)
			obs_get_video_info(&info);
		QSizeF size(src ? obs_source_get_width(src) : info.base_width,
			    src ? obs_source_get_height(src) : info.base_height);
		if (size.isEmpty())
			return QRectF(view->rect());
		size.scale(QSizeF(view->size()), Qt::KeepAspectRatio);
		return QRectF((view->width() - size.width()) / 2, (view->height() - size.height()) / 2,
			      size.width(), size.height());
	}

	// A complete state per frame: opcode and two normalized little-endian uint16 coordinates.
	void sendState()
	{
		if (!online)
			return;
		char packet[5] = {held, 0, 0, 0, 0};
		if (held == 'T') {
			const QRectF r = videoRect();
			if (r.isEmpty())
				return;
			auto axis = [](double v) { return quint16(qRound(qBound(0.0, v, 1.0) * 65535.0)); };
			qToLittleEndian(axis((last.x() - r.left()) / r.width()), packet + 1);
			qToLittleEndian(axis((last.y() - r.top()) / r.height()), packet + 3);
		}
		if (pipe.bytesToWrite() > 8192 || pipe.write(packet, 5) != 5)
			pipe.abort();
	}

	void releaseInput()
	{
		heartbeat.stop();
		bar->pressed = -1;
		bar->update();
		if (held) {
			held = 0;
			sendState();
		}
	}

	void hideBar()
	{
		idle.stop();
		bar->hide();
		if (online && eligible())
			view->setCursor(Qt::BlankCursor);
	}

	void reset()
	{
		releaseInput();
		hideBar();
		if (online) {
			online = false;
			view->setMouseTracking(tracking);
			view->SetHideCursor();
		}
	}

	void poll()
	{
		if (!eligible()) {
			reset();
			pipe.abort();
			retry.stop();
		} else if (pipe.state() == QLocalSocket::UnconnectedState) {
			if (!retry.isActive())
				retry.start();
			pipe.connectToServer(controllerPipe());
		}
	}

	void reveal(QPoint global)
	{
		view->setCursor(Qt::ArrowCursor);
		const int w = qMin(464, view->width() - 16);
		bar->resize(w, 62);
		bar->move(view->mapToGlobal(QPoint((view->width() - w) / 2, view->height() - 98)));
		if (!bar->isVisible())
			bar->show();
		bar->hovered = bar->hit(global);
		bar->update();
		idle.start();
	}

protected:
	bool eventFilter(QObject *, QEvent *event) override
	{
		const auto type = event->type();
		if (type == QEvent::Show || type == QEvent::WindowStateChange) {
			QTimer::singleShot(0, this, [this] { poll(); });
		}
		if (type == QEvent::Hide || type == QEvent::Close || !eligible()) {
			retry.stop();
			if (online)
				reset();
			if (pipe.state() != QLocalSocket::UnconnectedState)
				pipe.abort();
			return false;
		}
		if (!online)
			return false;
		if (type == QEvent::WindowDeactivate || type == QEvent::UngrabMouse || type == QEvent::Resize ||
		    type == QEvent::Move) {
			releaseInput();
			hideBar();
			return false;
		}
		if (type != QEvent::MouseMove && type != QEvent::MouseButtonPress &&
		    type != QEvent::MouseButtonDblClick && type != QEvent::MouseButtonRelease)
			return false;
		auto *mouse = static_cast<QMouseEvent *>(event);
		if (type != QEvent::MouseMove && mouse->button() != Qt::LeftButton) {
			if (type == QEvent::MouseButtonPress) {
				releaseInput();
				hideBar();
				view->setCursor(Qt::ArrowCursor);
			}
			return false;
		}
		const QPoint global = mouse->globalPosition().toPoint();
		const bool onBar = bar->isVisible() && bar->geometry().contains(global);
		last = mouse->position();
		reveal(global);
		if (type == QEvent::MouseButtonRelease) {
			releaseInput();
		} else if (type == QEvent::MouseMove) {
			if (!(mouse->buttons() & Qt::LeftButton) && held)
				releaseInput();
			else if (held == 'T')
				sendState();
		} else {
			releaseInput();
			if (onBar) {
				bar->pressed = bar->hovered;
				if (bar->pressed >= 0)
					held = "SPCO"[bar->pressed];
			} else if (videoRect().contains(last)) {
				held = 'T';
			}
			if (held) {
				heartbeat.start();
				sendState();
			}
		}
		return true;
	}

public:
	explicit ProjectorControls(OBSProjector *owner) : QObject(owner), view(owner), bar(new ProjectorBar(owner))
	{
		retry.setInterval(1000);
		idle.setInterval(3000);
		idle.setSingleShot(true);
		heartbeat.setInterval(250);
		connect(&retry, &QTimer::timeout, this, [this] { poll(); });
		connect(&idle, &QTimer::timeout, this, [this] {
			if (held) idle.start();
			else hideBar();
		});
		connect(&heartbeat, &QTimer::timeout, this, [this] { sendState(); });
		connect(&pipe, &QLocalSocket::disconnected, this, [this] {
			reset();
			if (eligible())
				retry.start();
		});
		connect(&pipe, &QLocalSocket::readyRead, this, [this] {
			if (online || pipe.bytesAvailable() < 3)
				return;
			if (!eligible() || pipe.read(3) != "CF1") {
				pipe.abort();
				return;
			}
			tracking = view->hasMouseTracking();
			retry.stop();
			online = true;
			view->setMouseTracking(true);
			hideBar();
		});
		view->installEventFilter(this);
	}
	~ProjectorControls() override
	{
		pipe.disconnect(this);
		pipe.abort();
	}
};
} // namespace
