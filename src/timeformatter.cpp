// SPDX-License-Identifier: MIT
#include "timeformatter.h"

#include <QLocale>

#include <ctime>
#include <utility>
#include <vector>

using namespace Qt::StringLiterals;

TimeFormatter::TimeFormatter(QString format)
    : m_format(std::move(format)),
      m_syntax(m_format.contains(u'%') ? Syntax::Strftime : Syntax::Qt),
      m_showsSeconds(false) {
  if (m_syntax == Syntax::Strftime) {
    m_strftimeFormat = m_format.toLocal8Bit();
  }

  // Rather than looking for second-related format codes, format two times
  // within the same minute and see whether the output differs.
  const QDate date(2001, 2, 3);
  const QDateTime a(date, QTime(4, 5, 6));
  const QDateTime b(date, QTime(4, 5, 7));
  m_showsSeconds = this->format(a) != this->format(b);
}

QString TimeFormatter::format(const QDateTime &dateTime) const {
  if (m_syntax == Syntax::Strftime) {
    return formatStrftime(dateTime);
  }
  return QLocale().toString(dateTime, m_format);
}

namespace {

// Like localtime_r(), but for any zone Qt knows. Only the local zone can go
// through the C library; for the others we fill in the fields ourselves.
// tm_zone points into `abbreviation`, which must outlive `tm`.
void breakDown(const QDateTime &dateTime, QByteArray &abbreviation,
               std::tm &tm) {
  const QDate date = dateTime.date();
  const QTime time = dateTime.time();
  tm.tm_year = date.year() - 1900;
  tm.tm_mon = date.month() - 1;
  tm.tm_mday = date.day();
  tm.tm_hour = time.hour();
  tm.tm_min = time.minute();
  tm.tm_sec = time.second();
  tm.tm_wday = date.dayOfWeek() % 7; // Qt: Monday = 1 .. Sunday = 7
  tm.tm_yday = date.dayOfYear() - 1;
  tm.tm_isdst = dateTime.isDaylightTime() ? 1 : 0;
  abbreviation = dateTime.timeZoneAbbreviation().toLocal8Bit();
  // tm_gmtoff and tm_zone are in POSIX.1-2024, and in glibc, musl and the
  // BSDs long before that.
  tm.tm_gmtoff = dateTime.offsetFromUtc(); // %z
  tm.tm_zone = abbreviation.constData();   // %Z
}

// glibc computes %s with mktime(), which reads the fields as local time,
// so for other zones substitute the epoch seconds up front.
QByteArray substituteEpoch(const QByteArray &format, qint64 seconds) {
  QByteArray result;
  result.reserve(format.size());
  for (qsizetype i = 0; i < format.size(); ++i) {
    if (format[i] == '%' && i + 1 < format.size()) {
      if (format[i + 1] == 's') {
        result += QByteArray::number(seconds);
      } else {
        result += format[i];
        result += format[i + 1];
      }
      ++i;
    } else {
      result += format[i];
    }
  }
  return result;
}

} // namespace

QString TimeFormatter::formatStrftime(const QDateTime &dateTime) const {
  std::tm tm{};
  QByteArray abbreviation;
  QByteArray format = m_strftimeFormat;
  if (dateTime.timeSpec() == Qt::LocalTime) {
    const auto seconds = static_cast<std::time_t>(dateTime.toSecsSinceEpoch());
    if (localtime_r(&seconds, &tm) == nullptr) {
      return {};
    }
  } else {
    breakDown(dateTime, abbreviation, tm);
    format = substituteEpoch(format, dateTime.toSecsSinceEpoch());
  }

  // strftime returns 0 both on overflow and for legitimately empty output,
  // so grow the buffer a few times before giving up.
  std::vector<char> buffer(128);
  for (int attempt = 0; attempt < 6; ++attempt) {
    const std::size_t length =
        std::strftime(buffer.data(), buffer.size(), format.constData(), &tm);
    if (length > 0) {
      return QString::fromLocal8Bit(buffer.data(),
                                    static_cast<qsizetype>(length));
    }
    buffer.resize(buffer.size() * 2);
  }
  return {};
}
