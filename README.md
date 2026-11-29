textclock-ng
============

A small, borderless window that shows the current date and time as text,
kinda like `xclock -d`. Useful when you want to keep track of time while
doing something in another window.

It is a Qt 6 rewrite of the original xcb-based `textclock`, so it runs on
both X11 and Wayland.

- Undecorated window, always on top by default, black background with
  purple text (all configurable).
- Redraws only when the displayed text changes: once a minute, or once a
  second if the format shows seconds.
- `q` or `Escape` quits while the window has focus.
- Drag with the left mouse button to move the window (X11 and plain
  Wayland; not with layer-shell, see below).

Building
--------

Requirements:

- CMake >= 3.22 and a C++17 compiler
- Qt >= 6.5 (Widgets; Test for the unit tests)
- Optional: libxcb (X11 taskbar/dock hints)
- Optional: [layer-shell-qt](https://invent.kde.org/plasma/layer-shell-qt)
  >= 6.0 (Wayland positioning and stacking)

```shell
cmake --preset release
cmake --build --preset release
ctest --preset release
./build/release/textclock-ng
```

Without presets: `cmake -S . -B build && cmake --build build`.

### Build options

| Option                  | Values              | Default | Description                                  |
|-------------------------|---------------------|---------|----------------------------------------------|
| `TEXTCLOCK_X11`         | `AUTO`, `ON`, `OFF` | `AUTO`  | X11 hints via libxcb (`--skip-taskbar`, `--is-dock`) |
| `TEXTCLOCK_LAYER_SHELL` | `AUTO`, `ON`, `OFF` | `AUTO`  | Wayland layer-shell support via layer-shell-qt |
| `BUILD_TESTING`         | `ON`, `OFF`         | `ON`    | Build the unit tests                         |

`AUTO` uses the dependency if it is found, `ON` fails the configure step if
it is missing, and `OFF` doesn't look for it. For example:

```shell
cmake --preset release -DTEXTCLOCK_LAYER_SHELL=OFF
```

### Installing

```shell
cmake --install build/release --prefix ~/.local
```

This installs `bin/textclock-ng` and
`share/applications/textclock-ng.desktop`. Edit the `Exec=` line of the
installed desktop file to add your preferred options, e.g.
`Exec=textclock-ng --ypos 84 --skip-taskbar`.

Usage
-----

```
Usage: textclock-ng [options]

  --fg-color <color>      Text color (default: 0xFF3F51B5)
  --bg-color <color>      Background color (default: 0xFF000000)
  --width <pixels>        Window width in pixels (default: 170)
  --height <pixels>       Window height in pixels (default: 40)
  --xpos <pixels>         Window X position (default: 0). X11 or layer-shell only.
  --ypos <pixels>         Window Y position (default: 0). X11 or layer-shell only.
  --time-format <format>  Time format (default: "ddd MMM dd hh:mm AP")
  --multi-tz <zones>      One row per time zone, e.g. "UTC,CST,THA=Asia/Bangkok"
  --tooltip-format <format>  Tooltip format; implies --tooltip (default: "dddd, MMMM d, yyyy h:mm AP (t)")
  --font <family>         Font family (default: "Cascadia Mono")
  --font-size <pixels>    Font size in pixels (default: 13)
  --border-color <color>  Border color; implies --border (default: same as --fg-color)
  --border-size <pixels>  Border width in pixels; implies --border (default: 2)
  --tooltip, --no-tooltip           Show a tooltip on hover (default: on)
  --bold, --no-bold                 Bold font (default: on)
  --border, --no-border             Draw a border around the window (default: off)
  --on-top, --no-on-top             Keep above other windows (default: on)
  --skip-taskbar, --no-skip-taskbar Keep out of taskbar and pager; X11 only (default: off)
  --relative-pos, --no-relative-pos Negative --xpos/--ypos count from the right/bottom edge (default: off)
  --is-dock, --no-is-dock           Dock window type; X11 only (default: off)
  --single-instance, --no-single-instance  Exit if already running (default: on)
  --layer-shell, --no-layer-shell   Use layer-shell on Wayland (default: on, if built in)
```

Run `textclock-ng --help` for the full list. If both `--foo` and `--no-foo`
are given, the last one wins.

**Colors** may be `0xAARRGGBB` or `0xRRGGBB` (as in the original
textclock), `#AARRGGBB`, `#RRGGBB`, or an SVG color name such as `black`.
A background with alpha below `FF` is drawn translucent if a compositor is
running.

**Relative positions**: with `--relative-pos`, a negative `--xpos` or
`--ypos` is the distance from the right or bottom screen edge to the
window's left or top edge. For example `--relative-pos --xpos -180 --ypos 84`
puts the clock 180px from the right edge (with the default width of 170,
that leaves a 10px gap), and `--xpos -170` would make it flush right.
Positive values are unchanged. On X11 the edges are those of the whole
desktop (all monitors); with layer-shell the window is anchored to the
right/bottom edge of its output, so it stays in place if the resolution
changes.

**Time formats** containing a `%` are treated as
[strftime(3)](https://man7.org/linux/man-pages/man3/strftime.3.html)
formats, so formats from the original textclock keep working
(`--time-format '%a %b %d %I:%M %p'`). Anything else is a
[Qt date/time format](https://doc.qt.io/qt-6/qdatetime.html#toString)
(`--time-format 'ddd MMM dd hh:mm AP'`). Both use the current locale. A
Qt format that needs a literal `%` will be mistaken for strftime; use
strftime syntax (`%%`) for those instead.

**Multiple time zones**: `--multi-tz` takes a comma-separated list and
shows one row per zone, in that order, each followed by the zone in
parentheses (whether or not `--time-format` includes it):

```
textclock-ng --multi-tz 'UTC,CST,THA=Asia/Bangkok'
```

```
Sun Nov 29 02:05 PM (UTC)
Sun Nov 29 08:05 AM (CST)
Sun Nov 29 09:05 PM (THA)
```

Each entry is `ZONE` or `LABEL=ZONE`, where `ZONE` is one of:

- an IANA name such as `Asia/Bangkok` or `America/Chicago`
  (see `timedatectl list-timezones`),
- a UTC offset such as `UTC`, `UTC+7` or `UTC-03:30`,
- `local`, or an abbreviation of your local zone (e.g. `CST` if your system
  is on US Central time), both meaning the system time zone.

Other abbreviations aren't accepted because they're ambiguous (`CST` is
also China and Cuba Standard Time), and many zones have none: tzdata calls
Bangkok `+07`. Without a label, the parentheses show the zone's current
abbreviation, which follows daylight saving time (`CST`/`CDT`); a label is
shown as is. Unless `--width`/`--height` are given, the window grows to
fit the rows. Hovering over a row shows that zone's tooltip.

**Tooltip**: hovering over the clock shows a longer form of the time, by
default like `Tuesday, March 5, 2024 2:07 PM (CST)`. `--tooltip-format`
takes the same Qt or strftime syntax as `--time-format` (in Qt formats
`t` is the time zone abbreviation, like strftime's `%Z`) and turns the
tooltip on by itself; `--no-tooltip` turns it off regardless. An open
tooltip updates when the clock does, so seconds in the tooltip only tick
if `--time-format` shows seconds too.

**Border**: `--border` draws a border inside the window edge, in the text
color unless `--border-color` is given. Since the window has no
decorations, this makes it easier to spot. `--border-color` and
`--border-size` turn the border on by themselves; `--no-border` turns it
off regardless.

**Single instance**: by default a second `textclock-ng` exits immediately
(status 0, with a note on stderr) if one is already running, so autostart
and launcher entries can't stack up duplicate clocks. The check is an
advisory `flock(2)` on `$XDG_RUNTIME_DIR/textclock-ng.lock`. The kernel
releases it whenever the process exits, including crashes and `kill -9`,
so a file left behind after a session crash never blocks the next start.
The lock is per user, not per display. If the lock can't be checked at all
(e.g. no writable runtime directory), textclock-ng warns and starts anyway.
Use `--no-single-instance` to run several clocks at once.

**Fonts**: if the requested family isn't installed, the system monospace
font is used.

X11 vs Wayland
--------------

On Wayland, regular (xdg-shell) windows can't choose their own position,
stacking or taskbar visibility; that is up to the compositor. textclock-ng
handles this in one of three ways, picked at startup:

| Feature                  | X11 / XWayland | Wayland + layer-shell | Wayland (xdg-shell) |
|--------------------------|:--------------:|:---------------------:|:-------------------:|
| No decorations           | yes            | yes                   | yes                 |
| `--xpos` / `--ypos`      | yes            | yes                   | no (window rules)   |
| `--on-top`               | yes            | yes                   | no (window rules)   |
| `--skip-taskbar`         | yes            | always                | no (window rules)   |
| `--is-dock`              | yes            | no                    | no                  |
| Drag to move             | yes            | no                    | yes                 |
| Compositors              | any            | KWin, sway, Hyprland, other wlroots | any   |

Unsupported options that you pass explicitly are ignored with a warning.

### Layer-shell (default on Wayland when built in)

The window becomes a
[wlr-layer-shell](https://wayland.app/protocols/wlr-layer-shell-unstable-v1)
surface anchored to the top-left of the screen, with `--xpos` / `--ypos`
as the offset from the screen edge (ignoring panels, like on X11).
`--on-top` puts it in the `top` layer (above normal windows, below
fullscreen ones); `--no-on-top` puts it in the `bottom` layer, below
normal windows.

Limitations: it can't be dragged, and it gets keyboard focus only when
clicked. GNOME
(Mutter) doesn't support layer-shell; use `--no-layer-shell` there, or
the XWayland workaround below.

### Workaround: KWin window rules

With `--no-layer-shell` (or a build without layer-shell), KDE Plasma can
apply position, keep-above and taskbar settings through a window rule:

1. Start textclock-ng, press `Alt+F3` with it focused, then choose
   *More Actions → Configure Special Window Settings…*. Or open *System
   Settings → Window Management → Window Rules → Add New…* and set
   *Window class* to *Exact Match* `textclock-ng`.
2. *Add Property…* and set each to *Apply Initially* (or *Force*):
   *Position* (e.g. `0,84`), *Keep above other windows*, *Skip taskbar*,
   *Skip pager*, *Skip switcher*.
3. Apply.

The same rule in `~/.config/kwinrulesrc` (merge with any existing `count`
and `rules` entries in `[General]`):

```ini
[General]
count=1
rules=textclock-ng

[textclock-ng]
Description=textclock-ng
wmclass=textclock-ng
wmclassmatch=1
position=0,84
positionrule=3
above=true
aboverule=3
skiptaskbar=true
skiptaskbarrule=3
skippager=true
skippagerrule=3
skipswitcher=true
skipswitcherrule=3
```

Then reload KWin's configuration with
`qdbus6 org.kde.KWin /KWin reconfigure`. (Rule values: `2` = Force,
`3` = Apply Initially.)

### Workaround: other compositors

sway (`~/.config/sway/config`):

```
for_window [app_id="textclock-ng"] floating enable, sticky enable, move position 0 84
```

Most wlroots-based compositors have similar per-`app_id` rules; the app ID
is `textclock-ng`.

### Workaround: run under XWayland

Forcing the X11 backend gives the full X11 behaviour on any Wayland
desktop that runs XWayland:

```shell
QT_QPA_PLATFORM=xcb textclock-ng --xpos 0 --ypos 84 --skip-taskbar
```

Whether the position and hints are honoured is up to the compositor; KWin
honours them.

License
-------

MIT, see [LICENSE](LICENSE).
