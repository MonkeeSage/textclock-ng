// SPDX-License-Identifier: MIT
#include "placement.h"

#include "options.h"

namespace {

bool fromFarEdge(const Options &options, int pos) {
  return options.relativePos && pos < 0;
}

} // namespace

QPoint absolutePosition(const Options &options, const QRect &area) {
  // QRect::right() is the last pixel column; the far edge is one past it.
  const int x = fromFarEdge(options, options.xpos)
                    ? area.x() + area.width() + options.xpos
                    : options.xpos;
  const int y = fromFarEdge(options, options.ypos)
                    ? area.y() + area.height() + options.ypos
                    : options.ypos;
  return {x, y};
}

EdgePlacement edgePlacement(const Options &options) {
  EdgePlacement placement;
  // Offsets are to the window's near (left/top) edge, so the margin from
  // the far edge is the offset minus the window size.
  if (fromFarEdge(options, options.xpos)) {
    placement.edges |= Qt::RightEdge;
    placement.margins.setRight(-options.xpos - options.width);
  } else {
    placement.edges |= Qt::LeftEdge;
    placement.margins.setLeft(options.xpos);
  }
  if (fromFarEdge(options, options.ypos)) {
    placement.edges |= Qt::BottomEdge;
    placement.margins.setBottom(-options.ypos - options.height);
  } else {
    placement.edges |= Qt::TopEdge;
    placement.margins.setTop(options.ypos);
  }
  return placement;
}
