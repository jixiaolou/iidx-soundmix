// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <spicesdk.h>

#include <string>

namespace iidx_soundmix {

// Called once from the exported Spice SDK entry point. When init_error is
// non-empty the SDK was unavailable; log the reason to our own log and stop.
int RunPlugin(const std::wstring& root_directory, spice_sdk_log_func* sdk_log, const std::wstring& init_error);

} // namespace iidx_soundmix
