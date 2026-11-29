// SPDX-License-Identifier: MIT
#pragma once

#include <QDateTime>
#include <QString>

// Formats times with either a strftime(3) format (if the format contains
// '%') or a Qt QDateTime format string, using the current locale.
class TimeFormatter {
public:
  enum class Syntax { Qt, Strftime };

  explicit TimeFormatter(QString format);

  // Formats `dateTime` in its own time zone: local time, or whatever zone
  // it was converted to with QDateTime::toTimeZone().
  QString format(const QDateTime &dateTime) const;

  Syntax syntax() const { return m_syntax; }

  // True if the output changes from second to second, i.e. the clock
  // needs to be redrawn every second rather than every minute.
  bool showsSeconds() const { return m_showsSeconds; }

private:
  QString formatStrftime(const QDateTime &dateTime) const;

  QString m_format;
  QByteArray m_strftimeFormat; // locale-encoded copy for strftime
  Syntax m_syntax;
  bool m_showsSeconds;
};
