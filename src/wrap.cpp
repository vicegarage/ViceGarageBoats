#include "wrap.h"

#include <windows.h>

#include <string>

#include "game.h"
#include "sign_model.h"
#include "signs.h"

namespace wrap {
namespace {

using calls::bits;
using calls::Handle;
using calls::two;
constexpr float kBelow = 8;  // m under the truck: there the pieces come, out of sight, before they are put on

struct Worn {
    Handle truck, piece[kCount];
    calls::Vec spot;
    ULONGLONG since = 0, asked[kCount] = {};
    int tries[kCount] = {};
    bool on = false, whole = false;
};
Worn g_worn[4];  // the truck that brings a boat now, and earlier ones that are still about

uint64_t model(int i) { return signs::key64((std::string("vg_boathoes_wrap_") + kPieces[i].name).c_str()); }
Handle standing(int i, const calls::Vec& p) {  // GET_CLOSEST_OBJECT_OF_TYPE: it measures to the nearest side of the model, and the side pieces begin .7 m from their own point
    Handle h;
    h.a = host::native(0xB6C9BC961EBC05DDull, {two(p.x, p.y), bits(p.z), bits(2.f), model(i), 0, 0}, &h.b);
    return h;
}
void remove(Handle& h) {  // DELETE_OBJECT
    alignas(16) uint64_t at[2] = {h.a, h.b};
    if (calls::exists(h)) host::native(0x78DD3D9C6CE6EBD9ull, {reinterpret_cast<uint64_t>(at)});
    h = {};
}
bool fixed(const Handle& h) { return host::native(0x40A63F48119529C5ull, {h.a, h.b}) & 0xFF; }  // IS_ENTITY_ATTACHED
void fix(const Handle& h, const Handle& truck, const Piece& p) {
    const auto bone = [&](const char* name) { return static_cast<int32_t>(host::native(0x3893EDB145357016ull, {truck.a, truck.b, signs::key32(name)})); };  // GET_ENTITY_BONE_INDEX_BY_NAME
    const int32_t own = bone(p.bone);
    const bool has = own >= 0;
    if (!has) game::logf("the wrap: this truck has no \"%s\"", p.bone);
    host::native(0x54F86920946442C7ull, {h.a, h.b, truck.a, truck.b, static_cast<uint64_t>(static_cast<int64_t>(has ? own : bone("chassis"))), has ? 0 : two(p.x, p.y), has ? 0 : bits(p.z), 0, 0, 0, 0, 0, 0, 2});  // ATTACH_ENTITY_TO_ENTITY: place, turn, four switches, order of the turns
}
// One a frame, and again only after a while: one that comes twice would stay under the ground.
void ask(Worn& w, ULONGLONG now) {
    for (int i = 0; i < kCount; i++) {
        if (w.piece[i] || w.tries[i] > 2 || (w.asked[i] && now - w.asked[i] < 6000)) continue;
        w.asked[i] = now, w.tries[i]++;
        const int r = static_cast<int32_t>(host::native(0x5649534543524F31ull, {model(i), two(w.spot.x, w.spot.y), bits(w.spot.z), 0}));  // VISE::_CREATE_OBJECT
        if (r != 1) game::logf("the wrap: \"%s\" could not be made (%d)", kPieces[i].name, r);
        return;
    }
}

}  // namespace

void on(const Handle& truck) {
    if (!signs::wrapThere()) return;
    for (Worn& w : g_worn) {
        if (w.on) continue;
        w = {}, w.truck = truck, w.spot = calls::position(truck), w.spot.z -= kBelow, w.on = true, w.since = GetTickCount64();
        return;
    }
}
bool busy() {
    for (const Worn& w : g_worn)
        if (w.on && !w.whole && calls::exists(w.truck)) return true;
    return false;
}
void frame() {
    const ULONGLONG now = GetTickCount64();
    for (Worn& w : g_worn) {
        if (!w.on) continue;
        const bool gone = !calls::exists(w.truck);
        int left = 0;
        for (int i = 0; i < kCount; i++) {
            if (!w.piece[i] && !w.whole) {
                if (const Handle h = standing(i, w.spot); calls::exists(h)) w.piece[i] = h;
                else left++;
            }
            if (!w.piece[i]) continue;
            if (gone) remove(w.piece[i]);
            else if (!w.whole && !fixed(w.piece[i])) fix(w.piece[i], w.truck, kPieces[i]);
        }
        if (gone && (!left || now - w.since > 60000)) { w = {}; continue; }  // one that was asked for can still come
        if (gone || w.whole) continue;
        if (!left) {
            for (const Handle& h : w.piece) left += !fixed(h);
            if (!left) w.whole = true, game::logf("the truck wears its wrap after %llu ms", now - w.since);
        } else ask(w, now);
        if (left && now - w.since > 20000) w.whole = true, game::logf("the truck goes without %d of the %d pieces of its wrap", left, kCount);
    }
}
void stop() {
    for (Worn& w : g_worn) {
        for (int i = 0; w.on && i < kCount; i++) {
            if (!w.piece[i] && !w.whole) w.piece[i] = standing(i, w.spot);
            remove(w.piece[i]);
        }
        w = {};
    }
}
void forget() { for (Worn& w : g_worn) w = {}; }

}  // namespace wrap
