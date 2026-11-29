// SPDX-License-Identifier: MIT
#include "singleinstance.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QStandardPaths>

#include <cerrno>
#include <cstring>
#include <utility>

#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

SingleInstanceLock::SingleInstanceLock(QString path)
    : m_path(std::move(path)) {}

SingleInstanceLock::~SingleInstanceLock() {
  if (m_fd >= 0) {
    ::close(m_fd); // releases the lock
  }
}

SingleInstanceLock::Result SingleInstanceLock::tryAcquire() {
  if (m_fd >= 0) {
    return Result::Acquired;
  }
  const QByteArray path = QFile::encodeName(m_path);
  // O_CLOEXEC: don't let child processes inherit (and keep holding) it.
  const int fd = ::open(path.constData(), O_RDWR | O_CREAT | O_CLOEXEC, 0600);
  if (fd < 0) {
    m_error = u"cannot open %1: %2"_s.arg(
        m_path, QString::fromLocal8Bit(std::strerror(errno)));
    return Result::Error;
  }
  int rc;
  do {
    rc = ::flock(fd, LOCK_EX | LOCK_NB);
  } while (rc != 0 && errno == EINTR);
  if (rc != 0) {
    const int error = errno;
    ::close(fd);
    if (error == EWOULDBLOCK) {
      return Result::AlreadyRunning;
    }
    m_error = u"cannot lock %1: %2"_s.arg(
        m_path, QString::fromLocal8Bit(std::strerror(error)));
    return Result::Error;
  }
  m_fd = fd;

  // Record our PID for humans (e.g. `cat` the file); nothing reads it.
  const QByteArray pid = QByteArray::number(::getpid()) + '\n';
  if (::ftruncate(fd, 0) == 0) {
    [[maybe_unused]] const ssize_t written =
        ::write(fd, pid.constData(), static_cast<size_t>(pid.size()));
  }
  return Result::Acquired;
}

QString SingleInstanceLock::defaultPath() {
  // Falls back to a private directory under /tmp (with a Qt warning) if
  // XDG_RUNTIME_DIR isn't set.
  return QDir(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation))
      .filePath(u"textclock-ng.lock"_s);
}
