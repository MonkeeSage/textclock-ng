// SPDX-License-Identifier: MIT
#pragma once

#include "options.h"
#include "timeformatter.h"

#include <QFont>
#include <QList>
#include <QPoint>
#include <QStringList>
#include <QTimer>
#include <QWidget>

#include <optional>

// The font the clock is drawn with.
QFont clockFont(const Options &options);

// With --multi-tz, grows the window (unless --width / --height were given)
// so every row fits: one extra line per zone after the first, and wide
// enough for the longest row, labels included. Call before placing the
// window, since placement depends on the size.
void fitToRows(Options &options);

class ClockWidget : public QWidget {
  Q_OBJECT

public:
  explicit ClockWidget(const Options &options, QWidget *parent = nullptr);

protected:
  bool event(QEvent *event) override;
  void paintEvent(QPaintEvent *event) override;
  void keyPressEvent(QKeyEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;

private:
  void tick();
  void scheduleNextTick();
  QRect rowRect(int row) const;
  int rowAt(const QPoint &pos) const;
  void showToolTip(const QPoint &globalPos, int row);

  TimeFormatter m_formatter;
  std::optional<TimeFormatter> m_tooltipFormatter; // unset: no tooltip
  QPoint m_tooltipPos;  // where the visible tooltip was shown...
  int m_tooltipRow = 0; // ...and for which row
  QColor m_fgColor;
  QColor m_bgColor;
  QColor m_borderColor;
  int m_borderSize;         // 0: no border
  QList<ClockZone> m_zones; // one per row
  bool m_labelRows;         // append "(zone)" to each row
  QStringList m_rows;
  QTimer m_timer;
};
