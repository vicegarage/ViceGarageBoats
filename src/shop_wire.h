// What the plugin and the shop's menu (shop.luau) say to each other over VISE's event bus, as JSON. No allocation, nothing of Windows.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace shop::wire {

constexpr int kVersion = 1;

struct Row {
    char id[24] = "", label[96] = "", icon[8] = "", title[32] = "", desc[96] = "", price[20] = "", status[200] = "", sign[8] = "", act[8] = "";
    bool off = false, gain = false, lacking = false;  // lacking: not enough money
    int would[2] = {-1, -1};  // an upgrade: what the first bars of the card would be with it; -1: nothing to say
    int rgb = -1;  // a paint: its colour 0xRRGGBB for the swatch; -1 none
};
struct Bar { char name[24] = ""; int value = 0; };                 // value: tenths, 0 to 100
struct Fact { char name[24] = "", text[64] = ""; };
struct State {
    char title[64] = "", make[40] = "", model[40] = "", bank[20] = "";
    int bars = 0, facts = 0, rating = 0;  // the card's second and third page; an empty one is not shown
    Bar bar[5];
    Fact fact[6];
    bool busy = false;
    // The tabs, as the car mod shops have them: Services, Cosmetics, Performance, and the boats.
    int services = 0, cosmetics = 0, performances = 0, stored = 0, bodyworks = 0;  // bodywork: the boat's parts, a tab as in the car mod shops
    Row service[6], cosmetic[16], performance[8], boat[64], bodywork[48];
    char ask[120] = "";    // a question over the menu, to be answered with yes or no
    char under[32] = "";  // the page the open one was opened from, if any: its name
    char page[32] = "";  // a page is open (Respray, Engine ...): its rows are sub, and the boats are not sent
    int subs = 0;
    Row sub[64];
    // Respray, drawn as the car mod shops draw it: a row of swatches (sub: the colours of one group), the groups as tabs under it, and
    // the paint type over it, changed with up and down.
    bool swatch = false;
    bool step = false;  // a page of one choice at a time, left and right, as the car mod shops' part and upgrade pages
    int groups = 0, groupAt = 0;
    char group[16][16] = {};
    char type[32] = "";
    int typeAt = 0, types = 0;
};

// Texts are kept in English and turned into the game's language as they are written: words::get, or as they are.
using Say = const char* (*)(const char*);
inline const char* asItIs(const char* text) { return text; }

struct Out {
    char* p;
    size_t cap, n = 0;
    bool ok = true;
    Say say = asItIs;
    void raw(const char* s) {
        const size_t l = strlen(s);
        if (!ok || n + l >= cap) { ok = false; return; }
        memcpy(p + n, s, l + 1), n += l;
    }
    void str(const char* s) {
        raw("\"");
        for (; *s; s++) {
            const unsigned char c = static_cast<unsigned char>(*s);
            char e[8] = {};
            if (c == '"' || c == '\\') e[0] = '\\', e[1] = static_cast<char>(c);
            else if (c < 0x20) snprintf(e, sizeof(e), "\\u%04x", c);
            else e[0] = static_cast<char>(c);
            raw(e);
        }
        raw("\"");
    }
    void field(const char* name, const char* v) { raw(",\""), raw(name), raw("\":"), str(v); }
    void says(const char* name, const char* v) { field(name, say(v)); }
    void flag(const char* name, bool v) { raw(",\""), raw(name), raw(v ? "\":true" : "\":false"); }
    void num(const char* name, int v) {
        char b[16];
        snprintf(b, sizeof(b), "%d", v);
        raw(",\""), raw(name), raw("\":"), raw(b);
    }
};
// common: on a page of swatches most rows have the same price, status and flags. Those are written once, as "all", and a row carries
// them only where it differs (a page of 52 paints the player can't pay for was dropped as too big, and the menu stood still, 2026-12-22).
inline void rows(Out& o, const char* name, const Row* r, int n, bool common = false) {
    const Row* c = nullptr;
    if (common && n >= 3) {
        const auto same = [](const Row& a, const Row& b) { return !strcmp(a.price, b.price) && !strcmp(a.status, b.status) && !strcmp(a.act, b.act) && a.off == b.off && a.lacking == b.lacking; };
        c = same(r[0], r[1]) || same(r[0], r[2]) ? &r[0] : &r[1];
        o.raw(",\"all\":{\"price\":"), o.str(c->price), o.says("status", c->status), o.says("act", c->act), o.flag("off", c->off), o.flag("short", c->lacking), o.raw("}");
    }
    o.raw(",\""), o.raw(name), o.raw("\":[");
    for (int i = 0; i < n; i++) {
        // Only what a row has: VISE drops a message that is too big for Luau (a page of 52 paints was, 2026-12-21). The menu takes a
        // missing text as empty, a missing flag as false, and a missing title as the label.
        const Row& w = r[i];
        o.raw(i ? ",{\"id\":" : "{\"id\":"), o.str(w.id);
        const auto text = [&o](const char* name, const char* v) { if (*v) o.says(name, v); };
        text("label", w.label), text("icon", w.icon), text("desc", w.desc), text("sign", w.sign);
        if (c) {
            if (strcmp(w.price, c->price)) o.field("price", w.price);
            if (strcmp(w.status, c->status)) o.says("status", w.status);
            if (strcmp(w.act, c->act)) o.says("act", w.act);
            if (w.off != c->off) o.flag("off", w.off);
            if (w.lacking != c->lacking) o.flag("short", w.lacking);
        } else {
            text("price", w.price), text("status", w.status), text("act", w.act);
            if (w.off) o.flag("off", true);
            if (w.lacking) o.flag("short", true);
        }
        if (strcmp(w.title, w.label)) text("title", w.title);
        if (w.gain) o.flag("gain", true);
        if (w.rgb >= 0) o.num("rgb", w.rgb);
        if (w.would[0] >= 0) o.num("w1", w.would[0]), o.num("w2", w.would[1]);
        o.raw("}");
    }
    o.raw("]");
}
// Its length, or 0 when it doesn't fit.
inline size_t stateJson(const State& s, char* to, size_t cap, Say say = asItIs) {
    Out o{to, cap};
    o.say = say;
    o.raw("{\"v\":1,\"open\":true"), o.flag("busy", s.busy), o.field("title", s.title), o.field("bank", s.bank), o.field("make", s.make), o.field("model", s.model);
    o.num("rating", s.rating), o.raw(",\"bars\":[");
    for (int i = 0; i < s.bars; i++) o.raw(i ? ",{\"name\":" : "{\"name\":"), o.str(say(s.bar[i].name)), o.num("value", s.bar[i].value), o.raw("}");
    o.raw("],\"facts\":[");
    for (int i = 0; i < s.facts; i++) o.raw(i ? ",{\"name\":" : "{\"name\":"), o.str(say(s.fact[i].name)), o.says("text", s.fact[i].text), o.raw("}");
    o.raw("]");
    o.says("page", s.page);
    if (strcmp(say(s.page), s.page)) o.field("key", s.page);  // the menu knows a page by its English name
    if (s.under[0]) o.says("under", s.under);
    if (s.ask[0]) o.field("ask", s.ask);
    if (s.step) o.flag("step", true);
    if (s.swatch) {
        o.flag("swatch", true), o.raw(",\"groups\":[");
        for (int i = 0; i < s.groups; i++) o.raw(i ? "," : ""), o.str(say(s.group[i]));
        o.raw("]"), o.num("group", s.groupAt);
        if (s.types && say(s.type) != s.type) o.field("finish", s.type);  // the menu draws it by its English name
        if (s.types) o.says("type", s.type), o.num("typeAt", s.typeAt), o.num("types", s.types);
    }
    rows(o, "services", s.service, s.services), rows(o, "cosmetics", s.cosmetic, s.cosmetics), rows(o, "performance", s.performance, s.performances);
    rows(o, "bodywork", s.bodywork, s.page[0] ? 0 : s.bodyworks), rows(o, "stored", s.boat, s.page[0] ? 0 : s.stored), rows(o, "sub", s.sub, s.page[0] ? s.subs : 0, s.swatch), o.raw("}");
    return o.ok ? o.n : 0;
}

// The menus' own texts: {"v":1,"words":{"BACK":"..."}}, only those that have a translation. 0: it doesn't fit.
inline size_t wordsJson(const char* const* texts, int n, char* to, size_t cap, Say say) {
    Out o{to, cap};
    o.raw("{\"v\":1,\"words\":{");
    bool any = false;
    for (int i = 0; i < n; i++)
        if (const char* t = say(texts[i]); strcmp(t, texts[i])) o.raw(any ? "," : ""), o.str(texts[i]), o.raw(":"), o.str(t), any = true;
    o.raw("}}");
    return o.ok ? o.n : 0;
}

// 1234567 as 1,234,567, with what goes in front.
inline void dollars(char* to, size_t cap, uint64_t v, const char* front = "") {
    char d[24], g[32];
    const int n = snprintf(d, sizeof(d), "%llu", static_cast<unsigned long long>(v));
    int k = 0;
    for (int i = 0; i < n; i++) {
        if (i && (n - i) % 3 == 0) g[k++] = ',';
        g[k++] = d[i];
    }
    g[k] = 0;
    snprintf(to, cap, "%s%s", front, g);
}

// back: from a page to its tab; hover: the row chosen on a page (to show it); group, type: another group or paint type on Respray (id: which)
enum class What { none, here, exit, row, back, hover, group, type };
struct Do {
    What what = What::none;
    int list = 0;
    char id[24] = "";
};
// A text or number called name in a flat object, without escapes.
inline bool value(const char* json, const char* name, char* to, size_t cap) {
    char k[32];
    snprintf(k, sizeof(k), "\"%s\"", name);
    const char* at = strstr(json, k);
    if (!at) return false;
    at += strlen(k);
    while (*at == ' ' || *at == ':') at++;
    const bool quoted = *at == '"';
    if (quoted) at++;
    size_t n = 0;
    for (; *at && (quoted ? *at != '"' : (*at != ',' && *at != '}' && *at != ' ')); at++) {
        if (*at == '\\' || n + 1 >= cap) return false;
        to[n++] = *at;
    }
    to[n] = 0;
    return n > 0;
}
inline Do readDo(const char* json) {
    Do d;
    char v[24], w[16], l[24];
    if (!value(json, "v", v, sizeof(v)) || atoi(v) != kVersion || !value(json, "what", w, sizeof(w))) return d;
    if (!strcmp(w, "here")) d.what = What::here;
    else if (!strcmp(w, "exit")) d.what = What::exit;
    else if (!strcmp(w, "back")) d.what = What::back;
    else if (!strcmp(w, "hover") && value(json, "id", d.id, sizeof(d.id))) d.what = What::hover;
    else if (!strcmp(w, "group") && value(json, "id", d.id, sizeof(d.id))) d.what = What::group;
    else if (!strcmp(w, "type") && value(json, "id", d.id, sizeof(d.id))) d.what = What::type;
    else if (!strcmp(w, "row") && value(json, "list", l, sizeof(l)) && value(json, "id", d.id, sizeof(d.id))) d.what = What::row, d.list = atoi(l);
    return d;
}

}  // namespace shop::wire
