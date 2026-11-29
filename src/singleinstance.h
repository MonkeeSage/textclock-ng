// SPDX-License-Identifier: MIT
#pragma once

#include <QString>

// Detects another running instance with an advisory flock(2) on a file.
//
// The kernel releases the lock when the holder exits for any reason
// (including crashes and SIGKILL), so a leftover lock file never prevents
// a new instance from starting; only a live process holding the lock does.
// The file itself is left in place on exit; deleting it would let a second
// instance lock a new file while the first still holds the old one.
class SingleInstanceLock {
public:
  enum class Result { Acquired, AlreadyRunning, Error };

  explicit SingleInstanceLock(QString path);
  ~SingleInstanceLock();
  SingleInstanceLock(const SingleInstanceLock &) = delete;
  SingleInstanceLock &operator=(const SingleInstanceLock &) = delete;

  // Tries to take the lock without blocking. On Acquired the lock is held
  // until this object is destroyed or the process exits.
  Result tryAcquire();

  const QString &path() const { return m_path; }
  // Describes the failure after tryAcquire() returned Error.
  const QString &errorString() const { return m_error; }

  // <runtime dir>/textclock-ng.lock, normally $XDG_RUNTIME_DIR, which is
  // per user and cleared at logout.
  static QString defaultPath();

private:
  QString m_path;
  QString m_error;
  int m_fd = -1;
};
