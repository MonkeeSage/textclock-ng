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

QString TimeFormatter::formatStrftime(const QDateTime &dateTime) const {
  const std::time_t seconds =
      static_cast<std::time_t>(dateTime.toSecsSinceEpoch());
  std::tm tm{};
  if (localtime_r(&seconds, &tm) == nullptr) {
    return {};
  }

  // strftime returns 0 both on overflow and for legitimately empty output,
  // so grow the buffer a few times before giving up.
  std::vector<char> buffer(128);
  for (int attempt = 0; attempt < 6; ++attempt) {
    const std::size_t length = std::strftime(buffer.data(), buffer.size(),
                                             m_strftimeFormat.constData(), &tm);
    if (length > 0) {
      return QString::fromLocal8Bit(buffer.data(),
                                    static_cast<qsizetype>(length));
    }
    buffer.resize(buffer.size() * 2);
  }
  return {};
}
