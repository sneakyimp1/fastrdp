#pragma once

#include <cstdint>
#include <functional>
#include <vector>

namespace fastrdp {

enum class TouchPhase { Down, Motion, Up, Cancel };

// Turns local finger events into remote input. When the server accepts touch, every
// finger is forwarded as a real contact and Windows does its own scrolling, zooming and
// press-and-hold. Otherwise one finger is emulated: drag scrolls, tap clicks, and
// press-and-hold right-clicks. UI thread only.
class TouchInput {
public:
    struct Sink {
        std::function<bool()> touchAvailable;
        std::function<void(TouchPhase, int contact, int x, int y)> contact;
        std::function<void(int x, int y)> move;
        std::function<void(bool right, int x, int y)> click;
        std::function<void(float dy, float dx)> wheel; // notches, positive = up / right
    };

    explicit TouchInput(Sink sink) : sink_(std::move(sink)) {}

    // x, y are remote desktop pixels; scale is the remote UI scale (1.0 = 100%).
    void event(TouchPhase phase, uint64_t device, uint64_t finger, int x, int y, float scale,
               uint64_t nowMs);

private:
    struct Finger {
        uint64_t device, id;
        int contact;  // 1-based, unique among the fingers currently down
        bool native;  // forwarded as a contact; fixed for the finger's lifetime
        bool primary; // the finger that drives the emulation
        bool scrolling;
        bool multi;   // another finger joined, so this isn't a tap
        int startX, startY, x, y;
        uint64_t downMs;
    };

    Sink sink_;
    std::vector<Finger> fingers_;
};

} // namespace fastrdp
