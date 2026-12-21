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
    char id[24] = "", label[64] = "", icon[8] = "", title[32] = "", desc[96] = "", price[20] = "", status[80] = "", sign[8] = "", act[8] = "";
    bool off = false, gain = false, lacking = false;  // lacking: not enough money
};
struct Bar { char name[24] = ""; int value = 0; };                 // value: tenths, 0 to 100
struct Fact { char name[24] = "", text[32] = ""; };
struct State {
    char title[64] = "", make[40] = "", model[40] = "", bank[20] = "";
    int bars = 0, facts = 0, rating = 0;  // the card's second and third page; an empty one is not shown
    Bar bar[5];
    Fact fact[6];
    bool busy = false;
    int services = 0, stored = 0;
    Row service[4], boat[64];
};

struct Out {
    char* p;
    size_t cap, n = 0;
    bool ok = true;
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
    void flag(const char* name, bool v) { raw(",\""), raw(name), raw(v ? "\":true" : "\":false"); }
    void num(const char* name, int v) {
        char b[16];
        snprintf(b, sizeof(b), "%d", v);
        raw(",\""), raw(name), raw("\":"), raw(b);
    }
};
inline void rows(Out& o, const char* name, const Row* r, int n) {
    o.raw(",\""), o.raw(name), o.raw("\":[");
    for (int i = 0; i < n; i++) {
        o.raw(i ? ",{\"id\":" : "{\"id\":"), o.str(r[i].id);
        o.field("label", r[i].label), o.field("icon", r[i].icon), o.field("title", r[i].title), o.field("desc", r[i].desc), o.field("price", r[i].price);
        o.field("status", r[i].status), o.field("sign", r[i].sign), o.field("act", r[i].act);
        o.flag("off", r[i].off), o.flag("gain", r[i].gain), o.flag("short", r[i].lacking), o.raw("}");
    }
    o.raw("]");
}
// Its length, or 0 when it doesn't fit.
inline size_t stateJson(const State& s, char* to, size_t cap) {
    Out o{to, cap};
    o.raw("{\"v\":1,\"open\":true"), o.flag("busy", s.busy), o.field("title", s.title), o.field("bank", s.bank), o.field("make", s.make), o.field("model", s.model);
    o.num("rating", s.rating), o.raw(",\"bars\":[");
    for (int i = 0; i < s.bars; i++) o.raw(i ? ",{\"name\":" : "{\"name\":"), o.str(s.bar[i].name), o.num("value", s.bar[i].value), o.raw("}");
    o.raw("],\"facts\":[");
    for (int i = 0; i < s.facts; i++) o.raw(i ? ",{\"name\":" : "{\"name\":"), o.str(s.fact[i].name), o.field("text", s.fact[i].text), o.raw("}");
    o.raw("]");
    rows(o, "services", s.service, s.services), rows(o, "stored", s.boat, s.stored), o.raw("}");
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

enum class What { none, here, exit, row };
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
    else if (!strcmp(w, "row") && value(json, "list", l, sizeof(l)) && value(json, "id", d.id, sizeof(d.id))) d.what = What::row, d.list = atoi(l);
    return d;
}

}  // namespace shop::wire
