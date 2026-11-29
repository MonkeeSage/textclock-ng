// SPDX-License-Identifier: MIT
#include "clockwidget.h"

#include <QDateTime>
#include <QFontMetrics>
#include <QHelpEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QToolTip>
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

QList<ClockZone> rowZones(const Options &options) {
  // No --multi-tz: one row in local time.
  return options.zones.isEmpty() ? QList<ClockZone>{ClockZone{}}
                                 : options.zones;
}

QString rowText(const TimeFormatter &formatter, const ClockZone &zone,
                bool labelled, const QDateTime &now) {
  const QDateTime converted = zone.convert(now);
  const QString text = formatter.format(converted);
  return labelled ? zone.decorate(text, converted) : text;
}

} // namespace

QFont clockFont(const Options &options) {
  QFont font(options.fontFamily);
  font.setStyleHint(QFont::Monospace);
  font.setPixelSize(options.fontSize);
  font.setBold(options.bold);
  return font;
}

void fitToRows(Options &options) {
  if (options.zones.isEmpty()) {
    return;
  }
  const QFontMetrics metrics(clockFont(options));
  const int rows = static_cast<int>(options.zones.size());
  if (!options.heightRequested) {
    options.height += (rows - 1) * metrics.lineSpacing();
  }
  if (!options.widthRequested) {
    // Row lengths vary with the date (day and month names, DST labels),
    // so measure every weekday in every month, morning and evening.
    const TimeFormatter formatter(options.timeFormat);
    const int year = QDate::currentDate().year();
    int widest = 0;
    for (int month = 1; month <= 12; ++month) {
      for (int day = 1; day <= 7; ++day) {
        for (int hour : {10, 22}) {
          const QDateTime sample(QDate(year, month, day), QTime(hour, 58, 58),
                                 QTimeZone::UTC);
          for (const ClockZone &zone : options.zones) {
            widest = std::max(widest, metrics.horizontalAdvance(rowText(
                                          formatter, zone, true, sample)));
          }
        }
      }
    }
    const int border = options.border ? options.borderSize : 0;
    options.width = std::max(options.width, widest + 2 * (textMargin + border));
  }
}

ClockWidget::ClockWidget(const Options &options, QWidget *parent)
    : QWidget(parent), m_formatter(options.timeFormat),
      m_fgColor(options.fgColor), m_bgColor(options.bgColor),
      m_borderColor(options.borderColor.value_or(options.fgColor)),
      m_borderSize(options.border ? options.borderSize : 0),
      m_zones(rowZones(options)), m_labelRows(!options.zones.isEmpty()) {
  setFixedSize(options.width, options.height);
  if (options.tooltip) {
    m_tooltipFormatter.emplace(options.tooltipFormat);
  }

  setFont(clockFont(options));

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
  const QDateTime now = QDateTime::currentDateTime();
  QStringList rows;
  for (const ClockZone &zone : m_zones) {
    rows << rowText(m_formatter, zone, m_labelRows, now);
  }
  if (rows != m_rows) {
    m_rows = rows;
    update();
    // Keep an open tooltip current too. It refreshes at the clock's own
    // rate, so seconds in the tooltip only tick if the clock shows them.
    if (m_tooltipFormatter && QToolTip::isVisible() && underMouse()) {
      showToolTip(m_tooltipPos, m_tooltipRow);
    }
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

bool ClockWidget::event(QEvent *event) {
  if (event->type() == QEvent::ToolTip) {
    // Format on demand rather than via setToolTip(), so the text is
    // current whenever it appears.
    if (m_tooltipFormatter) {
      const auto *help = static_cast<QHelpEvent *>(event);
      showToolTip(help->globalPos(), rowAt(help->pos()));
    }
    return true;
  }
  return QWidget::event(event);
}

void ClockWidget::showToolTip(const QPoint &globalPos, int row) {
  m_tooltipPos = globalPos;
  m_tooltipRow = row;
  // The hovered row's zone. The tooltip format is used as is, since the
  // default already names the zone.
  const QDateTime now = m_zones.at(row).convert(QDateTime::currentDateTime());
  QToolTip::showText(globalPos, m_tooltipFormatter->format(now), this);
}

QRect ClockWidget::rowRect(int row) const {
  // Split the area inside the border evenly between the rows.
  const QRect inner =
      rect().adjusted(m_borderSize, m_borderSize, -m_borderSize, -m_borderSize);
  const auto count = static_cast<int>(m_zones.size());
  const int top = inner.top() + inner.height() * row / count;
  const int bottom = inner.top() + inner.height() * (row + 1) / count;
  return QRect(inner.left(), top, inner.width(), bottom - top);
}

int ClockWidget::rowAt(const QPoint &pos) const {
  for (int row = 0; row < m_zones.size(); ++row) {
    if (pos.y() < rowRect(row).bottom() + 1) {
      return row;
    }
  }
  return static_cast<int>(m_zones.size()) - 1;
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
  for (int row = 0; row < m_rows.size(); ++row) {
    painter.drawText(rowRect(row).adjusted(textMargin, 0, -textMargin, 0),
                     Qt::AlignLeft | Qt::AlignVCenter, m_rows.at(row));
  }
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
