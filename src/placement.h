// SPDX-License-Identifier: MIT
#pragma once

#include <QMargins>
#include <QPoint>
#include <QRect>
#include <Qt>

struct Options;

// Top-left window position in global coordinates (X11). With
// options.relativePos, negative xpos/ypos are offsets from the right/bottom
// edge of `area` to the window's left/top edge.
QPoint absolutePosition(const Options &options, const QRect &area);

// Placement relative to screen edges (layer-shell): which edges to anchor
// to, and the margins from those edges.
struct EdgePlacement {
  Qt::Edges edges;
  QMargins margins;
};

EdgePlacement edgePlacement(const Options &options);
