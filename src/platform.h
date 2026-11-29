// SPDX-License-Identifier: MIT
#pragma once

struct Options;
class QWidget;

namespace platform {

// Applies window flags, position and window-manager / compositor specific
// hints to a top-level window. Must be called before the window is shown.
// Prints a warning for requested features the platform can't provide.
void prepareWindow(QWidget &window, const Options &options);

} // namespace platform
