// SPDX-License-Identifier: MIT
#include "timezones.h"

#include <QStringList>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

// Times in January and July, to catch both standard and daylight time
// abbreviations in either hemisphere.
QList<QDateTime> seasonalSamples() {
  const int year = QDate::currentDate().year();
  return {QDateTime(QDate(year, 1, 15), QTime(12, 0), QTimeZone::UTC),
          QDateTime(QDate(year, 7, 15), QTime(12, 0), QTimeZone::UTC)};
}

bool usesAbbreviation(const QTimeZone &zone, const QString &abbreviation) {
  for (const QDateTime &when : seasonalSamples()) {
    if (zone.abbreviation(when) == abbreviation) {
      return true;
    }
  }
  return false;
}

// Up to `limit` geographic zones that use `abbreviation`, for error hints.
QStringList zonesUsing(const QString &abbreviation, int limit) {
  static const QStringList regions = {
      u"Africa/"_s, u"America/"_s,  u"Antarctica/"_s,
      u"Asia/"_s,   u"Atlantic/"_s, u"Australia/"_s,
      u"Europe/"_s, u"Indian/"_s,   u"Pacific/"_s};
  QStringList matches;
  for (const QByteArray &id : QTimeZone::availableTimeZoneIds()) {
    const QString name = QString::fromLatin1(id);
    const bool geographic =
        std::any_of(regions.cbegin(), regions.cend(),
                    [&](const QString &r) { return name.startsWith(r); });
    if (geographic && usesAbbreviation(QTimeZone(id), abbreviation)) {
      matches << name;
      if (matches.size() == limit) {
        break;
      }
    }
  }
  return matches;
}

bool parseZone(const QString &name, ClockZone &result, QString &error) {
  if (name.compare(u"local"_s, Qt::CaseInsensitive) == 0) {
    result.zone.reset();
    return true;
  }
  const QTimeZone zone(name.toLatin1());
  if (zone.isValid()) {
    result.zone = zone;
    return true;
  }
  // Abbreviations are ambiguous (CST is US Central, China and Cuba), so
  // only accept the one the user is most likely to mean: their own.
  if (usesAbbreviation(QTimeZone::systemTimeZone(), name)) {
    result.zone.reset();
    return true;
  }

  error = u"Unknown time zone '%1' in --multi-tz. Use an IANA name, "
          "optionally with a label, e.g. 'THA=Asia/Bangkok'"_s.arg(name);
  const QStringList candidates = zonesUsing(name, 4);
  if (!candidates.isEmpty()) {
    error += u"; '%1' is used by %2, ..."_s.arg(name, candidates.join(u", "_s));
  }
  return false;
}

} // namespace

QDateTime ClockZone::convert(const QDateTime &dateTime) const {
  return zone ? dateTime.toTimeZone(*zone) : dateTime.toLocalTime();
}

QString ClockZone::labelAt(const QDateTime &converted) const {
  return label.isEmpty() ? converted.timeZoneAbbreviation() : label;
}

QString ClockZone::decorate(const QString &text,
                            const QDateTime &converted) const {
  return u"%1 (%2)"_s.arg(text, labelAt(converted));
}

bool parseZones(const QString &text, QList<ClockZone> &zones, QString &error) {
  QList<ClockZone> result;
  for (const QString &rawEntry : text.split(u',')) {
    const QString entry = rawEntry.trimmed();
    if (entry.isEmpty()) {
      error = u"Empty time zone in --multi-tz '%1'"_s.arg(text);
      return false;
    }
    ClockZone zone;
    QString name = entry;
    const qsizetype equals = entry.indexOf(u'=');
    if (equals >= 0) {
      zone.label = entry.left(equals).trimmed();
      name = entry.mid(equals + 1).trimmed();
      if (zone.label.isEmpty() || name.isEmpty()) {
        error = u"Expected LABEL=ZONE in --multi-tz, got '%1'"_s.arg(entry);
        return false;
      }
    }
    if (!parseZone(name, zone, error)) {
      return false;
    }
    result << zone;
  }
  zones = result;
  return true;
}
