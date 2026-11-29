// SPDX-License-Identifier: MIT
#include "platform.h"

#include "options.h"
#include "placement.h"

#include <QGuiApplication>
#include <QScreen>
#include <QStringList>
#include <QWidget>
#include <QWindow>
#include <QtGlobal>

#ifdef TEXTCLOCK_HAVE_XCB
#include <xcb/xcb.h>

#include <cstdlib>
#include <cstring>
#include <memory>
#endif

#ifdef TEXTCLOCK_HAVE_LAYER_SHELL
#include <LayerShellQt/Window>
#endif

using namespace Qt::StringLiterals;

namespace {

bool isWayland() {
  return QGuiApplication::platformName().startsWith(u"wayland"_s);
}

bool isX11() { return QGuiApplication::platformName() == u"xcb"_s; }

void warnUnsupported(const QStringList &features, const QString &reason) {
  if (!features.isEmpty()) {
    qWarning().noquote() << u"textclock-ng: ignoring %1: %2"_s.arg(
        features.join(u", "_s), reason);
  }
}

#ifdef TEXTCLOCK_HAVE_XCB

struct FreeDeleter {
  void operator()(void *p) const { std::free(p); }
};

xcb_atom_t internAtom(xcb_connection_t *connection, const char *name) {
  const xcb_intern_atom_cookie_t cookie = xcb_intern_atom(
      connection, 0, static_cast<uint16_t>(std::strlen(name)), name);
  const std::unique_ptr<xcb_intern_atom_reply_t, FreeDeleter> reply(
      xcb_intern_atom_reply(connection, cookie, nullptr));
  return reply ? reply->atom : static_cast<xcb_atom_t>(XCB_ATOM_NONE);
}

// Sets EWMH hints Qt has no portable API for. The window must have been
// created but not mapped yet: Qt merges its own _NET_WM_STATE atoms into
// the existing property when it maps the window, and only sets
// _NET_WM_WINDOW_TYPE when the window is created or its flags change.
void applyX11Hints(QWidget &window, const Options &options) {
  if (!options.skipTaskbar && !options.isDock) {
    return;
  }
  auto *x11 = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
  if (x11 == nullptr) {
    return;
  }
  xcb_connection_t *connection = x11->connection();
  const auto id = static_cast<xcb_window_t>(window.winId());

  if (options.isDock) {
    const xcb_atom_t type = internAtom(connection, "_NET_WM_WINDOW_TYPE");
    const xcb_atom_t dock = internAtom(connection, "_NET_WM_WINDOW_TYPE_DOCK");
    xcb_change_property(connection, XCB_PROP_MODE_REPLACE, id, type,
                        XCB_ATOM_ATOM, 32, 1, &dock);
  }
  if (options.skipTaskbar) {
    const xcb_atom_t state = internAtom(connection, "_NET_WM_STATE");
    const xcb_atom_t atoms[] = {
        internAtom(connection, "_NET_WM_STATE_SKIP_TASKBAR"),
        internAtom(connection, "_NET_WM_STATE_SKIP_PAGER"),
    };
    xcb_change_property(connection, XCB_PROP_MODE_APPEND, id, state,
                        XCB_ATOM_ATOM, 32, 2, atoms);
  }
  xcb_flush(connection);
}

#endif // TEXTCLOCK_HAVE_XCB

#ifdef TEXTCLOCK_HAVE_LAYER_SHELL

void applyLayerShell(QWidget &window, const Options &options) {
  // Create the platform window (without showing it) so we have a QWindow
  // to attach the layer-shell role to before its surface is mapped.
  window.winId();
  auto *layer = LayerShellQt::Window::get(window.windowHandle());
  if (layer == nullptr) {
    return;
  }
  layer->setScope(u"textclock-ng"_s);
  // "Top" sits above normal windows (like _NET_WM_STATE_ABOVE) but below
  // fullscreen ones; "Bottom" sits below normal windows.
  layer->setLayer(options.onTop ? LayerShellQt::Window::LayerTop
                                : LayerShellQt::Window::LayerBottom);
  const EdgePlacement placement = edgePlacement(options);
  LayerShellQt::Window::Anchors anchors;
  anchors.setFlag(LayerShellQt::Window::AnchorLeft,
                  placement.edges.testFlag(Qt::LeftEdge));
  anchors.setFlag(LayerShellQt::Window::AnchorRight,
                  placement.edges.testFlag(Qt::RightEdge));
  anchors.setFlag(LayerShellQt::Window::AnchorTop,
                  placement.edges.testFlag(Qt::TopEdge));
  anchors.setFlag(LayerShellQt::Window::AnchorBottom,
                  placement.edges.testFlag(Qt::BottomEdge));
  layer->setAnchors(anchors);
  layer->setMargins(placement.margins);
  // -1: position relative to the screen edge, ignoring panels' reserved
  // space, so coordinates mean the same thing as on X11.
  layer->setExclusiveZone(-1);
  layer->setKeyboardInteractivity(
      LayerShellQt::Window::KeyboardInteractivityOnDemand);
}

#endif // TEXTCLOCK_HAVE_LAYER_SHELL

} // namespace

namespace platform {

void prepareWindow(QWidget &window, const Options &options) {
  Qt::WindowFlags flags = Qt::Window | Qt::FramelessWindowHint;
  if (options.onTop) {
    flags |= Qt::WindowStaysOnTopHint;
  }
  window.setWindowFlags(flags);

  if (isWayland()) {
#ifdef TEXTCLOCK_HAVE_LAYER_SHELL
    if (options.layerShell) {
      // Layer surfaces never appear in the taskbar, so --skip-taskbar is
      // satisfied implicitly.
      if (options.isDock) {
        warnUnsupported({u"--is-dock"_s}, u"not supported with layer-shell"_s);
      }
      applyLayerShell(window, options);
      return;
    }
#endif
    QStringList unsupported;
    if (options.positionRequested) {
      unsupported << u"--xpos/--ypos"_s;
    }
    if (options.onTopRequested) {
      unsupported << u"--on-top"_s;
    }
    if (options.skipTaskbar) {
      unsupported << u"--skip-taskbar"_s;
    }
    if (options.isDock) {
      unsupported << u"--is-dock"_s;
    }
    warnUnsupported(unsupported,
                    u"Wayland (xdg-shell) does not let clients control "
                    "this; see the README for workarounds"_s);
    return;
  }

  // X11 coordinates are global, so relative positions are measured from
  // the far edge of the whole desktop (all monitors).
  const QScreen *screen = QGuiApplication::primaryScreen();
  window.move(absolutePosition(
      options, screen != nullptr ? screen->virtualGeometry() : QRect()));

  if (isX11()) {
#ifdef TEXTCLOCK_HAVE_XCB
    applyX11Hints(window, options);
#else
    QStringList unsupported;
    if (options.skipTaskbar) {
      unsupported << u"--skip-taskbar"_s;
    }
    if (options.isDock) {
      unsupported << u"--is-dock"_s;
    }
    warnUnsupported(unsupported, u"built without X11 support"_s);
#endif
  }
}

} // namespace platform
