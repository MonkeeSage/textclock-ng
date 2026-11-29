// SPDX-License-Identifier: MIT
#include "clockwidget.h"
#include "options.h"
#include "platform.h"
#include "singleinstance.h"

#include <QApplication>
#include <QDebug>
#include <QIcon>

#include <cstdio>

using namespace Qt::StringLiterals;

int main(int argc, char *argv[]) {
  QApplication app(argc, argv);
  QApplication::setApplicationName(u"textclock-ng"_s);
  QApplication::setApplicationVersion(QStringLiteral(TEXTCLOCK_VERSION));
  // Used as the Wayland app_id; this is what compositor window rules match.
  QGuiApplication::setDesktopFileName(u"textclock-ng"_s);

  Options options;
  const ParseResult result = parseOptions(QApplication::arguments(), options);
  switch (result.status) {
  case ParseResult::Status::Help:
  case ParseResult::Status::Version:
    std::fputs(qPrintable(result.message + u'\n'), stdout);
    return 0;
  case ParseResult::Status::Error:
    std::fputs(
        qPrintable(
            u"textclock-ng: %1\nTry '--help' for more information.\n"_s.arg(
                result.message)),
        stderr);
    return 1;
  case ParseResult::Status::Ok:
    break;
  }

  // Held until exit. If the check itself fails (e.g. no writable runtime
  // dir), run anyway rather than refuse to start.
  SingleInstanceLock lock(SingleInstanceLock::defaultPath());
  if (options.singleInstance) {
    switch (lock.tryAcquire()) {
    case SingleInstanceLock::Result::Acquired:
      break;
    case SingleInstanceLock::Result::AlreadyRunning:
      std::fputs("textclock-ng: already running\n", stderr);
      return 0;
    case SingleInstanceLock::Result::Error:
      qWarning().noquote()
          << u"textclock-ng: skipping single-instance check: %1"_s.arg(
                 lock.errorString());
      break;
    }
  }

  fitToRows(options);
  ClockWidget clock(options);
  clock.setWindowTitle(u"textclock-ng"_s);
  clock.setWindowIcon(QIcon::fromTheme(u"clock"_s));
  platform::prepareWindow(clock, options);
  clock.show();

  return QApplication::exec();
}
