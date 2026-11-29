// SPDX-License-Identifier: MIT
#include "options.h"
#include "placement.h"
#include "timeformatter.h"

#include <QLocale>
#include <QTest>
#include <QTimeZone>

using namespace Qt::StringLiterals;

class TestCore : public QObject {
  Q_OBJECT

private:
  static ParseResult parse(const QStringList &args, Options &options) {
    return parseOptions(QStringList{u"textclock-ng"_s} + args, options);
  }

private Q_SLOTS:
  void initTestCase() { QLocale::setDefault(QLocale::c()); }

  void parseColor_data() {
    QTest::addColumn<QString>("input");
    QTest::addColumn<bool>("valid");
    QTest::addColumn<uint>("rgba");

    QTest::newRow("0xAARRGGBB") << u"0xFF3F51B5"_s << true << 0xFF3F51B5u;
    QTest::newRow("0x lowercase") << u"0x803f51b5"_s << true << 0x803F51B5u;
    QTest::newRow("0xRRGGBB") << u"0x3F51B5"_s << true << 0xFF3F51B5u;
    QTest::newRow("#AARRGGBB") << u"#80FF0000"_s << true << 0x80FF0000u;
    QTest::newRow("#RRGGBB") << u"#00ff00"_s << true << 0xFF00FF00u;
    QTest::newRow("name") << u"black"_s << true << 0xFF000000u;
    QTest::newRow("bad hex") << u"0xZZ"_s << false << 0u;
    QTest::newRow("bad length") << u"0x12345"_s << false << 0u;
    QTest::newRow("bad name") << u"notacolor"_s << false << 0u;
  }

  void parseColor() {
    QFETCH(QString, input);
    QFETCH(bool, valid);
    QFETCH(uint, rgba);

    const auto color = ::parseColor(input);
    QCOMPARE(color.has_value(), valid);
    if (valid) {
      QCOMPARE(color->rgba(), rgba);
    }
  }

  void defaults() {
    Options options;
    QCOMPARE(parse({}, options).status, ParseResult::Status::Ok);
    QCOMPARE(options.width, 170);
    QVERIFY(!options.border);
    QCOMPARE(options.borderSize, 2);
    QVERIFY(!options.borderColor.has_value());
    QCOMPARE(options.height, 40);
    QCOMPARE(options.fgColor.rgba(), 0xFF3F51B5u);
    QCOMPARE(options.bgColor.rgba(), 0xFF000000u);
    QVERIFY(options.onTop);
    QVERIFY(!options.skipTaskbar);
    QVERIFY(!options.positionRequested);
    QVERIFY(!options.onTopRequested);
  }

  void values() {
    Options options;
    const auto result = parse(
        {u"--width"_s, u"200"_s, u"--ypos=84"_s, u"--fg-color"_s, u"#ff0000"_s,
         u"--skip-taskbar"_s, u"--time-format"_s, u"%H:%M"_s},
        options);
    QCOMPARE(result.status, ParseResult::Status::Ok);
    QCOMPARE(options.width, 200);
    QCOMPARE(options.ypos, 84);
    QCOMPARE(options.fgColor.rgba(), 0xFFFF0000u);
    QVERIFY(options.skipTaskbar);
    QVERIFY(options.positionRequested);
    QCOMPARE(options.timeFormat, u"%H:%M"_s);
  }

  void negatableFlags() {
    Options options;
    QCOMPARE(parse({u"--no-on-top"_s}, options).status,
             ParseResult::Status::Ok);
    QVERIFY(!options.onTop);

    // Last one wins.
    QCOMPARE(parse({u"--no-on-top"_s, u"--on-top"_s}, options).status,
             ParseResult::Status::Ok);
    QVERIFY(options.onTop);
    QVERIFY(options.onTopRequested);

    QCOMPARE(parse({u"--on-top"_s, u"--no-on-top"_s}, options).status,
             ParseResult::Status::Ok);
    QVERIFY(!options.onTop);
    QVERIFY(!options.onTopRequested);
  }

  void border_data() {
    QTest::addColumn<QStringList>("args");
    QTest::addColumn<bool>("border");
    QTest::addColumn<int>("size");
    QTest::addColumn<uint>("color"); // 0: unset (uses fg color)

    QTest::newRow("off") << QStringList{} << false << 2 << 0u;
    QTest::newRow("--border") << QStringList{u"--border"_s} << true << 2 << 0u;
    QTest::newRow("color implies")
        << QStringList{u"--border-color"_s, u"#ff0000"_s} << true << 2
        << 0xFFFF0000u;
    QTest::newRow("size implies")
        << QStringList{u"--border-size"_s, u"4"_s} << true << 4 << 0u;
    QTest::newRow("--no-border wins")
        << QStringList{u"--border-size"_s, u"4"_s, u"--no-border"_s} << false
        << 4 << 0u;
  }

  void border() {
    QFETCH(QStringList, args);
    QFETCH(bool, border);
    QFETCH(int, size);
    QFETCH(uint, color);

    Options options;
    QCOMPARE(parse(args, options).status, ParseResult::Status::Ok);
    QCOMPARE(options.border, border);
    QCOMPARE(options.borderSize, size);
    QCOMPARE(options.borderColor.has_value(), color != 0);
    if (color != 0) {
      QCOMPARE(options.borderColor->rgba(), color);
    }
  }

  void relativePosFlag() {
    Options options;
    QCOMPARE(parse({}, options).status, ParseResult::Status::Ok);
    QVERIFY(!options.relativePos);
    QCOMPARE(
        parse({u"--relative-pos"_s, u"--xpos"_s, u"-180"_s}, options).status,
        ParseResult::Status::Ok);
    QVERIFY(options.relativePos);
    QCOMPARE(options.xpos, -180);
  }

  void placement_data() {
    QTest::addColumn<bool>("relative");
    QTest::addColumn<int>("xpos");
    QTest::addColumn<int>("ypos");
    QTest::addColumn<QPoint>("absolute");
    QTest::addColumn<int>("edges");
    QTest::addColumn<QMargins>("margins");

    // 170x40 window on a 2560x1440 desktop.
    const int topLeft = int(Qt::TopEdge | Qt::LeftEdge);
    QTest::newRow("absolute") << false << 10 << 84 << QPoint(10, 84) << topLeft
                              << QMargins(10, 84, 0, 0);
    QTest::newRow("negative without flag")
        << false << -180 << -50 << QPoint(-180, -50) << topLeft
        << QMargins(-180, -50, 0, 0);
    QTest::newRow("relative x")
        << true << -180 << 84 << QPoint(2380, 84)
        << int(Qt::TopEdge | Qt::RightEdge) << QMargins(0, 84, 10, 0);
    QTest::newRow("relative y")
        << true << 10 << -60 << QPoint(10, 1380)
        << int(Qt::BottomEdge | Qt::LeftEdge) << QMargins(10, 0, 0, 20);
    QTest::newRow("relative flush")
        << true << -170 << -40 << QPoint(2390, 1400)
        << int(Qt::BottomEdge | Qt::RightEdge) << QMargins(0, 0, 0, 0);
    QTest::newRow("relative positive")
        << true << 5 << 6 << QPoint(5, 6) << topLeft << QMargins(5, 6, 0, 0);
  }

  void placement() {
    QFETCH(bool, relative);
    QFETCH(int, xpos);
    QFETCH(int, ypos);
    QFETCH(QPoint, absolute);
    QFETCH(int, edges);
    QFETCH(QMargins, margins);

    Options options;
    options.relativePos = relative;
    options.xpos = xpos;
    options.ypos = ypos;
    QCOMPARE(absolutePosition(options, QRect(0, 0, 2560, 1440)), absolute);
    const EdgePlacement placement = edgePlacement(options);
    QCOMPARE(int(placement.edges), edges);
    QCOMPARE(placement.margins, margins);
  }

  void errors_data() {
    QTest::addColumn<QStringList>("args");
    QTest::newRow("bad width") << QStringList{u"--width"_s, u"abc"_s};
    QTest::newRow("zero height") << QStringList{u"--height"_s, u"0"_s};
    QTest::newRow("bad color") << QStringList{u"--bg-color"_s, u"nope"_s};
    QTest::newRow("bad border color")
        << QStringList{u"--border-color"_s, u"nope"_s};
    QTest::newRow("zero border size")
        << QStringList{u"--border-size"_s, u"0"_s};
    QTest::newRow("unknown") << QStringList{u"--frobnicate"_s};
    QTest::newRow("positional") << QStringList{u"extra"_s};
    QTest::newRow("empty format") << QStringList{u"--time-format="_s};
  }

  void errors() {
    QFETCH(QStringList, args);
    Options options;
    options.width = 123;
    const auto result = parse(args, options);
    QCOMPARE(result.status, ParseResult::Status::Error);
    QVERIFY(!result.message.isEmpty());
    QCOMPARE(options.width, 123); // untouched on error
  }

  void help() {
    Options options;
    const auto result = parse({u"--help"_s}, options);
    QCOMPARE(result.status, ParseResult::Status::Help);
    QVERIFY(result.message.contains(u"--time-format"_s));
    QVERIFY(result.message.contains(u"--no-on-top"_s));
  }

  void formatter_data() {
    QTest::addColumn<QString>("format");
    QTest::addColumn<bool>("strftime");
    QTest::addColumn<bool>("seconds");
    QTest::addColumn<QString>("expected");

    // 2024-03-05 14:07:09 UTC (tests run with TZ=UTC, LC_ALL=C).
    QTest::newRow("qt default") << u"ddd MMM dd hh:mm AP"_s << false << false
                                << u"Tue Mar 05 02:07 PM"_s;
    QTest::newRow("qt seconds")
        << u"HH:mm:ss"_s << false << true << u"14:07:09"_s;
    QTest::newRow("strftime old default")
        << u"%a %b %d %I:%M %p"_s << true << false << u"Tue Mar 05 02:07 PM"_s;
    QTest::newRow("strftime %T") << u"%T"_s << true << true << u"14:07:09"_s;
    QTest::newRow("strftime %s") << u"%s"_s << true << true << u"1709647629"_s;
    QTest::newRow("strftime literal %%")
        << u"%%%H"_s << true << false << u"%14"_s;
  }

  void formatter() {
    QFETCH(QString, format);
    QFETCH(bool, strftime);
    QFETCH(bool, seconds);
    QFETCH(QString, expected);

    const TimeFormatter formatter(format);
    QCOMPARE(formatter.syntax() == TimeFormatter::Syntax::Strftime, strftime);
    QCOMPARE(formatter.showsSeconds(), seconds);
    const QDateTime when =
        QDateTime::fromSecsSinceEpoch(1709647629, QTimeZone::UTC);
    QCOMPARE(formatter.format(when.toLocalTime()), expected);
  }
};

QTEST_GUILESS_MAIN(TestCore)
#include "tst_core.moc"
