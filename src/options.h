// SPDX-License-Identifier: MIT
#pragma once

#include "timezones.h"

#include <QColor>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

struct Options {
  QColor fgColor = QColor::fromRgba(0xFF3F51B5);
  QColor bgColor = QColor::fromRgba(0xFF000000);
  int width = 170;
  int height = 40;
  int xpos = 0;
  int ypos = 0;
  bool relativePos = false; // negative x/ypos count from right/bottom
  QString timeFormat = QStringLiteral("ddd MMM dd hh:mm AP");
  // One row per zone, each labelled. Empty: a single unlabelled row in
  // local time.
  QList<ClockZone> zones;
  bool tooltip = true;
  // e.g. "Friday, March 1, 2024 3:04 PM (CST)"
  QString tooltipFormat = QStringLiteral("dddd, MMMM d, yyyy h:mm AP (t)");
  QString fontFamily = QStringLiteral("Cascadia Mono");
  int fontSize = 13; // pixels
  bool bold = true;
  bool onTop = true;
  bool skipTaskbar = false;
  bool isDock = false;
  bool border = false;
  std::optional<QColor> borderColor; // unset: same as fgColor
  int borderSize = 2;                // pixels
  bool layerShell = true;     // only meaningful with TEXTCLOCK_HAVE_LAYER_SHELL
  bool singleInstance = true; // exit if another instance is running

  // Whether the user asked for these explicitly, so we only warn about
  // unsupported features the user actually requested.
  bool positionRequested = false;
  bool widthRequested = false; // otherwise grown to fit --multi-tz rows
  bool heightRequested = false;
  bool onTopRequested = false;
};

struct ParseResult {
  enum class Status { Ok, Error, Help, Version };
  Status status = Status::Ok;
  QString message; // help text, version string or error message
};

// Parses command line arguments (arguments[0] is the program name) into
// options. Does not print or exit; the caller handles the result.
ParseResult parseOptions(const QStringList &arguments, Options &options);

// Parses "0xAARRGGBB", "0xRRGGBB", "#AARRGGBB", "#RRGGBB" or an SVG color
// name. Returns nullopt if the string isn't a valid color.
std::optional<QColor> parseColor(const QString &text);
