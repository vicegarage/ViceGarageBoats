#include "mods.h"

#include <cstring>

#include "host.h"
#include "rows.h"

namespace mods {

bool on(const calls::Handle& v, On& out) {
    out.n = 0;
    // _GET_MOD_ITEMS_ON_VEHICLE(vehicle, list): the game puts a list of its own where the second argument points (VISE's script array:
    // the count at +8, items of 4 bytes from +0x28). Read at once: the next native call may take that memory back.
    alignas(16) uint64_t list[2] = {};
    host::native(0xA94B764BC661FD57ull, {v.a, v.b, reinterpret_cast<uint64_t>(list)});
    const uint8_t* at = reinterpret_cast<const uint8_t*>(list[0]);
    uint32_t head[3] = {}, items[kMost] = {};
    if (!at || !rows::copy(head, at + 8, sizeof(head)) || head[2] != 4 || head[0] > kMost) return false;  // count, room, size of one
    if (head[0] && !rows::copy(items, at + 0x28, 4ull * head[0])) return false;
    for (uint32_t i = 0; i < head[0]; i++)
        if (items[i]) out.item[out.n] = items[i], out.slot[out.n++] = 0;
    for (int i = 0; i < out.n; i++) out.slot[i] = slotOf(out.item[i]);
    return true;
}
uint32_t slotOf(uint32_t item) {  // an item's slot never changes: asked once (a page of the shop asks for the same ones over and over)
    struct Known { uint32_t item, slot; };
    static Known known[1024];
    static int count = 0;
    for (int i = 0; i < count; i++)
        if (known[i].item == item) return known[i].slot;
    const uint32_t slot = static_cast<uint32_t>(host::native(0xAC7E989CA0303B7Aull, {item}));  // _GET_VEHICLE_MOD_ITEM_SLOT
    if (count < 1024) known[count++] = {item, slot};
    return slot;
}
void remove(const calls::Handle& v, uint32_t item) { host::native(0xBAF45734DD937C4Eull, {v.a, v.b, item}); }  // _REMOVE_MOD_ITEM_FROM_VEHICLE
void drop(const calls::Handle& v, uint32_t slot) {
    On o;
    if (!on(v, o)) return;
    for (int i = 0; i < o.n; i++)
        if (o.slot[i] == slot) remove(v, o.item[i]);
}
void set(On& o, uint32_t slot, uint32_t item) {
    int n = 0;
    for (int i = 0; i < o.n; i++)
        if (o.slot[i] != slot) o.slot[n] = o.slot[i], o.item[n++] = o.item[i];
    if (item && n < kMost) o.slot[n] = slot, o.item[n++] = item;
    o.n = n;
}
void add(On& o, uint32_t slot, uint32_t item) {
    if (item && !has(o, item) && o.n < kMost) o.slot[o.n] = slot, o.item[o.n++] = item;
}
bool has(const On& o, uint32_t item) {
    for (int i = 0; i < o.n; i++)
        if (o.item[i] == item) return true;
    return false;
}
bool become(const calls::Handle& v, const On& want) {
    On now;
    if (!on(v, now)) return false;
    // Several in one slot stay only when they go on in the same frame: one put on later takes the place of all before it (watched 2026-12-24).
    // So where a slot of several changes, all in it comes off, and only when it is empty, the next time this is asked, all goes on anew: on in the
    // frame in which the others come off, and one of them stays alone (seen in the shop the same day).
    const auto anew = [&](uint32_t slot) {
        int n = 0, before = 0;
        bool other = false;
        for (int i = 0; i < want.n; i++)
            if (want.slot[i] == slot) n++, other |= !has(now, want.item[i]);
        for (int i = 0; i < now.n; i++)
            if (now.slot[i] == slot) before++, other |= !has(want, now.item[i]);
        return other && (n > 1 || before > 1);
    };
    const auto empty = [&](uint32_t slot) {
        for (int i = 0; i < now.n; i++)
            if (now.slot[i] == slot) return false;
        return true;
    };
    bool same = true;
    for (int i = 0; i < now.n; i++)
        if (!has(want, now.item[i]) || anew(now.slot[i])) remove(v, now.item[i]), same = false;
    for (int i = 0; i < want.n; i++)
        if (anew(want.slot[i]) && !empty(want.slot[i])) same = false;
        else if (!has(now, want.item[i])) host::native(0xF8D9720AB9633C40ull, {v.a, v.b, want.item[i]}), same = false;  // _ADD_MOD_ITEM_TO_VEHICLE
    return same;
}
bool dirty(const calls::Handle& v) {
    const uint32_t bits = static_cast<uint32_t>(host::native(0x08DEC77710F86AAAull, {v.a, v.b}));  // GET_VEHICLE_DIRT_LEVEL
    float level = 0;
    memcpy(&level, &bits, 4);
    return level > 0.05f;
}
void wash(const calls::Handle& v) {
    drop(v, kDirtSlot);
    host::native(0x116EA2F58A73CB9Full, {v.a, v.b, 0});  // SET_VEHICLE_DIRT_LEVEL
    host::native(0x5575CDEB38C8B5A0ull, {v.a, v.b, 0});  // _SET_INTERIOR_DIRT_LEVEL
    host::native(0x64F3F1110638A77Eull, {v.a, v.b});     // _RESET_ALL_VEHICLE_DIRT
}
uint32_t in(const On& o, uint32_t slot) {
    for (int i = 0; i < o.n; i++)
        if (o.slot[i] == slot) return o.item[i];
    return 0;
}

}  // namespace mods
