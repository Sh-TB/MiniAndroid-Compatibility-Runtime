// SPDX-License-Identifier: MIT
// MiniAndroid Compatibility Runtime
// EXP-051 — Concrete Android framework shadows (COMPATIBILITY UMBRELLA).
//
// S14 decomposition (Issue #612): the 13 Shadow classes now live in four
// narrow cluster headers — shadow_threading.h (Arch/Thread/Looper/Handler
// + the threading globals), shadow_activity.h (Intent/Activity/
// LayoutInflater), shadow_view.h (TouchDelegate/View + g_touch_window_active),
// shadow_app.h (Runtime/FragmentManager/WebSettings/Collection). This header
// remains the full re-export for every historical consumer; NEW code includes
// the narrowest header it actually uses.
//
// Original design note (EXP-051): all shadows share a single-threaded
// execution model — exactly one main Thread, one main Looper and one main
// Handler object, all bound to the same heap object_id so that
//     Looper.getMainLooper().getThread() == Thread.currentThread()
// returns true, which is what ArchTaskExecutor.isMainThread() checks.

#ifndef MINIANDROID_FRAMEWORK_ANDROID_SHADOWS_H
#define MINIANDROID_FRAMEWORK_ANDROID_SHADOWS_H

#include "shadow_threading.h"
#include "shadow_activity.h"
#include "shadow_view.h"
#include "shadow_app.h"

// re-export contracts preserved for historical consumers (do not remove):
//   adapter_scrap_bin.h — F-S231-A RecycleBin scrap contract (the engine
//     consumes it via its own dalvik_engine_types.h include as well)
//   the std headers below were transitively available through this
//     umbrella before the split and remain available (compatibility law).
#include "adapter_scrap_bin.h"

#include <chrono>
#include <deque>
#include <atomic>
#include <functional>
#include <iostream>
#include <cstdlib>
#include <map>
#include <set>
#include <memory>
#include <string>
#include <climits>
#include <cmath>
#include <vector>

#endif // MINIANDROID_FRAMEWORK_ANDROID_SHADOWS_H
