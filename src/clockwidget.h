// SPDX-License-Identifier: MIT
#pragma once

#include "options.h"
#include "timeformatter.h"

#include <QPoint>
#include <QTimer>
#include <QWidget>

#include <optional>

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
  void showToolTip(const QPoint &globalPos);

  TimeFormatter m_formatter;
  std::optional<TimeFormatter> m_tooltipFormatter; // unset: no tooltip
  QPoint m_tooltipPos; // where the visible tooltip was shown
  QColor m_fgColor;
  QColor m_bgColor;
  QColor m_borderColor;
  int m_borderSize; // 0: no border
  QString m_text;
  QTimer m_timer;
};
