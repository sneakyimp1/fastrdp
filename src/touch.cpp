#include "touch.hpp"

#include <algorithm>
#include <cstdlib>

namespace fastrdp {

namespace {
constexpr size_t kMaxFingers = 10;
constexpr float kDragThreshold = 10.0f;  // pixels at 100% before a press becomes a scroll
constexpr float kPixelsPerNotch = 100.0f; // browsers scroll about this far per wheel notch
constexpr uint64_t kLongPressMs = 500;
} // namespace

void TouchInput::event(TouchPhase phase, uint64_t device, uint64_t finger, int x, int y,
                       float scale, uint64_t nowMs) {
    if (scale <= 0) scale = 1.0f;
    auto it = std::find_if(fingers_.begin(), fingers_.end(), [&](const Finger& f) {
        return f.device == device && f.id == finger;
    });

    if (phase == TouchPhase::Down) {
        if (it != fingers_.end() || fingers_.size() >= kMaxFingers) return;
        int contact = 1;
        while (std::any_of(fingers_.begin(), fingers_.end(),
                           [&](const Finger& f) { return f.contact == contact; }))
            contact++;
        // A gesture keeps the mode it started in, even if the channel opens meanwhile.
        const bool native = fingers_.empty() ? sink_.touchAvailable() : fingers_.front().native;
        for (Finger& f : fingers_) f.multi = true;
        fingers_.push_back({device, finger, contact, native, fingers_.empty(), false,
                            !fingers_.empty(), x, y, x, y, nowMs});
        if (native) sink_.contact(phase, contact, x, y);
        else if (fingers_.size() == 1) sink_.move(x, y);
        return;
    }
    if (it == fingers_.end()) return;

    Finger& f = *it;
    if (f.native) {
        sink_.contact(phase, f.contact, x, y);
    } else if (f.primary && phase == TouchPhase::Motion) {
        if (!f.scrolling && (std::abs(x - f.startX) > kDragThreshold * scale ||
                             std::abs(y - f.startY) > kDragThreshold * scale))
            f.scrolling = true;
        // The content follows the finger. The first step includes the threshold distance.
        if (f.scrolling) {
            const float notch = kPixelsPerNotch * scale;
            sink_.wheel(float(y - f.y) / notch, -float(x - f.x) / notch);
        }
    } else if (f.primary && phase == TouchPhase::Up && !f.scrolling && !f.multi) {
        sink_.click(nowMs - f.downMs >= kLongPressMs, f.startX, f.startY);
    }

    if (phase == TouchPhase::Motion) {
        // Until a drag starts, keep measuring from where the finger landed.
        if (f.native || f.scrolling) {
            f.x = x;
            f.y = y;
        }
    } else {
        fingers_.erase(it);
    }
}

} // namespace fastrdp
