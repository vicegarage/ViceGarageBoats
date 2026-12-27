// The look up at the sky and back, by which the delivery app for cars hides that the old one goes (B-078). It is the game's own way between two players,
// from the player to the same player. It stops at three places until it is told to go on, and the old boat goes at the second. The order and what is
// waited for are the app's, recorded 2026-12-26. No calls of the game here: tests/sky_test.cpp.
#pragma once

namespace sky {

struct Now {
    bool running = false;  // the game is on its way
    bool up = false;       // the first part is done: the camera is in the sky
    int state = 0;         // the game's own count: 3 when it can go down again
    unsigned long long since = 0;  // ms in this step
};
enum class Step { none, up, over, hold, down };
enum class Do {
    wait,
    goOver,    // let it go on to the second part
    takeAway,  // the old boat goes now, then let it go on
    goDown,    // let it come down
    done,
    letAllGo,  // something is not as expected: all three at once, so that the camera comes back whatever it is, and the old boat is left to the usual way
};
inline Do next(Step& step, const Now& n) {
    const auto to = [&](Step s, Do d) { return step = s, d; };
    switch (step) {
        case Step::up:
            if (!n.running) return n.since < 1000 ? Do::wait : to(Step::none, Do::letAllGo);
            if (n.up) return to(Step::over, Do::goOver);
            return n.since < 8000 ? Do::wait : to(Step::down, Do::letAllGo);
        case Step::over:
            if (!n.running) return to(Step::none, Do::letAllGo);
            if (n.state >= 3) return to(Step::hold, Do::takeAway);
            return n.since < 5000 ? Do::wait : to(Step::down, Do::letAllGo);
        case Step::hold:
            if (!n.running) return to(Step::none, Do::letAllGo);
            return n.since < 700 ? Do::wait : to(Step::down, Do::goDown);
        case Step::down:
            if (!n.running) return to(Step::none, Do::done);
            return n.since < 15000 ? Do::wait : to(Step::none, Do::letAllGo);
        default: return Do::wait;
    }
}

struct Before {
    bool ordered = false;  // a boat was ordered a moment ago, and the look has not been for it yet
    bool phone = false;    // still in the hand
    bool running = false;  // the game is changing players
    float speed = 0;       // of the player, m/s
};
// At speed the player would drive blind, and the old boat is soon out of view anyway.
inline bool may(const Before& b) { return b.ordered && !b.phone && !b.running && b.speed < 3; }

}  // namespace sky
