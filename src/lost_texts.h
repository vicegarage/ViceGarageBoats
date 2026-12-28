// What the player reads about boats and marinas that a save lost.
#pragma once
#include <string>
#include <vector>

namespace lost_texts {

struct Count {
    int boats = 0, marinas = 0;  // that can be brought back
    int unknown = 0;             // boats whose look is not known, or which this version doesn't know
    std::vector<std::string> names;  // of the boats, then of the marinas
    bool any() const { return boats || marinas || unknown; }
    bool can() const { return boats || marinas; }
};
inline std::string number(int n, const char* one, const char* more) { return n == 1 ? std::string("1 ") + one : std::to_string(n) + " " + more; }
inline std::string both(int boats, int marinas) {
    const std::string b = number(boats, "boat", "boats"), m = number(marinas, "marina", "marinas");
    return !marinas ? b : !boats ? m : b + " and " + m;
}
inline std::string message(const Count& c) {
    const int boats = c.boats + c.unknown, all = boats + c.marinas;
    return both(boats, c.marinas) + (all == 1 ? " is" : " are") + " missing from this save." + (!c.can() ? "" : std::string(" The Boats tab of the ViceGarage app can bring ") + (all == 1 ? "it" : "them") + " back.");
}
inline std::string label(const Count& c) {
    if (!c.can()) return number(c.unknown, "boat is missing", "boats are missing");
    return "Bring back " + (c.boats && c.marinas ? both(c.boats, c.marinas) : c.marinas ? number(c.marinas, "missing marina", "missing marinas") : number(c.boats, "missing boat", "missing boats"));
}
// The app has room for about 90 letters under its list.
inline std::string note(const Count& c) {
    const std::string cannot = !c.unknown ? "" : c.can() ? " " + std::to_string(c.unknown) + " can't be: look not known." : c.unknown == 1 ? "It can't be brought back: its look is not known." : "They can't be brought back: their look is not known.";
    std::string s;
    size_t n = 0;
    const auto rest = [&](size_t from) { return from < c.names.size() ? " and " + std::to_string(c.names.size() - from) + " more" : std::string(); };
    for (; n < c.names.size(); n++) {
        const std::string with = s + (n ? ", " : "") + c.names[n];
        if (with.size() + rest(n + 1).size() + 1 + cannot.size() > 90 && n) break;
        s = with;
    }
    if (!s.empty()) s += rest(n) + ".";
    return !c.can() ? cannot : s + cannot;
}
inline std::string ask(const Count& c) {
    const std::string which = note(c);  // here too: under a list this long the app shows no notes
    return "Bring back " + both(c.boats, c.marinas) + "?" + (which.empty() ? "" : " " + which) + (!c.boats ? "" : c.boats == 1 ? " It gets its old berth if free." : " They get their old berths if free.") + " It costs nothing.";
}
inline std::string forget(const Count& c) {
    const int boats = c.boats + c.unknown, all = boats + c.marinas;
    return std::string("Forget ") + (all == 1 ? "this " : "these ") + (all == 1 ? boats ? "boat" : "marina" : both(boats, c.marinas)) + "? " + (all == 1 ? "It" : "They") + " can't be brought back after that.";
}
inline std::string done(int boats, int marinas, int noBerth, int failed) {
    std::string s = boats || marinas ? both(boats, marinas) + (boats + marinas == 1 ? " is back." : " are back.") : "";
    if (noBerth) s += (s.empty() ? "" : " ") + number(noBerth, "boat has", "boats have") + " no free berth: make room or buy a marina, then ask again.";
    if (failed) s += (s.empty() ? "" : " ") + number(failed, "boat", "boats") + " could not be brought back.";
    return s.empty() ? "Nothing could be brought back." : s;
}

}  // namespace lost_texts
