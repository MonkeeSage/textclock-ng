// SPDX-License-Identifier: MIT
#include "clockwidget.h"

#include <QDateTime>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QWindow>

#include <algorithm>

namespace {

// Horizontal padding between the window edge and the text.
constexpr int textMargin = 10;

// Upper bound on how long we sleep between checks. Timers run on the
// monotonic clock, which doesn't advance during suspend and doesn't follow
// wall clock changes (NTP, timezone, DST), so we re-check at least this
// often to keep a stale time from being shown for up to a minute.
constexpr int maxTickIntervalMs = 5000;

// Fire slightly after the boundary so we never land just before it.
constexpr int tickSlackMs = 5;

} // namespace

ClockWidget::ClockWidget(const Options &options, QWidget *parent)
    : QWidget(parent), m_formatter(options.timeFormat),
      m_fgColor(options.fgColor), m_bgColor(options.bgColor),
      m_borderColor(options.borderColor.value_or(options.fgColor)),
      m_borderSize(options.border ? options.borderSize : 0) {
  setFixedSize(options.width, options.height);

  QFont font(options.fontFamily);
  font.setStyleHint(QFont::Monospace);
  font.setPixelSize(options.fontSize);
  font.setBold(options.bold);
  setFont(font);

  const bool translucent = m_bgColor.alpha() < 255 ||
                           (m_borderSize > 0 && m_borderColor.alpha() < 255);
  if (translucent) {
    setAttribute(Qt::WA_TranslucentBackground);
  } else {
    setAttribute(Qt::WA_OpaquePaintEvent);
  }

  m_timer.setSingleShot(true);
  m_timer.setTimerType(Qt::PreciseTimer);
  connect(&m_timer, &QTimer::timeout, this, &ClockWidget::tick);
  tick();
}

void ClockWidget::tick() {
  const QString text = m_formatter.format(QDateTime::currentDateTime());
  if (text != m_text) {
    m_text = text;
    update();
  }
  scheduleNextTick();
}

void ClockWidget::scheduleNextTick() {
  const QTime now = QTime::currentTime();
  const int msIntoPeriod = m_formatter.showsSeconds()
                               ? now.msec()
                               : now.second() * 1000 + now.msec();
  const int period = m_formatter.showsSeconds() ? 1000 : 60 * 1000;
  const int untilBoundary = period - msIntoPeriod + tickSlackMs;
  m_timer.start(std::min(untilBoundary, maxTickIntervalMs));
}

void ClockWidget::paintEvent(QPaintEvent * /*event*/) {
  QPainter painter(this);
  if (testAttribute(Qt::WA_TranslucentBackground)) {
    painter.setCompositionMode(QPainter::CompositionMode_Source);
  }
  // The border is drawn inside the window edge; Source composition (when
  // translucent) makes the inner fill replace the border pixels rather than
  // blend with them.
  const QRect inner =
      rect().adjusted(m_borderSize, m_borderSize, -m_borderSize, -m_borderSize);
  if (m_borderSize > 0) {
    painter.fillRect(rect(), m_borderColor);
  }
  painter.fillRect(inner, m_bgColor);
  painter.setCompositionMode(QPainter::CompositionMode_SourceOver);

  painter.setPen(m_fgColor);
  painter.drawText(inner.adjusted(textMargin, 0, -textMargin, 0),
                   Qt::AlignLeft | Qt::AlignVCenter, m_text);
}

void ClockWidget::keyPressEvent(QKeyEvent *event) {
  switch (event->key()) {
  case Qt::Key_Escape:
  case Qt::Key_Q:
    close();
    return;
  default:
    QWidget::keyPressEvent(event);
  }
}

void ClockWidget::mousePressEvent(QMouseEvent *event) {
  // The window has no title bar, so let the user drag it from anywhere.
  // Works on X11 and xdg-shell Wayland; a no-op for layer-shell surfaces.
  if (event->button() == Qt::LeftButton && windowHandle() != nullptr &&
      windowHandle()->startSystemMove()) {
    event->accept();
    return;
  }
  QWidget::mousePressEvent(event);
}
