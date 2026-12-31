// What the player reads about boats and marinas that a save lost. Whole sentences, so that they can be translated (words.h); get: words::get, or english for the log.
#pragma once
#include <string>
#include <vector>

#include "words.h"

namespace lost_texts {

using Get = const char* (*)(const char*);
inline const char* english(const char* text) { return text; }

struct Count {
    int boats = 0, marinas = 0;  // that can be brought back
    int unknown = 0;             // boats whose look is not known, or which this version doesn't know
    std::vector<std::string> names;  // of the boats, then of the marinas
    bool any() const { return boats || marinas || unknown; }
    bool can() const { return boats || marinas; }
};

inline std::string counted(int n, const char* one, const char* more, Get get) { return n == 1 ? get(one) : words::filled(get(more), {{"count", words::Number(n)}}); }
inline std::string boats(int n, Get get = words::get) { return counted(n, EN("1 boat"), EN("{count} boats"), get); }
inline std::string both(int boats, int marinas, Get get) {
    const std::string c = lost_texts::boats(boats, get), l = counted(marinas, EN("1 marina"), EN("{count} marinas"), get);
    return !marinas ? c : !boats ? l : words::filled(get(EN("{boats} and {marinas}")), {{"boats", c.c_str()}, {"marinas", l.c_str()}});
}
inline std::string with(const char* text, const std::string& what) { return words::filled(text, {{"what", what.c_str()}}); }
inline std::string message(const Count& c, Get get = words::get) {
    const int boats = c.boats + c.unknown, all = boats + c.marinas;
    const std::string s = with(all == 1 ? get(EN("{what} is missing from this save.")) : get(EN("{what} are missing from this save.")), both(boats, c.marinas, get));
    return !c.can() ? s : s + " " + (all == 1 ? get(EN("The Boats tab of the ViceGarage app can bring it back.")) : get(EN("The Boats tab of the ViceGarage app can bring them back.")));
}
inline std::string label(const Count& c, Get get = words::get) {
    if (!c.can()) return counted(c.unknown, EN("1 boat is missing"), EN("{count} boats are missing"), get);
    return with(get(EN("Bring back {what}")), c.boats && c.marinas ? both(c.boats, c.marinas, get) : c.marinas ? counted(c.marinas, EN("1 missing marina"), EN("{count} missing marinas"), get) : counted(c.boats, EN("1 missing boat"), EN("{count} missing boats"), get));
}
// The app has room for about 90 letters under its list.
inline std::string note(const Count& c, Get get = words::get) {
    if (!c.can()) return c.unknown == 1 ? get(EN("It can't be brought back: its look is not known.")) : c.unknown ? get(EN("They can't be brought back: their look is not known.")) : "";
    const std::string cannot = c.unknown ? " " + words::filled(get(EN("{count} can't be: look not known.")), {{"count", words::Number(c.unknown)}}) : "";
    // the first names, and how many more there are
    const auto list = [&](const std::string& some, size_t from) {
        return from < c.names.size() ? words::filled(get(EN("{list} and {count} more")), {{"list", some.c_str()}, {"count", words::Number(static_cast<long long>(c.names.size() - from))}}) : some;
    };
    std::string s;
    size_t n = 0;
    for (; n < c.names.size(); n++) {
        const std::string more = s + (n ? ", " : "") + c.names[n];
        if (n && list(more, n + 1).size() + 1 + cannot.size() > 90) break;
        s = more;
    }
    return (s.empty() ? "" : words::filled(get(EN("{list}.")), {{"list", list(s, n).c_str()}})) + cannot;
}
inline std::string ask(const Count& c, Get get = words::get) {
    const std::string which = note(c, get);  // here too: under a list this long the app shows no notes
    std::string s = with(get(EN("Bring back {what}?")), both(c.boats, c.marinas, get));
    if (!which.empty()) s += " " + which;
    if (c.boats) s += std::string(" ") + (c.boats == 1 ? get(EN("It gets its old berth if free.")) : get(EN("They get their old berths if free.")));
    return s + " " + get(EN("It costs nothing."));
}
inline std::string forget(const Count& c, Get get = words::get) {
    const int boats = c.boats + c.unknown, all = boats + c.marinas;
    if (all == 1) return boats ? get(EN("Forget this boat? It can't be brought back after that.")) : get(EN("Forget this marina? It can't be brought back after that."));
    return with(get(EN("Forget these {what}? They can't be brought back after that.")), both(boats, c.marinas, get));
}
inline std::string done(int boats, int marinas, int noBerth, int failed, Get get = words::get) {
    std::string s;
    const auto add = [&](const std::string& t) { s += (s.empty() ? "" : " ") + t; };
    if (boats || marinas) add(with(boats + marinas == 1 ? get(EN("{what} is back.")) : get(EN("{what} are back.")), both(boats, marinas, get)));
    if (noBerth) add(counted(noBerth, EN("1 boat has no free berth: make room or buy a marina, then ask again."), EN("{count} boats have no free berth: make room or buy a marina, then ask again."), get));
    if (failed) add(counted(failed, EN("1 boat could not be brought back."), EN("{count} boats could not be brought back."), get));
    return s.empty() ? get(EN("Nothing could be brought back.")) : s;
}

}  // namespace lost_texts
