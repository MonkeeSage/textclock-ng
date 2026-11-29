// SPDX-License-Identifier: MIT
#pragma once

#include <QDateTime>
#include <QList>
#include <QString>
#include <QTimeZone>

#include <optional>

// One row of a multi-zone clock.
struct ClockZone {
  std::optional<QTimeZone> zone; // nullopt: the system's local time
  QString label;                 // empty: the zone's abbreviation

  // `dateTime` converted to this zone.
  QDateTime convert(const QDateTime &dateTime) const;
  // The label to show for a time already converted with convert(). Without
  // an explicit label this follows DST, e.g. CST in winter, CDT in summer.
  QString labelAt(const QDateTime &converted) const;
  // `text` with the label appended in parentheses.
  QString decorate(const QString &text, const QDateTime &converted) const;

  friend bool operator==(const ClockZone &a, const ClockZone &b) {
    return a.zone == b.zone && a.label == b.label;
  }
};

// Parses a comma-separated list of "[LABEL=]ZONE" entries, where ZONE is an
// IANA name (Asia/Bangkok), a UTC offset (UTC+7), "local", or an
// abbreviation of the local zone (e.g. CST when the system is on US
// Central time). On error returns false, sets `error` and leaves `zones`
// untouched.
bool parseZones(const QString &text, QList<ClockZone> &zones, QString &error);
