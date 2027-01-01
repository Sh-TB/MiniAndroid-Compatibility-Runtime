// display_shadow.h — CONT-83 F-NEW-389: DisplayManager/Display law.
//
// First divergence surfaced by the CONT-83 graphics trace on the REAL
// corpus app stack.tower3d (libGDX): AndroidGraphics.getDisplayMode NPE'd
// at Display.getRealMetrics because DisplayManager.getDisplay had no
// shadow (the singleton existed via R-339 but every method REC-MISSed).
// AOSP law implemented here (bounded, fixed-portrait device model):
//   DisplayManager.getDisplay(int)   → the canonical Display object
//   Display.getRealMetrics(DisplayMetrics) / getMetrics → fills the AOSP
//     DisplayMetrics field set on the caller's object (widthPixels/
//     heightPixels/density/densityDpi/scaledDensity/xdpi/ydpi)
//   Display.getRotation()            → Surface.ROTATION_0 (0)
//   Display.getWidth/getHeight       → the modeled screen dims
// Density law: the runtime models density=1.0 (mdpi; dp==px — see
// dalvik_engine density notes) → densityDpi/xdpi/ydpi=160.
#pragma once

#include "shadow_types.h"

#include <string>

namespace miniandroid { namespace framework {

class DisplayShadow : public Shadow {
public:
    std::string name() const override { return "DisplayShadow"; }

    // F-NEW-953: the app-visible display size is the CONFIGURED surface, not a
    // constant. main.cpp sets this from the same device_config() the resource
    // selection and the inflater use (defaults keep 1080x1920 byte-identical).
    static void set_screen(int w, int h) {
        screen_w_ = w > 0 ? w : 1080;
        screen_h_ = h > 0 ? h : 1920;
    }

    bool handles_class(const std::string& cls) const override {
        return cls.find("hardware/display/DisplayManager") !=
                   std::string::npos ||
               cls.find("Landroid/view/Display;") != std::string::npos;
    }

    void init(HeapAllocator* heap) override;
    CallResult dispatch(const CallContext& ctx) override;

    std::vector<std::string> implemented_methods() const override {
        return {"getDisplay", "getMetrics", "getRealMetrics",
                "getRotation", "getWidth", "getHeight", "getRectSize"};
    }

private:
    static inline int screen_w_ = 1080;   // F-NEW-953: configured surface
    static inline int screen_h_ = 1920;

    // Fill the AOSP DisplayMetrics field set on `metrics_id`; false when
    // the object is absent (honest REC-MISS — no fabricated object).
    bool fill_metrics(uint32_t metrics_id, int w, int h);
};

} } // namespace miniandroid::framework
