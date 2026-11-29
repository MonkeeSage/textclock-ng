// SPDX-License-Identifier: MIT
#pragma once

#include "options.h"
#include "timeformatter.h"

#include <QTimer>
#include <QWidget>

class ClockWidget : public QWidget {
  Q_OBJECT

public:
  explicit ClockWidget(const Options &options, QWidget *parent = nullptr);

protected:
  void paintEvent(QPaintEvent *event) override;
  void keyPressEvent(QKeyEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;

private:
  void tick();
  void scheduleNextTick();

  TimeFormatter m_formatter;
  QColor m_fgColor;
  QColor m_bgColor;
  QColor m_borderColor;
  int m_borderSize; // 0: no border
  QString m_text;
  QTimer m_timer;
};
