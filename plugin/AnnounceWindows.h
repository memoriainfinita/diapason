// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Raises a UI Automation notification with `text` from the window `window` (an HWND), for the
// screen reader to say in its own voice. Returns false when nothing was raised: no screen reader
// or other client listening, or a Windows older than 10 1709. See AnnounceWindows.cpp.
bool diapasonAnnounceWindows (void* window, const wchar_t* text);
