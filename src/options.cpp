// SPDX-License-Identifier: MIT
#include "options.h"

#include <QCommandLineParser>
#include <QCoreApplication>

#include <climits>

using namespace Qt::StringLiterals;

namespace {

QString colorToString(const QColor &color) {
  return u"0x"_s +
         QString::number(color.rgba(), 16).rightJustified(8, u'0').toUpper();
}

// Adds a --name / --no-name pair. Use flagValue() to read the result.
void addFlag(QCommandLineParser &parser, const QString &name,
             const QString &description, bool defaultValue) {
  parser.addOption(QCommandLineOption(
      name, u"%1 (default: %2)"_s.arg(description,
                                      defaultValue ? u"on"_s : u"off"_s)));
  parser.addOption(
      QCommandLineOption(u"no-"_s + name, u"Disable --%1"_s.arg(name)));
}

// The last of --name / --no-name on the command line wins.
bool flagValue(const QCommandLineParser &parser, const QString &name,
               bool defaultValue) {
  const QString negated = u"no-"_s + name;
  bool value = defaultValue;
  for (const QString &seen : parser.optionNames()) {
    if (seen == name) {
      value = true;
    } else if (seen == negated) {
      value = false;
    }
  }
  return value;
}

bool parseInt(const QCommandLineParser &parser, const QString &name,
              int minimum, int &out, QString &error) {
  if (!parser.isSet(name)) {
    return true;
  }
  bool ok = false;
  const int value = parser.value(name).toInt(&ok);
  if (!ok || value < minimum) {
    error = u"Invalid value for --%1: '%2' (expected an integer >= %3)"_s.arg(
        name, parser.value(name), QString::number(minimum));
    return false;
  }
  out = value;
  return true;
}

bool parseColorOption(const QCommandLineParser &parser, const QString &name,
                      QColor &out, QString &error) {
  if (!parser.isSet(name)) {
    return true;
  }
  const auto color = parseColor(parser.value(name));
  if (!color) {
    error = u"Invalid color for --%1: '%2'"_s.arg(name, parser.value(name));
    return false;
  }
  out = *color;
  return true;
}

} // namespace

std::optional<QColor> parseColor(const QString &text) {
  const QString trimmed = text.trimmed();
  if (trimmed.startsWith(u"0x"_s, Qt::CaseInsensitive)) {
    const QString hex = trimmed.mid(2);
    bool ok = false;
    const uint value = hex.toUInt(&ok, 16);
    if (!ok) {
      return std::nullopt;
    }
    if (hex.size() == 8) {
      return QColor::fromRgba(value);
    }
    if (hex.size() == 6) {
      return QColor::fromRgb(value);
    }
    return std::nullopt;
  }
  const QColor color = QColor::fromString(trimmed);
  if (!color.isValid()) {
    return std::nullopt;
  }
  return color;
}

ParseResult parseOptions(const QStringList &arguments, Options &options) {
  const Options defaults;

  QCommandLineParser parser;
  parser.setApplicationDescription(
      u"Shows the current time as text in a small window.\n"
      "Press q or Escape to quit; drag with the left mouse button to move."_s);
  const QCommandLineOption helpOption = parser.addHelpOption();
  const QCommandLineOption versionOption = parser.addVersionOption();

  const QString colorHelp =
      u"Color as 0xAARRGGBB, #AARRGGBB, #RRGGBB or a name (default: %1)"_s;
  parser.addOptions({
      {u"fg-color"_s,
       u"Text color. "_s + colorHelp.arg(colorToString(defaults.fgColor)),
       u"color"_s},
      {u"bg-color"_s,
       u"Background color. "_s + colorHelp.arg(colorToString(defaults.bgColor)),
       u"color"_s},
      {u"width"_s,
       u"Window width in pixels (default: %1)"_s.arg(defaults.width),
       u"pixels"_s},
      {u"height"_s,
       u"Window height in pixels (default: %1)"_s.arg(defaults.height),
       u"pixels"_s},
      {u"xpos"_s,
       u"Window X position (default: %1). X11 or layer-shell only."_s.arg(
           defaults.xpos),
       u"pixels"_s},
      {u"ypos"_s,
       u"Window Y position (default: %1). X11 or layer-shell only."_s.arg(
           defaults.ypos),
       u"pixels"_s},
      {u"time-format"_s,
       u"Time format. Formats containing '%' use strftime(3), otherwise "
       "Qt QDateTime format (default: \"%1\")"_s.arg(defaults.timeFormat),
       u"format"_s},
      {u"multi-tz"_s,
       u"Show one row per time zone, each labelled in parentheses. A "
       "comma-separated list of [LABEL=]ZONE, where ZONE is an IANA name, "
       "a UTC offset (UTC+7), 'local' or the local zone's abbreviation; "
       "e.g. 'UTC,CST,THA=Asia/Bangkok'"_s,
       u"zones"_s},
      {u"tooltip-format"_s,
       u"Tooltip format, same syntax as --time-format; implies --tooltip "
       "(default: \"%1\")"_s.arg(defaults.tooltipFormat),
       u"format"_s},
      {u"font"_s,
       u"Font family; falls back to the system monospace font "
       "(default: \"%1\")"_s.arg(defaults.fontFamily),
       u"family"_s},
      {u"font-size"_s,
       u"Font size in pixels (default: %1)"_s.arg(defaults.fontSize),
       u"pixels"_s},
      {u"border-color"_s,
       u"Border color; implies --border. "_s +
           colorHelp.arg(u"same as --fg-color"_s),
       u"color"_s},
      {u"border-size"_s,
       u"Border width in pixels; implies --border (default: %1)"_s.arg(
           defaults.borderSize),
       u"pixels"_s},
  });
  addFlag(parser, u"border"_s, u"Draw a border around the window"_s,
          defaults.border);
  addFlag(parser, u"tooltip"_s, u"Show the time in a tooltip on hover"_s,
          defaults.tooltip);
  addFlag(parser, u"bold"_s, u"Use a bold font"_s, defaults.bold);
  addFlag(parser, u"on-top"_s, u"Keep the window above other windows"_s,
          defaults.onTop);
  addFlag(parser, u"skip-taskbar"_s,
          u"Keep the window out of the taskbar and pager; X11 only"_s,
          defaults.skipTaskbar);
  addFlag(parser, u"relative-pos"_s,
          u"Treat negative --xpos/--ypos as offsets from the right/bottom "
          "screen edge to the window's left/top edge"_s,
          defaults.relativePos);
  addFlag(parser, u"is-dock"_s,
          u"Mark the window as a dock (_NET_WM_WINDOW_TYPE_DOCK); X11 only"_s,
          defaults.isDock);
  addFlag(parser, u"single-instance"_s,
          u"Exit at once if textclock-ng is already running"_s,
          defaults.singleInstance);
#ifdef TEXTCLOCK_HAVE_LAYER_SHELL
  addFlag(parser, u"layer-shell"_s,
          u"On Wayland, use the layer-shell protocol for positioning and "
          "stacking"_s,
          defaults.layerShell);
#endif

  if (!parser.parse(arguments)) {
    return {ParseResult::Status::Error, parser.errorText()};
  }
  if (parser.isSet(helpOption)) {
    return {ParseResult::Status::Help, parser.helpText()};
  }
  if (parser.isSet(versionOption)) {
    return {ParseResult::Status::Version,
            u"%1 %2"_s.arg(QCoreApplication::applicationName(),
                           QCoreApplication::applicationVersion())};
  }
  if (!parser.positionalArguments().isEmpty()) {
    return {ParseResult::Status::Error,
            u"Unexpected argument: '%1'"_s.arg(
                parser.positionalArguments().constFirst())};
  }

  Options result;
  QString error;
  if (!parseColorOption(parser, u"fg-color"_s, result.fgColor, error) ||
      !parseColorOption(parser, u"bg-color"_s, result.bgColor, error) ||
      !parseInt(parser, u"width"_s, 1, result.width, error) ||
      !parseInt(parser, u"height"_s, 1, result.height, error) ||
      !parseInt(parser, u"xpos"_s, INT_MIN, result.xpos, error) ||
      !parseInt(parser, u"ypos"_s, INT_MIN, result.ypos, error) ||
      !parseInt(parser, u"font-size"_s, 1, result.fontSize, error) ||
      !parseInt(parser, u"border-size"_s, 1, result.borderSize, error)) {
    return {ParseResult::Status::Error, error};
  }
  if (parser.isSet(u"border-color"_s)) {
    QColor color;
    if (!parseColorOption(parser, u"border-color"_s, color, error)) {
      return {ParseResult::Status::Error, error};
    }
    result.borderColor = color;
  }

  if (parser.isSet(u"time-format"_s)) {
    result.timeFormat = parser.value(u"time-format"_s);
    if (result.timeFormat.isEmpty()) {
      return {ParseResult::Status::Error, u"--time-format must not be empty"_s};
    }
  }
  if (parser.isSet(u"multi-tz"_s) &&
      !parseZones(parser.value(u"multi-tz"_s), result.zones, error)) {
    return {ParseResult::Status::Error, error};
  }
  if (parser.isSet(u"tooltip-format"_s)) {
    result.tooltipFormat = parser.value(u"tooltip-format"_s);
    if (result.tooltipFormat.isEmpty()) {
      return {ParseResult::Status::Error,
              u"--tooltip-format must not be empty"_s};
    }
  }
  if (parser.isSet(u"font"_s)) {
    result.fontFamily = parser.value(u"font"_s);
  }

  result.bold = flagValue(parser, u"bold"_s, defaults.bold);
  // --border-color / --border-size imply --border, unless --no-border.
  result.border =
      flagValue(parser, u"border"_s,
                defaults.border || parser.isSet(u"border-color"_s) ||
                    parser.isSet(u"border-size"_s));
  // --tooltip-format implies --tooltip, unless --no-tooltip.
  result.tooltip =
      flagValue(parser, u"tooltip"_s,
                defaults.tooltip || parser.isSet(u"tooltip-format"_s));
  result.onTop = flagValue(parser, u"on-top"_s, defaults.onTop);
  result.skipTaskbar =
      flagValue(parser, u"skip-taskbar"_s, defaults.skipTaskbar);
  result.isDock = flagValue(parser, u"is-dock"_s, defaults.isDock);
  result.relativePos =
      flagValue(parser, u"relative-pos"_s, defaults.relativePos);
  result.singleInstance =
      flagValue(parser, u"single-instance"_s, defaults.singleInstance);
#ifdef TEXTCLOCK_HAVE_LAYER_SHELL
  result.layerShell = flagValue(parser, u"layer-shell"_s, defaults.layerShell);
#else
  result.layerShell = false;
#endif

  result.positionRequested = parser.isSet(u"xpos"_s) || parser.isSet(u"ypos"_s);
  result.widthRequested = parser.isSet(u"width"_s);
  result.heightRequested = parser.isSet(u"height"_s);
  result.onTopRequested = parser.isSet(u"on-top"_s) && result.onTop;

  options = result;
  return {};
}
