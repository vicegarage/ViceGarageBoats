#include "shop.h"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <memory>

#include "boats.h"
#include "carried.h"
#include "dock.h"
#include "gear.h"
#include "rods.h"
#include "stats.h"
#include "game_calls.h"
#include "game.h"
#include "gifts.h"
#include "hooks.h"
#include "listing.h"
#include "lost_boats.h"
#include "mods.h"
#include "owned.h"
#include "paint_rgb.h"
#include "paints.h"
#include "part_names.h"
#include "worn.h"
#include "floats.h"
#include "part_clash.h"
#include "parts.h"
#include "sale.h"
#include "script_file.h"
#include "settings.h"
#include "shop_wire.h"
#include "shops.h"
#include "stands.h"
#include "upgrades.h"
#include "views.h"
#include "sight.h"
#include "vise.h"
#include "shop_todo.h"
#include "sign_model.h"
#include "words.h"
#ifdef VGB_EDITOR  // a test build: the views are being made in the game (views.h)
#include VGB_EDITOR
#endif

namespace shop {
namespace {

using calls::bits;
using calls::Handle;

constexpr char kState[] = "vicegarage.boatshop.state", kAsk[] = "vicegarage.boatshop.ask", kDo[] = "vicegarage.boatshop.do";
constexpr char kOpen[] = "ViceGarageBoats-shop";  // set while a boat is held: a copy of the mod that is loaded then lets it go
constexpr float kDegree = .0174532925f;

// ---- the script ----
vise_handle_t g_sub{};
SRWLOCK g_lock = SRWLOCK_INIT;
Todo g_todo;
bool g_here = false;
ScriptFile g_file;

void VISE_CALL heard(void*, vise_str_view_t, vise_str_view_t payload) {
    char in[256];
    if (payload.len >= sizeof(in)) return;
    memcpy(in, payload.data, payload.len), in[payload.len] = 0;
    const wire::Do d = wire::readDo(in);
    AcquireSRWLockExclusive(&g_lock);
    if (d.what == wire::What::here) g_here = true;
    else g_todo.add(d, GetTickCount64());
    ReleaseSRWLockExclusive(&g_lock);
}
wire::Do next() {
    AcquireSRWLockExclusive(&g_lock);
    const wire::Do d = g_todo.next();
    ReleaseSRWLockExclusive(&g_lock);
    return d;
}
void forget() {
    AcquireSRWLockExclusive(&g_lock);
    g_todo.forget();
    ReleaseSRWLockExclusive(&g_lock);
}
struct AtWork {  // as long as a row is carried out
    static void is(bool on) {
        AcquireSRWLockExclusive(&g_lock);
        g_todo.atWork(on);
        ReleaseSRWLockExclusive(&g_lock);
    }
    AtWork() { is(true); }
    ~AtWork() { is(false); }
};

// ---- the boat in the shop ----
float asFloat(uint64_t v) {
    const uint32_t u = static_cast<uint32_t>(v);
    float f;
    memcpy(&f, &u, 4);
    return f;
}
float body(const Handle& v) { return asFloat(host::native(0x81CC3E91BDEEC47Aull, {v.a, v.b})); }    // GET_VEHICLE_BODY_HEALTH
float engine(const Handle& v) { return asFloat(host::native(0xBC4DDF7E6F240053ull, {v.a, v.b})); }  // GET_VEHICLE_ENGINE_HEALTH
float lengthOf(const Handle& v) {
    alignas(16) float low[4] = {}, high[4] = {};
    const uint64_t model = host::native(0x6DEF2C9A2589560Cull, {v.a, v.b});
    if (!model) return 9;
    host::native(0x2FAB58182347222Aull, {model, reinterpret_cast<uint64_t>(low), reinterpret_cast<uint64_t>(high)});  // GET_MODEL_DIMENSIONS; it is loaded
    const float l = high[1] - low[1];
    return l > 1 && l < 60 ? l : 9;
}
// The game's text of that number. A boat's name has its item's.
void nameOf(uint32_t item, char* to, size_t cap, const char* none = EN("Boat")) {
    alignas(16) char t[256] = {};
    host::native(0x5649534554584C47ull, {item, reinterpret_cast<uint64_t>(t), sizeof(t)});  // VISE::_GET_TEXT_LABEL
    t[sizeof(t) - 1] = 0;
    snprintf(to, cap, "%s", t[0] ? t : none);
}

#ifdef VGB_EDITOR
Handle g_mine;               // the player's own boat, out of sight while others are tried in its place; null: it is the one in the shop
bool g_mineMarked = false;
uint64_t g_mineMark = 0;
bool trying() { return !!g_mine; }
#else
bool trying() { return false; }
#endif
using Placed = stands::Hand;  // moved by hand from where it stands by itself (views.h)
struct Open {
    int shop = -1, handle = 0;
    ULONGLONG mended = 0;  // when the page is to be filled again: the game tells the new health some frames after a repair
    Handle boat;
    float length = 9;
    Handle trailer;      // in the garage: the trailer the boat stands on
    float waterZ = 0;    // and where it is put back in the water
    sight::Vec stand;    // where it stands on the trailer
    bool outside = false;  // it is shown in the water meanwhile (its lights), the trailer waits
    bool inside() const { return trailer && !outside; }
    stands::Place at;    // what it stands on, and where both are; on stands and on the floor the trailer is under the floor, unseen
    float ends[4] = {};  // the boat's own low and high y and z
    float along = 0;     // how far along the garage the trailer stands: the camera goes with it
    Placed placed{};
    float turn = 0;      // degrees it is turned from the garage's heading (views.h)
    float heading() const { const shops::Shop& s = shops::kAll[shop]; return inside() ? s.garage.heading + turn : s.heading; }
    int frames = 0;      // since it went into the garage, counted while the hall is kept clear
    sight::Shot from, to, now;  // the camera: where it moves from and to, and is
    float nearer = 0;          // how much nearer to the boat halfway, of the distance: past walls and beams
    ULONGLONG since = 0;       // when it began to; 0: it stands still
    const sight::Focus* shown = nullptr;  // what it shows; null: the whole boat
    bool lit = false;     // its engine runs for the lights
    float sound = 1;      // and how good the engine was before
    bool marked = false; // and the garage's mark that it is the player's, taken off meanwhile
    uint64_t mark = 0;
};
Open g_open;
// A page under a tab, as the car mod shops have them: Respray and Parts (Cosmetics), Engine, Propeller and Turbo (Performance). Only for a
// registered boat: what is bought is kept with it (upgrades.h).
enum class Page { none, respray, parts, part, upgrade, gear, rods };  // parts: a list of them (the colors of the hull, the lights ...); part: one of them
Page g_page = Page::none;
// A colour is two items for each zone of the body, and a paint type one a zone (the game itself gives a boat
// another colour in each zone: seen on 60 boats it made, 2026-12-22). Respray paints them all; the other pages one zone each. Some boats
// have a fourth and a fifth zone (the game's own data, 2026-12-22).
int g_zone = 0;  // 0: the whole boat; 1 to 5: one zone
struct Zone { const char* id; const char* name; const char* about; };
constexpr Zone kZones[] = {
    {"respray", EN("Respray"), EN("Change the vehicle color to reduce recognition.")},
    {"respray1", EN("Primary Color"), EN("Paint the first color zone only.")},
    {"respray2", EN("Secondary Color"), EN("Paint the second color zone only.")},
    {"respray3", EN("Trim Color"), EN("Paint the third color zone only.")},
    {"respray4", EN("Accent Color"), EN("Paint the fourth color zone only.")},
    {"respray5", EN("Detail Color"), EN("Paint the fifth color zone only.")},
};
constexpr int kZoneCount = sizeof(kZones) / sizeof(kZones[0]);
const uint32_t* zoneColour(int c) { return paints::kColours[c].item + (g_zone ? 2 * (g_zone - 1) : 0); }
const parts::Model* modelHere();
// The upper and the lower hull have no colours of their own: a choice there says which of the boat's paints it wears (pictures of a 700 GT with
// each zone in another colour, 2026-12-23: what was called "White" was the primary paint, "Royal Blue" the fourth). Only the black is one.
constexpr uint32_t kUpperHull = 0x349B3AB8, kLowerHull = 0xA228DD7A;
const Zone& zoneCalled(int zone) {  // its name and words on this boat (worn.h)
    const parts::Model* m = modelHere();
    return kZones[calledZone(m ? m->model : 0, zone)];
}
int wornZone(uint32_t item) {  // 1 to 4; 0: not such a choice
    const Worn* w = wornBy(item);
    return w ? w->zone : 0;
}
int zonesHere() {  // the whole boat: three; four where the hull can wear the fourth; all five where it has one of the last two (the Airgator)
    const parts::Model* m = modelHere();
    if (!m) return 3;
    if (m->zones >> 3) return 5;
    for (int i = 0; i < m->count; i++)
        if (const uint32_t slot = parts::kParts[m->first + i].slot; slot == kUpperHull || slot == kLowerHull) return 4;
    return 3;
}
int zoneColours() { return g_zone ? 2 : 2 * zonesHere(); }
const uint32_t* zoneType(int type) { return paints::kTypes[type].item + (g_zone ? g_zone - 1 : 0); }
int zoneTypes() { return g_zone ? 1 : zonesHere(); }
int typesHere() { return paints::kTypeCount; }
int g_group = 0, g_type = 0, g_hover = -1;  // Respray: the group shown, the paint type shown, the colour shown (-1 none)
int g_part = 0;                             // a part's page: which of the model's parts
bool g_asked = false;                       // Sell was chosen: the menu asks whether it is meant
Where g_list = Where::hidden;               // the list of parts that is open, or that a part's page was opened from; hidden: none
int g_kind = 0;                             // an upgrade page: which of upgrades::kAll
struct Carried { const char* id; const char* name; const char* about; uint32_t price; };
constexpr Carried kCarried[carried::kGears] = {
    {"e0", EN("Scuba Gear"), EN("A dive vest with its tank. Hold the button beside it to change."), 1200},
};
constexpr Carried kRods{"r", EN("Fishing Rods"), EN("Rods in the boat's own holders. Take one, fish, and put it back."), 600};
int g_gear = 0, g_gearShown = -1;           // the page of one of those; what is shown for a look: 0 without, 1 and up at that spot, -1 as bought
// The lists the menu sends back with a row: its tabs, then a page.
enum List { kServices = 1, kCosmetics = 2, kPerformance = 3, kStored = 4, kPage = 5, kBodywork = 6 };
// What the car mod shops ask for a respray of each paint type (a '98 Stanier at Whisler Motorsport, 2026-12-21).
using paints::kTypePrice;
// While a page shows things on the boat: what it had when the page opened, and the slots changed since, to put back.
mods::On g_was;
// The names of the paints are in the text block of the game's car mod shops: loaded while a boat is in, unless the game has it already.
constexpr uint32_t kShopTexts = 0x990CAFBC;
bool g_loadedTexts = false;
void texts(bool on) {
    if (on && !g_loadedTexts && (host::native(0xCF71285B5BAF0D63ull, {kShopTexts}) & 0xFF)) host::native(0x0AEFBBF666EBA88Cull, {kShopTexts}), g_loadedTexts = true;  // DOES_TEXT_BLOCK_EXIST (the game knows it, not: it is loaded), TEXT_BLOCK_REQUEST, as the car shops do
    if (!on && g_loadedTexts) host::native(0xB256518B77DAB261ull, {kShopTexts}), g_loadedTexts = false;  // TEXT_BLOCK_DELETE
}
bool g_tried = false;     // something is on the boat for a look, not bought
mods::On g_look;          // what the boat in the shop should have on
calls::Handle g_lookOn;   // that boat
int g_settle = 0;         // frames left to see to it: an item can bring others with it (a Squalo's colour scheme repaints its hull)
void settle() {
    if (!g_settle) return;
    if (!calls::exists(g_lookOn)) return void(g_settle = 0);
    if (--g_settle % 4 == 0 && mods::become(g_lookOn, g_look)) g_settle = 0;
}
// What the boat has now (bought for it, else what it came with), with these on top; one slot can be left empty.
void wear(const uint32_t* items, int n, const uint32_t* more = nullptr, int m = 0, uint32_t empty = 0) {
    if (!calls::exists(g_open.boat) || !g_was.n) return;
    g_look = g_was;
    upgrades::overlay(upgrades::of(hooks::lookOf(g_open.boat.a, g_open.boat.b)), g_look);
    for (int i = 0; i < n; i++) mods::set(g_look, mods::slotOf(items[i]), items[i]);
    for (int i = 0; i < m; i++) mods::set(g_look, mods::slotOf(more[i]), more[i]);
    if (empty) mods::set(g_look, empty, 0);
    g_lookOn = g_open.boat, g_settle = 24, g_tried = n || m || empty;
    mods::become(g_open.boat, g_look);
}
void putBack() {
    if (g_tried) wear(nullptr, 0);
}
// The paint type the boat has: bought, else what it came with. 0 when neither is one of the shop's.
int typeOf(const upgrades::Boat& b) {
    for (int t = 0; t < typesHere(); t++) {
        const uint32_t slot = mods::slotOf(zoneType(t)[0]);
        if ((b.in(slot) ? b.in(slot) : mods::in(g_was, slot)) == zoneType(t)[0]) return t;
    }
    return 0;
}
// The parts the game has for this boat (parts.h), and what to call them.
const parts::Model* modelHere() {
    const boats::Kind* kind = dock::kindOf(g_open.boat);
    return kind ? parts::of(kind->model) : nullptr;
}
const parts::Model* partsHere() {
    const parts::Model* m = modelHere();
    return m && m->count ? m : nullptr;
}
const PartName* named(uint32_t slot) {
    for (const PartName& n : kPartNames)
        if (n.slot == slot) return &n;
    return nullptr;
}
// Where its page is. A motor that is the only one for a boat has none: there is nothing to choose (the user, 2026-12-24).
Where whereOf(const parts::Part& p) {
    const PartName* n = named(p.slot);
    return n && !(upgrades::needed(p.slot) && p.count < 2) ? n->where : Where::hidden;
}
void partName(const parts::Model& m, int at, char* to, size_t cap) {
    const uint32_t slot = parts::kParts[m.first + at].slot;
    for (const PartNameOn& o : kPartNamesOn)
        if (o.model == m.model && o.slot == slot) return void(snprintf(to, cap, "%s", o.name));
    const PartName* n = named(slot);
    snprintf(to, cap, "%s", n ? n->name : EN("Part"));
}
const parts::Item* itemOf(uint32_t item) {  // kNames is sorted
    int lo = 0, hi = parts::kNameCount - 1;
    while (lo <= hi) {
        const int at = (lo + hi) / 2;
        if (parts::kNames[at].item == item) return &parts::kNames[at];
        if (parts::kNames[at].item < item) lo = at + 1;
        else hi = at - 1;
    }
    return nullptr;
}
// The lists of parts under Cosmetics.
struct Group { const char* id; const char* name; const char* about; Where where; };
constexpr Group kGroups[] = {
    {"g0", EN("Hull & Deck Colors"), EN("Hull, deck, rails and canopy, each in its own color."), Where::hull},
    {"g1", EN("Interior Colors"), EN("Seats, dash and wheel, each in its own color."), Where::interior},
    {"g2", EN("Engine Colors"), EN("Casing and details of the engine."), Where::engine},
    {"g3", EN("Lights"), EN("Deck, cabin and underglow lights, shown out on the water. Best seen after dark."), Where::lights},
};
const Group* groupOf(Where w) {
    for (const Group& g : kGroups)
        if (g.where == w) return &g;
    return nullptr;
}
constexpr uint32_t kRestorePrice = 200;
constexpr uint32_t kPartPrice = 300;  // dollars for a part the game has no price for: the car mod shops ask $265 to $355 for a bodywork part (a Manchez, 2026-12-22)
// What the game asks for a part. As in the car mod shops: the part's shop item has the price. Of the parts offered here only liveries have one
// (all 766 items asked, 2026-12-22), and not each of them: one without costs what the cheapest of the same boat does.
uint32_t gamePrice(uint32_t item) {
    const uint32_t shopItem = item ? static_cast<uint32_t>(host::native(0x84DF289BC5755C43ull, {item})) : 0;  // _GET_ITEM_CATEGORY
    uint32_t dollars = 0;
    return shopItem && listing::price(shopItem, dollars) ? dollars : 0;
}
uint32_t partPrice(const parts::Part& p, uint32_t item) {
    if (const uint32_t own = gamePrice(item)) return own;
    uint32_t least = 0;
    for (int i = 0; i < p.count; i++)
        if (const uint32_t d = gamePrice(parts::kItems[p.first + i]); d && (!least || d < least)) least = d;
    return least ? least : kPartPrice;
}
// What the boat has in a part's slot: bought, else what it came with. 0: nothing.
uint32_t partNow(const upgrades::Boat& b, uint32_t slot) {
    const uint32_t item = b.in(slot) ? b.in(slot) : mods::in(g_was, slot);
    return item == upgrades::kNone ? 0 : item;
}
// A part's choices: "None" first where a boat may have nothing there, then the items. -1: not one of them.
bool canBeNone(const parts::Part& p) { return upgrades::several(p.slot) || ((p.optional || p.slot == upgrades::kLivery) && !upgrades::needed(p.slot)); }
struct Listed { const parts::Part* part = nullptr; uint32_t model = 0, item[128]; int n = 0; };
const Listed& listed(const parts::Part& p) {
    static Listed l;  // the menu is only filled and answered on the script's thread
    const parts::Model* m = modelHere();
    if (const uint32_t model = m ? m->model : 0; l.part != &p || l.model != model) l.part = &p, l.model = model, l.n = inOrder(model, parts::kItems + p.first, p.count < 128 ? p.count : 128, l.item);
    return l;
}
int choices(const parts::Part& p) { return listed(p).n + canBeNone(p); }
uint32_t choice(const parts::Part& p, int n) { return canBeNone(p) ? (n ? listed(p).item[n - 1] : 0) : listed(p).item[n]; }
// The choice of this part that an item on the boat is: itself, or the one it looks like where it is no choice.
uint32_t wornAs(const parts::Part& p, uint32_t item) {
    const parts::Model* here = modelHere();
    if (const LightOn* l = here && item ? lightOn(here->model, p.slot, item) : nullptr) return l->name ? item : l->like;
    for (int i = 0; i < p.count; i++)
        if (parts::kItems[p.first + i] == item) return item;
    for (const Alike& a : kAlike)
        if (a.item == item) return a.as;
    return item;
}
// What lies in a slot that takes several: bought, else what the boat came with.
struct Lying { uint32_t slot[upgrades::kItems], item[upgrades::kItems]; int n = 0; };
void lyingIn(const upgrades::Boat& b, uint32_t slot, Lying& l) {
    const auto put = [&](uint32_t item) { if (l.n < upgrades::kItems) l.slot[l.n] = slot, l.item[l.n++] = item; };
    if (b.in(slot)) {
        for (int i = 0; i < b.mods; i++)
            if (b.mod[i].slot == slot && b.mod[i].item != upgrades::kNone) put(b.mod[i].item);
    } else
        for (int i = 0; i < g_was.n; i++)
            if (g_was.slot[i] == slot) put(g_was.item[i]);
}
Lying lying(const upgrades::Boat& b, uint32_t slot = 0) {  // 0: in all of them
    Lying l;
    if (slot) return lyingIn(b, slot, l), l;
    const parts::Model* m = partsHere();
    for (int i = 0; m && i < m->count; i++)
        if (const uint32_t s = parts::kParts[m->first + i].slot; upgrades::several(s)) lyingIn(b, s, l);
    return l;
}
bool lies(const Lying& l, uint32_t item) {
    for (int i = 0; i < l.n; i++)
        if (l.item[i] == item) return true;
    return false;
}
uint32_t inTheWayOf(const Lying& l, uint32_t item) {  // what lies where that would go; 0: there is room
    for (int i = 0; i < l.n; i++)
        if (l.item[i] != item && gear::clash(l.item[i], item)) return l.item[i];
    return 0;
}
// A look at one more: beside what lies there, without what is in its place.
void wearAlso(uint32_t slot, uint32_t item) {
    if (!calls::exists(g_open.boat) || !g_was.n) return;
    g_look = g_was;
    upgrades::overlay(upgrades::of(hooks::lookOf(g_open.boat.a, g_open.boat.b)), g_look);
    int n = 0;
    for (int i = 0; i < g_look.n; i++)
        if (!upgrades::several(g_look.slot[i]) || !gear::clash(g_look.item[i], item)) g_look.slot[n] = g_look.slot[i], g_look.item[n++] = g_look.item[i];
    g_look.n = n;
    mods::add(g_look, slot, item);
    g_lookOn = g_open.boat, g_settle = 24, g_tried = true;
    mods::become(g_open.boat, g_look);
}
// The colour of a choice's swatch: its own, or that of the paint it wears.
int swatchOf(const upgrades::Boat& b, uint32_t item) {
    const parts::Item* own = itemOf(item);
    const int zone = wornZone(item);
    if (!zone) return own ? static_cast<int>(own->rgb) : -1;
    const int at = 2 * (zone - 1);
    const uint32_t paint = partNow(b, mods::slotOf(paints::kColours[0].item[at]));
    for (int i = 0; i < paints::kColourCount; i++)
        if (paints::kColours[i].item[at] == paint) return static_cast<int>(paints::kRgb[i]);
    return 0x777777;  // one the shops do not sell
}
void choiceName(const parts::Part& p, uint32_t item, char* to, size_t cap) {
    const parts::Model* here = modelHere();
    if (const LightOn* l = here ? lightOn(here->model, p.slot, item == upgrades::kNone ? 0 : item) : nullptr; l && l->name) return void(snprintf(to, cap, "%s", l->name));
    if (!item || item == upgrades::kNone) return void(snprintf(to, cap, "%s", upgrades::several(p.slot) ? EN("Remove All") : EN("None")));
    if (const Worn* w = wornBy(item)) return void(words::fill(to, cap, w->faded ? TR("{paint}, Faded") : "{paint}", {{"paint", words::get(zoneCalled(w->zone).name)}}));
    if (const parts::Item* i = itemOf(item)) return void(snprintf(to, cap, "%s", i->name));
    const PartName* n = named(p.slot);
    snprintf(to, cap, "%s", n ? n->name : EN("Part"));  // what it came with, and the shop does not sell
}
// Where on the boat a choice is; for "None" and what the shop does not sell, where the first one is.
const sight::Focus* focusOf(const parts::Part& p, uint32_t item) {
    if (p.focus < 0) return nullptr;
    if (p.each)
        for (int i = 0; i < p.count; i++)
            if (parts::kItems[p.first + i] == item) return &parts::kFocus[p.focus + i];
    return &parts::kFocus[p.focus];
}
// On Respray: the boat as it would be with the colour and paint type chosen.
void preview() {
    if (g_hover >= 0) wear(zoneType(g_type), zoneTypes(), zoneColour(g_hover), zoneColours());
    else wear(zoneType(g_type), zoneTypes());
}
shops::Gate g_gate;
wire::State g_state;
owned::List g_all;
char g_json[65536];

void noCamera() {
    host::native(0x1B6BD1B0CCD7EE98ull, {0, 0, 0, 1, 0, 0});  // RENDER_SCRIPT_CAMS
    if (g_open.handle) host::native(0x2802AEBAB1981F49ull, {static_cast<uint64_t>(g_open.handle), 0});  // DESTROY_CAM
    g_open.handle = 0;
}
// Made once, then moved.
void look(float x, float y, float z, float pitch, float yaw, float fov) {
    if (g_open.handle) {
        host::native(0x77262BD6D89991A6ull, {static_cast<uint64_t>(g_open.handle), bits(fov)});  // SET_CAM_FOV
        const uint64_t cam = static_cast<uint64_t>(g_open.handle);
        host::native(0x611B6219061182BEull, {cam, calls::two(x, y), bits(z), 1});           // SET_CAM_COORD
        host::native(0xF52878E69C20597Eull, {cam, calls::two(pitch, 0), bits(yaw), 2, 0});  // SET_CAM_ROT
        return;
    }
    g_open.handle = static_cast<int>(host::native(0xD81D29F467466460ull, {0x019286A9, calls::two(x, y), bits(z), bits(pitch), bits(yaw), bits(fov), 1, 2}));  // CREATE_CAMERA_WITH_PARAMS
    host::native(0x9EC7FF3778D6A435ull, {static_cast<uint64_t>(g_open.handle), 1});  // SET_CAM_ACTIVE
}
void show(const sight::Shot& s) {
    g_open.now = s;
    const sight::Turn t = sight::towards(s.eye, s.aim);
    look(s.eye.x, s.eye.y, s.eye.z, t.pitch, t.yaw, s.fov);
}
// Where the boat lies while its lights are looked at: before the shop, at Lift out of the crane's slot.
shops::Shop ahead(shops::Shop s, float m) {
    s.x -= std::sin(s.heading * kDegree) * m, s.y += std::cos(s.heading * kDegree) * m;
    return s;
}
// The shop with the place where this boat lies in the water before it.
float widthOf(const Handle& boat) {
    const boats::Kind* k = dock::kindOf(boat);
    return k ? k->width : 0;
}
float farther() { return shops::farther(shops::kAll[g_open.shop], g_open.length, widthOf(g_open.boat)); }
shops::Shop afloat() { return ahead(shops::kAll[g_open.shop], farther()); }
shops::Shop onWater() { 
    const shops::Shop& s = shops::kAll[g_open.shop];
    return ahead(s, std::fmax(farther(), g_open.outside ? s.out : 0));
}
// The whole boat where it lies in the water.
sight::Shot inWater() {
    const shops::Shop s = onWater();
    const float a = (s.heading + s.cam) * kDegree, d = g_open.length * .95f + 4;
    const float ux = -std::sin(a), uy = std::cos(a), z = 1.4f + g_open.length * .16f;
    const float x = s.x + ux * d, y = s.y + uy * d;
    // It looks past the boat on the left, so that the boat is to the right of the menu. Seen from the camera, left is (uy, -ux).
    const float aside = g_open.length * .22f, tx = s.x + uy * aside, ty = s.y - ux * aside;
    return {{x, y, z}, {tx, ty, .6f}, 50.f};
}
void hold(const Handle& v, bool on) { host::native(0x294E68AB82610485ull, {v.a, v.b, on}); }  // FREEZE_ENTITY_POSITION
void place(const Handle& v, float x, float y, float z, float headingDeg) {
    host::native(0xA3DF0FC3F6E71CA9ull, {v.a, v.b, calls::two(x, y), bits(z), bits(headingDeg * kDegree), 0, 0, 0});  // _SET_ENTITY_COORDS_AND_HEADING_NO_OFFSET
}

// Held in the water as it floats there by itself (floats.h): not as it came in, which is how a boat at speed lies, or the one shown before it (B-053, B-075).
void lay(const Handle& b, const shops::Shop& w) {
    const floats::Lie* l = floats::of(host::native(0x6DEF2C9A2589560Cull, {b.a, b.b}));  // GET_ENTITY_MODEL
    alignas(16) float h[4] = {};
    const float out = w.heading * kDegree;  // the water's height is read 60 m ahead: where a hull lies the game finds it up to 2 m too low (2026-12-26)
    if (l && (host::native(0x5D9D3FC0230C96F5ull, {calls::two(w.x - std::sin(out) * 60, w.y + std::cos(out) * 60), bits(8), reinterpret_cast<uint64_t>(h)}) & 0xFF)) g_open.waterZ = h[0] + l->up;  // GET_WATER_HEIGHT_NO_WAVES
    place(b, w.x, w.y, g_open.waterZ, w.heading);
    if (l) host::native(0x0121BBE16337CEB2ull, {b.a, b.b, calls::two(l->pitch * kDegree, 0), bits(w.heading * kDegree), 2, 0});  // SET_ENTITY_ROTATION
}

// ---- the garage ----
// The boat goes up on a trailer that fits it, in the shop's garage, the door open, seen from outside; it goes back into the water when the menu closes.
// What stands in the garage is taken away first (the game puts a boat on a trailer of its own in some).
struct Model {  // in memory as long as this lives. Every request counts and a release takes one away (measured 2026-12-29): so one of each
    uint64_t id;
    bool ready = false;
    explicit Model(uint64_t model) : id(model) {
        host::native(0x9DB903CF05D701C5ull, {id, 0});  // REQUEST_MODEL
        for (int i = 0; i < 300 && !(ready = host::native(0x622A2E49ED7C4747ull, {id}) & 0xFF); i++) host::wait(0);  // HAS_MODEL_LOADED
    }
    ~Model() { host::native(0xD742B065B5269106ull, {id}); }  // SET_MODEL_AS_NO_LONGER_NEEDED
    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;
};
sight::Shot inGarage(const shops::Garage& g, float length, float along) {  // the whole boat; chosen for a boat of 6 m; it sees more of a longer one rather than standing back into a wall
    const float h = g.heading * kDegree, mx = -std::sin(h) * along, my = std::cos(h) * along;  // it goes with the trailer
    const float x = g.cx + mx, y = g.cy + my, z = g.cz;
    return {{x, y, z}, {g.tx + mx, g.ty + my, g.tz}, std::fmin(58 + std::fmax(length - 6, 0.f) * 2.2f, 85.f)};
}
template <size_t N> void set(char (&to)[N], const char* s) { snprintf(to, N, "%s", s); }
// ---- views made by hand (views.h) ----
#ifdef VGB_EDITOR
shopview::Link* editor() {
    char t[24] = "";
    if (!GetEnvironmentVariableA(shopview::kName, t, sizeof(t))) return nullptr;
    auto* l = reinterpret_cast<shopview::Link*>(strtoull(t, nullptr, 16));
    return l && l->version == shopview::kVersion ? l : nullptr;
}
#endif
Placed placed(uint32_t boat) {
#ifdef VGB_EDITOR
    if (shopview::Stance t; editor() && editor()->stance(boat, &t)) return {t.along, t.aside, t.up, t.turn, t.boatAlong, t.boatUp};
#endif
    for (const views::Stand& v : views::kStand)
        if (v.boat && v.boat == boat) return {v.along * .01f, v.aside * .01f, v.up * .01f, v.turn * .1f, v.boatAlong * .01f, v.boatUp * .01f};
    return {};
}
// On the boat's own axes.
bool made(uint32_t boat, const char* page, uint32_t item, sight::Shot& to) {
#ifdef VGB_EDITOR
    if (shopview::View v; editor() && editor()->view(boat, page, item, &v))
        return to = {{v.eye[0], v.eye[1], v.eye[2]}, {v.aim[0], v.aim[1], v.aim[2]}, v.fov}, true;
#endif
    for (const views::Own& v : views::kOwn)
        if (v.boat && v.boat == boat && v.item == item && !strcmp(v.page, page))
            return to = {{v.eye[0] * .01f, v.eye[1] * .01f, v.eye[2] * .01f}, {v.aim[0] * .01f, v.aim[1] * .01f, v.aim[2] * .01f}, v.fov * .1f}, true;
    return false;
}
// The view made for a choice, else for its page, in the world.
bool own(const char* page, uint32_t item, sight::Shot& to) {
    char key[16];
    snprintf(key, sizeof(key), "%s%s", g_open.inside() ? "" : "w:", page);
    const uint32_t boat = static_cast<uint32_t>(host::native(0x6DEF2C9A2589560Cull, {g_open.boat.a, g_open.boat.b}));
    if (!(item && made(boat, key, item, to)) && !made(boat, key, 0, to)) {
        // A page of a list (Hull and deck colors ...) without a view of its own: the list's, so the camera stays as it is (the user, 2026-12-24).
        const Group* g = g_page == Page::part && page[0] == 's' ? groupOf(g_list) : nullptr;
        if (!g) return false;
        snprintf(key, sizeof(key), "%s%.11s", g_open.inside() ? "" : "w:", g->id);
        if (!made(boat, key, 0, to)) return false;
    }
    const calls::Vec b = calls::position(g_open.boat);
    const sight::Vec at{b.x, b.y, b.z};
    to.eye = at + sight::turned(to.eye, g_open.heading()), to.aim = at + sight::turned(to.aim, g_open.heading());
    return true;
}
sight::Shot whole(bool plain = false) {  // plain: where it is without a view made by hand
    if (sight::Shot o; !plain && own("main", 0, o)) return o;
    const shops::Shop& s = shops::kAll[g_open.shop];
    if (!g_open.inside()) return inWater();
    shops::Garage g = s.garage;
    if (const auto& o = g.whole; !plain && o.z) g.cx = o.x, g.cy = o.y, g.cz = o.z, g.tx = o.tx, g.ty = o.ty, g.tz = o.tz;
    sight::Shot w = inGarage(g, g_open.length, g_open.along);
    if (g_open.length < 6) {  // a small one from nearer by, else it is lost in the hall
        const float k = std::fmax(g_open.length / 6, .5f);
        const sight::Vec b{g_open.stand.x, g_open.stand.y, g_open.stand.z};
        w.eye = b + (w.eye - b) * k, w.aim = b + (w.aim - b) * k;
    }
    return w;
}
void camera() {  // on, at once
    show(whole()), g_open.since = 0, g_open.shown = nullptr;
    host::native(0x1B6BD1B0CCD7EE98ull, {1, 0, 0, 1, 0, 0});  // RENDER_SCRIPT_CAMS
}
// How far it is free from a point on the boat in a direction, up to so many metres: walls and what stands in the hall, not the boat.
float roomTo(const sight::Vec& a, const sight::Vec& dir, float most, bool boat = false) {  // boat: only the boat itself counts
    const sight::Vec b = a + dir * most;
    alignas(16) uint32_t hit[4] = {};
    alignas(16) float at[4] = {}, normal[4] = {};
    alignas(16) uint64_t on[2] = {};
    const uint64_t probe = host::native(0x5CE1AA79C886F927ull, {calls::two(a.x, a.y), bits(a.z), calls::two(b.x, b.y), bits(b.z), boat ? 2ull : 1 | 16 | 256, boat ? 0 : g_open.boat.a, boat ? 0 : g_open.boat.b, 4});  // START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE
    host::native(0xAEF704E212175383ull, {probe, reinterpret_cast<uint64_t>(hit), reinterpret_cast<uint64_t>(at), reinterpret_cast<uint64_t>(normal), reinterpret_cast<uint64_t>(on), 0});  // GET_SHAPE_TEST_RESULT
    return hit[0] & 0xFF ? sight::len(sight::Vec{at[0], at[1], at[2]} - a) : most;
}
// The halls' roofs stop no ray (a big boat was shown from above the roof, 2026-12-23): the camera stays under the beams, under the top of the
// door from there on, and no farther out than where it shows the whole boat from.
float inHall(const sight::Vec& at, const sight::Vec& to, float room) {
    const shops::Garage& g = shops::kAll[g_open.shop].garage;
    const float nx = -std::sin(g.heading * kDegree), ny = std::cos(g.heading * kDegree);
    const auto along = [&](const sight::Vec& p) { return (p.x - g.x) * nx + (p.y - g.y) * ny; };
    const float most = std::fmax(along(inGarage(g, g_open.length, g_open.along).eye), along(at) + 1);
    while (room > 1) {
        const sight::Vec p = at + to * room;
        const float out = along(p);
        if (out <= most && p.z <= g.floor + (out > g.door - .4f ? 3.8f : 6.0f)) break;
        room -= .2f;
    }
    return room;
}
#ifdef VGB_EDITOR
const sight::Focus* g_pointed = nullptr;  // what the camera was last asked to show
uint32_t g_pointedItem = 0;
#endif
constexpr float kWork = 20;  // how strong the work light is, by the square of the metres to the boat
constexpr ULONGLONG kMove = 550;  // ms from one picture to the next
// Between the two pictures, t from 0 to 1.
sight::Shot onTheWay(float t) {
    const calls::Vec b = calls::position(g_open.boat);
    const sight::Vec middle{b.x, b.y, b.z}, from = middle + sight::Vec{0, 0, 1.5f};
    sight::Shot s = sight::between(g_open.from, g_open.to, middle, t);
    if (g_open.nearer > 0 && t < 1) s.eye = from + (s.eye - from) * (1 - g_open.nearer * std::sin(3.14159265f * t));
    return s;
}
// Round the boat to the next picture; nearer to the boat halfway when that way goes through a wall or the roof (it used to jump then, B-036).
void goTo(const sight::Shot& s) {
    g_open.from = g_open.now, g_open.to = s, g_open.since = GetTickCount64(), g_open.nearer = 0;
    if (!g_open.inside() || !calls::exists(g_open.boat)) return;
    const calls::Vec b = calls::position(g_open.boat);
    const sight::Vec middle{b.x, b.y, b.z}, from = middle + sight::Vec{0, 0, 1.5f};
    float nearer = 0;
    for (int i = 1; i < 8; i++) {
        const sight::Vec way = sight::between(g_open.from, g_open.to, middle, i / 8.f).eye - from;
        const float dist = sight::len(way);
        const sight::Vec dir = way * (1 / std::fmax(dist, .1f));
        const float room = std::fmin(roomTo(from, dir, dist), inHall(from, dir, dist));
        if (room < dist - .1f) nearer = std::fmax(nearer, (1 - (room - .2f) / dist) / std::sin(3.14159265f * i / 8));
    }
    g_open.nearer = std::fmin(nearer, .85f);
}
// The page that is open, as views.h calls it.
void pageKey(char (&to)[12]) {
    const parts::Model* m = g_page == Page::part ? modelHere() : nullptr;
    if (g_page == Page::respray) snprintf(to, sizeof(to), "paint%d", g_zone);
    else if (g_page == Page::parts && groupOf(g_list)) snprintf(to, sizeof(to), "%.11s", groupOf(g_list)->id);
    else if (g_page == Page::gear) snprintf(to, sizeof(to), "gear%d", g_gear);
    else if (g_page == Page::rods) snprintf(to, sizeof(to), "rods");
    else if (m && g_part >= 0 && g_part < m->count) snprintf(to, sizeof(to), "s%08X", parts::kParts[m->first + g_part].slot);
    else snprintf(to, sizeof(to), "%s", g_page == Page::upgrade ? "up" : "main");
}
constexpr sight::Focus kByHand{};
// The camera goes to where that thing on the boat is seen best; null: back to where the whole boat is. A view made by hand goes first.
void point(const sight::Focus* f, uint32_t item = 0) {
    if (g_open.shop < 0 || !calls::exists(g_open.boat)) return;
#ifdef VGB_EDITOR
    g_pointed = f, g_pointedItem = item;
#endif
    char page[12];
    pageKey(page);
    if (sight::Shot o; own(page, item, o)) {
        const sight::Shot& at = g_open.since ? g_open.to : g_open.now;
        g_open.shown = &kByHand;
        if (sight::len(o.eye - at.eye) + sight::len(o.aim - at.aim) + std::fabs(o.fov - at.fov) > .02f) goTo(o);
        return;
    }
    if (f && !f->seen) f = nullptr;
    if (f == g_open.shown) return;
    g_open.shown = f;
    if (!f) return goTo(whole());
    const shops::Shop& s = shops::kAll[g_open.shop];
    const float heading = g_open.heading(), r = f->r * .1f, want = sight::distance(r), low = (g_open.inside() ? s.garage.floor : 0) + .6f;
    const calls::Vec b = calls::position(g_open.boat);
    const sight::Vec boat{b.x, b.y, b.z}, on{f->x * .01f, f->y * .01f, f->z * .01f}, at = boat + sight::turned(on, heading);
    sight::Vec to[sight::kViews];
    float room[sight::kViews], lit[sight::kViews];
    bool hidden[sight::kViews];
    const sight::Vec out = whole(true).eye - at;  // in the garage: towards the door
    const float away = std::fmax(std::hypot(out.x, out.y), .1f);
    for (int v = 0; v < sight::kViews; v++) {
        const sight::Vec d = sight::stood(v, g_open.length) - on;
        to[v] = sight::turned(d * (1 / sight::len(d)), heading);
        room[v] = sight::seenBy(*f, v) ? roomTo(at, to[v], want + .3f) : 0;
        if (to[v].z < 0) room[v] = std::fmin(room[v], std::fmax(at.z - low, 0.f) / -to[v].z);  // not under the water or the floor
        if (g_open.inside() && room[v] > 1) room[v] = inHall(at, to[v], room[v]);
        lit[v] = g_open.inside() ? (to[v].x * out.x + to[v].y * out.y) / away : 0;
    }
    for (int v = 0; v < sight::kViews; v++) {  // from the camera to the thing: the boat comes well before it
        const float d = std::fmin(want, room[v] - .3f);
        hidden[v] = room[v] > 1.f && d > r + .5f && roomTo(at + to[v] * d, to[v] * -1, d) >= d && roomTo(at + to[v] * d, to[v] * -1, d, true) < d - r - .4f;
    }
    const int v = sight::best(*f, want + .3f, room, lit, hidden);
    if (v < 0 || room[v] < .38f * want) return goTo(whole());  // no room to show all of it, even at the widest
    goTo(sight::shot(at, to[v], r, room[v]));
}
void moveCamera() {
    if (!g_open.since || !g_open.handle) return;
    const float t = static_cast<float>(GetTickCount64() - g_open.since) / kMove;
    show(onTheWay(t));
    if (t >= 1) g_open.since = 0;
}
// The halls are dark at night, and the water darker (2026-12-23): a work light over the camera's shoulder, for this frame. Not while the
// boat's own lights are looked at.
void workLight() {
    if (!g_open.handle || g_list == Where::lights) return;
    const sight::Vec e = g_open.now.eye, way = g_open.now.aim - e, p = e + way * .25f + sight::Vec{0, 0, .8f};
    const float reach = std::fmax(sight::len(way), 2.f);
    host::native(0xF206D80B2D261FB3ull, {calls::two(p.x, p.y), bits(p.z), 255, 244, 228, bits(reach * 2.2f + 4), bits((2.0f + reach * reach * kWork) * shops::kAll[g_open.shop].garage.light)});  // DRAW_LIGHT_WITH_RANGE
}
// A boat's lights burn only while its engine runs (seen at night, 2026-12-23): in the garage nobody is at the wheel, so it runs while lights are looked at.
// Lights just tried on stay dark until it is told again: a few times a second. A running engine wears (0.2% a second, 2026-12-23): it gets back
// what it had. What is set and what is read are not the same number, only the order is: the one that reads right is searched for.
void mend(const Handle& v, float was) {
    const auto set = [&](float h) { host::native(0x74B9AB107423A466ull, {v.a, v.b, bits(h)}); };  // SET_VEHICLE_ENGINE_HEALTH
    if (engine(v) >= was) return;
    if (was >= 1) return set(1);
    float low = 0, high = 1;
    for (int i = 0; i < 16; i++) {
        const float h = (low + high) / 2;
        set(h), (engine(v) < was ? low : high) = h;
    }
    set(high);
}
void lamps(bool on) {
    static int since = 0;
    if (on == g_open.lit && (!on || !g_open.trailer || ++since < 10)) return;
    since = 0;
    if (on && !g_open.lit) g_open.sound = engine(g_open.boat);
    const bool over = !on && g_open.lit;
    g_open.lit = on;
    if (calls::exists(g_open.boat) && (on || g_open.trailer)) host::native(0x3465D18749B305EBull, {g_open.boat.a, g_open.boat.b, on, 1, 0});  // SET_VEHICLE_ENGINE_ON
    if (over && calls::exists(g_open.boat)) mend(g_open.boat, g_open.sound);
}
// Who came along: on the boat's other seats, or the player's company close by (the second character). They wait where the player waits and sit on the
// boat with them afterwards: else they stood where the boat had been and had to run after it (the user, 2026-12-29, B-134).
struct Guest { Handle ped; int seat; bool put = false; float x = 0, y = 0; };  // seat: 0 the first beside the driver, -1 none; put: we have set them down at x y
Guest g_guests[8];
int g_guestCount = 0;
// When the second character's time with the player ends, the game takes them far off, unseen and held, until they are called again (seen 2026-12-29: 4000 4000
// 2500). From then on they are not ours to move: seated on the boat, they were an unseen passenger who never got off.
bool stillHere(Guest& g, const Handle& boat) {
    if (!calls::exists(g.ped)) return false;
    const calls::Vec p = calls::position(g.ped), b = calls::position(boat);
    if (g.put ? std::hypot(p.x - g.x, p.y - g.y) < 15 : !calls::exists(boat) || std::hypot(p.x - b.x, p.y - b.y) < 100) return true;
    game::logf("who came along has gone: the game has taken them elsewhere");
    return g.ped = {}, false;
}
void company(const Handle& boat) {
    g_guestCount = 0;
    const Handle me = calls::player();
    const calls::Vec at = calls::position(boat);
    const auto add = [&](const Handle& h, int seat) {
        if (g_guestCount == 8 || !calls::exists(h) || h == me || !(host::native(0xD225B15A307E896Eull, {h.a, h.b}) & 0xFF) || !(host::native(0x805BFB3500369134ull, {h.a, h.b}) & 0xFF)) return;  // IS_ENTITY_A_PED, IS_ENTITY_VISIBLE
        for (int i = 0; i < g_guestCount; i++)
            if (g_guests[i].ped == h) return;
        g_guests[g_guestCount++] = {h, seat};
        game::logf("someone comes along: %s, %.0f m from the boat", seat < 0 ? "not on a seat" : "on a seat", std::hypot(calls::position(h).x - at.x, calls::position(h).y - at.y));
    };
    const int seats = std::min(16, static_cast<int>(static_cast<int32_t>(host::native(0xEA19D1F9563AA0E3ull, {boat.a, boat.b}))));  // GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS
    for (int i = 0; i < seats; i++) {
        Handle h;
        h.a = host::native(0x8F49AC9944BF22DDull, {boat.a, boat.b, static_cast<uint64_t>(i)}, &h.b);  // GET_PED_IN_VEHICLE_SEAT
        add(h, i);
    }
    Handle group;
    group.a = host::native(0x4B18598A0E9D1ECCull, {me.a, me.b}, &group.b);  // GET_PED_GROUP_INDEX
    for (int i = 0; group && i < 7; i++) {
        Handle h;
        h.a = host::native(0x30DC1268AEBAAB7Cull, {group.a, group.b, static_cast<uint64_t>(i)}, &h.b);  // GET_PED_AS_GROUP_MEMBER
        if (!calls::exists(h)) continue;
        if (const calls::Vec w = calls::position(h); std::hypot(w.x - at.x, w.y - at.y) < 60) add(h, -1);
    }
}
// On the boat again: on their seat, else the first free one. No seat left: ashore before the hall (put on a kayak they fell into the water).
void seatGuests(const Handle& boat) {
    if (!calls::exists(boat)) return;
    const auto isFree = [&](int seat) { return (host::native(0x355B131B1FAD3E4Eull, {boat.a, boat.b, calls::s32(static_cast<uint32_t>(seat)), 0}) & 0xFF) != 0; };  // IS_VEHICLE_SEAT_FREE
    const int seats = std::min(16, static_cast<int>(static_cast<int32_t>(host::native(0xEA19D1F9563AA0E3ull, {boat.a, boat.b}))));
    for (int i = 0; i < g_guestCount; i++) {
        Guest& g = g_guests[i];
        if (!stillHere(g, boat)) continue;
        g.put = false;
        if (calls::vehicleOf(g.ped) == boat) continue;
        int seat = g.seat >= 0 && isFree(g.seat) ? g.seat : -1;
        for (int k = 0; k < seats && seat < 0; k++)
            if (isFree(k)) seat = k;
        if (seat >= 0) host::native(0x61E3F9C208A4F29Dull, {g.ped.a, g.ped.b, boat.a, boat.b, static_cast<uint64_t>(seat)});  // SET_PED_INTO_VEHICLE
        game::logf(seat >= 0 ? "who came along is on the boat again: seat %d" : "no seat left on the boat: who came along waits ashore", seat);
        if (seat >= 0 || g_open.shop < 0) continue;
        const auto& ashore = shops::kAll[g_open.shop].onFoot;
        host::native(0x53E25C7ADC65CCAEull, {g.ped.a, g.ped.b, calls::two(ashore.x + 1.2f * static_cast<float>(i), ashore.y), bits(ashore.z), 0, 0, 0, 0});  // SET_ENTITY_COORDS_NO_OFFSET
        g.ped = {};
    }
}
// The game takes the driver off the seat when the boat is set somewhere else, and one standing on the trailer goes wherever the trailer is taken.
// The player is put back at the wheel when the boat is back in the water.
void atTheWheel(const Handle& boat) {
    const Handle ped = calls::player();
    if (!calls::exists(ped) || !calls::exists(boat)) return;
    host::native(0x61E3F9C208A4F29Dull, {ped.a, ped.b, boat.a, boat.b, 0xFFFFFFFFFFFFFFFFull});  // SET_PED_INTO_VEHICLE: the driver's seat
    seatGuests(boat);
}
// While the boat is in the garage the player is out of it, unseen and held where the boat lay (the user, 2026-12-21: nobody has to be on the
// boat). With its driver in it the trailer took the boat as its load, and nothing untied them.
// The game puts a boat that is the player's (driven by the player, or with the garage's mark that it is the player's: decor 45EEBD7D) onto a trailer
// under it as its load, and nothing takes it off again (2026-12-21). In the garage the boat has neither; the mark goes back in the water.
constexpr uint32_t kMark = 0x45EEBD7D;
void unmark(const Handle& b) {
    if (!(host::native(0xCB9B2320262E3240ull, {b.a, b.b, kMark}) & 0xFF)) return;  // DECOR_EXIST_ON
    g_open.mark = host::native(0x889D0264BB249D8Dull, {b.a, b.b, kMark}), g_open.marked = true;  // DECOR_GET_INT
    host::native(0x85F775E2D4580A78ull, {b.a, b.b, kMark});  // DECOR_REMOVE
}
void remark(const Handle& b) {
    if (g_open.marked && calls::exists(b)) host::native(0xAD59F6F01770B280ull, {b.a, b.b, kMark, g_open.mark});  // DECOR_SET_INT
    g_open.marked = false;
}
// The game ties a boat to the trailer under it by itself (the Tao, 2026-12-24: it drifted off its place, and tied, its engine did not start, so its lights
// stayed dark). Off for both while the boat is in the shop; the boat has it again when it leaves.
void selfTying(const Handle& v, bool on) {
    if (calls::exists(v)) host::native(0xE326BD21AFECAB6Aull, {v.a, v.b, on, 0});  // SET_VEHICLE_AUTOMATICALLY_ATTACHES
}
void aside(const Handle& ped, bool on, float x, float y, float z) {
    if (!calls::exists(ped)) return;
    if (on) host::native(0x53E25C7ADC65CCAEull, {ped.a, ped.b, calls::two(x, y), bits(z), 0, 0, 0, 0});  // SET_ENTITY_COORDS_NO_OFFSET: out of the boat
    host::native(0x37B27ED0E86B4B03ull, {ped.a, ped.b, !on});  // SET_ENTITY_VISIBLE
    host::native(0x3BD903475A3C78C9ull, {ped.a, ped.b, on});  // SET_ENTITY_INVINCIBLE: whoever waits unseen in the water is not to drown or be hit
    hold(ped, on);
}
void aside(bool on, float x, float y, float z) {
    aside(calls::player(), on, x, y, z);
    for (int i = 0; i < g_guestCount; i++) {
        Guest& g = g_guests[i];
        if (!stillHere(g, g_open.boat)) continue;
        if (on) g.put = true, g.x = x + 1.2f * static_cast<float>(i + 1), g.y = y;
        aside(g.ped, on, g.x, g.y, z);
    }
}
// The trailer takes the boat on it as its load, and nothing unties them (2026-12-21: DETACH_ENTITY, the trailer and carrier calls); only VISE's
// script, which made it, may delete it, and VISE has no call for that. A frozen trailer does not pull the boat (it stayed in the water, also with
// nobody in it), so ours stays frozen in the garage and is used again next time. Another one is deleted or taken far off, but never while the
// player's boat hangs on something: moving the trailer took the boat and the player along.
#ifdef VGB_EDITOR
// VISE makes about 60 vehicles, then no more until the game starts again. So what goes while boats are tried is kept deep under the shop and used again.
Handle g_kept[64];
void keep(const Handle& h) {
    const shops::Shop& s = shops::kAll[g_open.shop];
    const calls::Vec me = calls::position(calls::player()), p = calls::position(h);
    if (std::hypot(p.x - me.x, p.y - me.y) < 6 && std::fabs(p.z - me.z) < 6) game::logf("the player is near what goes");
    hold(h, true), host::native(0x37B27ED0E86B4B03ull, {h.a, h.b, 0});  // SET_ENTITY_VISIBLE
    place(h, s.x, s.y, -80, s.heading);
    for (Handle& k : g_kept)
        if (k == h) return;
    for (Handle& k : g_kept)
        if (!k || !calls::exists(k)) return void(k = h);
}
Handle kept(uint64_t model) {
    for (Handle& k : g_kept)
        if (k && calls::exists(k) && calls::position(k).z < -40 && host::native(0x6DEF2C9A2589560Cull, {k.a, k.b}) == model && !dock::isMine(k)) {
            host::native(0x37B27ED0E86B4B03ull, {k.a, k.b, 1});  // SET_ENTITY_VISIBLE
            return k;
        }
    return {};
}
#endif
void dropTrailer(const Handle& t) {
#ifdef VGB_EDITOR
    if (trying()) return keep(t);
#endif
    host::native(0xF7D1A79123E63D77ull, {t.a, t.b, 1, 1});  // SET_ENTITY_AS_MISSION_ENTITY
    alignas(16) uint64_t h[2] = {t.a, t.b};
    host::native(0x73B58F071DF56F62ull, {reinterpret_cast<uint64_t>(h)});  // DELETE_VEHICLE
    host::wait(0);
    if (!calls::exists(t)) return;
    const Handle v = calls::vehicleOf(calls::player());
    if (v && (host::native(0x40A63F48119529C5ull, {v.a, v.b}) & 0xFF)) {  // IS_ENTITY_ATTACHED
        Handle to;
        to.a = host::native(0x75A99B7EA928EC77ull, {v.a, v.b}, &to.b);  // GET_ENTITY_ATTACHED_TO
        if (to == t) return game::logf("the player's boat hangs on this trailer: it stays");
    }
    dock::takeAway(t);
}
// What hangs on a trailer (the game's own boat on its own trailer) is hidden: it cannot be taken off.
Handle loadOf(const Handle& tr, float x, float y) {
    Handle load;
    calls::vehiclesNear(x, y, 8, [&](const Handle& h) {
        if (load || h == tr) return;
        Handle to;
        to.a = host::native(0x75A99B7EA928EC77ull, {h.a, h.b}, &to.b);  // GET_ENTITY_ATTACHED_TO
        if (to == tr) load = h;
    });
    return load;
}
void unseen(const Handle& h) {
    host::native(0x37B27ED0E86B4B03ull, {h.a, h.b, 0});  // SET_ENTITY_VISIBLE
    host::native(0xF6BAC47309907DF6ull, {h.a, h.b, 0, 0});  // SET_ENTITY_COLLISION
    hold(h, true);
}
// The halls' workers go on where they stood, some in the middle of the boat (North Slipway, 2026-12-23): unseen while it is there.
Handle g_away[16];
int g_aways = 0;
void aside(const Handle& h, const char* what) {
    host::native(0x37B27ED0E86B4B03ull, {h.a, h.b, 0});  // SET_ENTITY_VISIBLE: again for one it knows, the game can show it anew
    for (int k = 0; k < g_aways; k++)
        if (g_away[k] == h) return;
    g_away[g_aways++] = h, game::logf("%s is hidden meanwhile", what);
}
void workersAside() {
    const sight::Vec eye = whole().eye;  // a forklift stood right before the camera (Lift, 2026-12-23)
    calls::vehiclesNear(eye.x, eye.y, 7.5f, [&](const Handle& h) {
        if (g_aways < 16 && !(h == g_open.boat) && !(h == g_open.trailer) && !dock::isMine(h) && !dock::isBoat(h)) aside(h, "a vehicle before the camera");
    });
    const uint64_t set = static_cast<uint32_t>(host::native(0xCCDFF9A55E50E9F7ull, {0}));  // CREATE_ITEMSET
    if (!set) return;
    const float reach = std::fmax(g_open.length * .5f + 1, 4.f);
    const uint32_t n = static_cast<uint32_t>(host::native(0xF9ACE1E1A64A83B4ull, {calls::two(g_open.stand.x, g_open.stand.y), bits(g_open.stand.z), bits(reach), set, 1}));  // _GET_ENTITIES_NEAR_POINT: people
    const Handle me = calls::player();
    for (uint32_t i = 0; i < n && i < 64 && g_aways < 16; i++) {
        Handle h;
        h.a = host::native(0xBF98232BC004EAACull, {static_cast<uint32_t>(host::native(0xF05489EDD8A5D1D3ull, {i, set}))}, &h.b);  // _GET_PED_FROM_INDEXED_ITEM, GET_INDEXED_ITEM_IN_ITEMSET
        if (!calls::exists(h) || h == me || !(host::native(0xD225B15A307E896Eull, {h.a, h.b}) & 0xFF)) continue;  // IS_ENTITY_A_PED
        aside(h, "a worker where the boat stands");
    }
    host::native(0xEFAB646D8ED43960ull, {set});  // DESTROY_ITEMSET
}
void workersBack() {
    for (int k = 0; k < g_aways; k++)
        if (calls::exists(g_away[k])) host::native(0x37B27ED0E86B4B03ull, {g_away[k].a, g_away[k].b, 1});  // SET_ENTITY_VISIBLE
    g_aways = 0;
}
// Stairs on wheels and stepladders stand in the shops' halls, some in front of the boat (the user, 2026-12-21: remove them). They are part of the
// map, so they are hidden by model around the garage while the boat is in it, and come back when it leaves.
constexpr uint64_t kInTheWay[] = {
    0x9678E38670CA3DCBull,  // prop_am_step_roller_01a
    0x9A89449001867691ull,  // prop_am_step_platform_01a
    0x32C13A53EB4589F3ull,  // prop_am_steps_airport_01a
    0x4E8F043C31FADE51ull,  // prop_am_trailer_stairs_01a
    0x63777BBBDF0B8F35ull,  // prop_am_trailer_stairs_01b
    0x5FEEDF1C7720A0B6ull,  // prop_am_trailer_stairs_01c
    0x56DD465C2AD9E0F3ull,  // prop_am_trailer_stairs_02a
    0x05C596E847A704C4ull, 0x02D713BF2457A91Aull, 0x4A4CEE2D483032F2ull, 0x6DA90734925D9EC8ull, 0x701C51189AB5E1ECull,  // prop_am_stepladder_02a..06a
    0x2091B7ECD5B020B8ull, 0x6DFD3D1762D308BBull, 0x0B14EC47E31A5043ull, 0x7B0A4C31E0523DA4ull,                       // and 07a..10a
    0x5404A6983A49D6D1ull,  // the roller door: the game keeps it 30% open at night (2026-12-22)
};
// Only at North Slipway (seen 2026-12-25): they stand between the boat stands and in the trailers. The other halls keep theirs.
constexpr int kNorthSlipway = 2;
constexpr uint64_t kInTheWayNorth[] = {
    0x3586A90BB18115EEull,  // prop_am_tool_mitresaw_01b
    0x3EBF035EEEAAC2A5ull,  // prop_am_tool_tablesaw_01a
};
constexpr float kClear = 14;  // m around the garage's point
constexpr float kUnder = 6;  // m: our trailer, between visits, unseen (vehiclesNear looks round height 0, so not deeper)
void inTheWay(const shops::Garage& g, bool hide) {
    const auto one = [&](uint64_t m) {
        if (hide) host::native(0x04C3BBD9F967B74Cull, {calls::two(g.x, g.y), bits(g.floor + 1), bits(kClear), m, 1});  // CREATE_MODEL_HIDE
        else host::native(0x8909DEC5C0C7567Aull, {calls::two(g.x, g.y), bits(g.floor + 1), bits(kClear), m, 0});      // REMOVE_MODEL_HIDE
    };
    for (const uint64_t m : kInTheWay) one(m);
    if (g_open.shop == kNorthSlipway)
        for (const uint64_t m : kInTheWayNorth) one(m);
}
// What else stands in the garage goes: boats and boat trailers, never one the player has registered. (Not told by the garage mark: the game's own
// boats in the halls have it too.) What hangs on our trailer is hidden.
void clearHall(const shops::Garage& g, const Handle& boat, const Handle& tr) {
    const Handle held = tr ? loadOf(tr, g.x, g.y) : Handle{};
    calls::vehiclesNear(g.x, g.y, 15, [&](const Handle& h) {
        if (h == boat || h == tr || h == held || dock::isMine(h)) return;
        const uint64_t m = host::native(0x6DEF2C9A2589560Cull, {h.a, h.b});
        bool trailer = false;
        for (const shops::Trailer& k : shops::kTrailers) trailer |= k.model == m;
        if (trailer) dropTrailer(h);
        else if (dock::isBoat(h)) dock::takeAway(h);
    });
    if (held && !(held == boat)) unseen(held);
}
// The boat stands and keel blocks under a boat that has no trailer: made when it comes, gone when it leaves.
struct Prop { Handle made; ULONGLONG asked = 0, set = 0; int tries = 0, again = 0; float scale = 0; };
uint32_t hallOf(const Handle& h) { return static_cast<uint32_t>(host::native(0xA89B909E4BE89767ull, {h.a, h.b})); }  // GET_INTERIOR_FROM_ENTITY
void drop(const Handle& of) {
    alignas(16) uint64_t h[2] = {of.a, of.b};
    if (of && calls::exists(of)) host::native(0x78DD3D9C6CE6EBD9ull, {reinterpret_cast<uint64_t>(h)});  // DELETE_OBJECT
}
Prop g_props[12];
// Those that are missing are asked for, right where they belong. An object is in the hall's room, and seen from in there, only from the first time it is
// set to its place, and no more when that is done again (measured 2026-12-25): so held, turned and sized first, then set, once.
bool props() {  // false: some are still to come
    const stands::OnStands* on = g_open.at.on == stands::On::stands ? stands::onStands(host::native(0x6DEF2C9A2589560Cull, {g_open.boat.a, g_open.boat.b})) : nullptr;
    if (!on) return true;
    // One that is made before the game has the hall ready belongs to no room, and is not seen from in there (2026-12-25). The boat has one by then.
    const uint32_t hall = g_open.inside() ? hallOf(g_open.boat) : 0;
    bool all = true;
    for (int i = 0; i < on->count; i++) {
        const stands::Support& u = stands::kSupports[on->first + i];
        const stands::Prop to = stands::propFor(shops::kAll[g_open.shop].garage, g_open.at, u);
        const uint64_t model = stands::kProps[u.what];
        Prop& p = g_props[i];
        const ULONGLONG now = GetTickCount64();
        if (p.made && calls::exists(p.made)) {
            const calls::Vec is = calls::position(p.made);
            if (std::hypot(is.x - to.at.x, is.y - to.at.y, is.z - to.at.z) > .02f) drop(p.made), p = {};  // the boat was moved by hand
        }
        if (!p.made || !calls::exists(p.made)) {
            Handle h;
            h.a = host::native(0xB6C9BC961EBC05DDull, {calls::two(to.at.x, to.at.y), bits(to.at.z), bits(.02f), model, 0, 0}, &h.b);  // GET_CLOSEST_OBJECT_OF_TYPE
            p.made = calls::exists(h) ? h : Handle{};
            if (!p.made) {
                if (p.tries > 5) continue;  // given up
                all = false;
                if (!hall || (p.asked && now - p.asked < 3000)) continue;  // one that was asked for can take a while to come
                p.asked = now;
                if (++p.tries > 5) game::logf("a boat stand did not come");
                host::native(0x5649534543524F31ull, {model, calls::two(to.at.x, to.at.y), bits(to.at.z), 0});  // VISE::_CREATE_OBJECT
                continue;
            }
        }
        const Handle h = p.made;
        if (p.set && std::fabs(p.scale - to.scale) < .001f && (!hall || hallOf(h) || now - p.set < 300 || p.again > 2)) continue;
        if (p.set) {  // another size, or not in the room: a new one
            const int again = p.again + 1;
            drop(h), p = {}, p.again = again, all = false;
            continue;
        }
        p.scale = to.scale, p.set = now, all = false;
        hold(h, true);
        host::native(0x0121BBE16337CEB2ull, {h.a, h.b, 0, bits(g_open.at.heading * kDegree), 2, 1});  // SET_ENTITY_ROTATION
        host::native(0xCC3E4B57B7CE42ABull, {h.a, h.b, bits(to.scale)});                              // _SET_OBJECT_SCALE
        host::native(0x53E25C7ADC65CCAEull, {h.a, h.b, calls::two(to.at.x, to.at.y), bits(to.at.z), 0, 0, 0, 0});  // SET_ENTITY_COORDS_NO_OFFSET
    }
    return all;
}
void propsAway() {
    for (Prop& p : g_props) drop(p.made), p = {};
}
void workOut(uint32_t boat) {  // where all of it belongs
    const float* e = g_open.ends;
    const shops::Garage& g = shops::kAll[g_open.shop].garage;
    g_open.at = stands::placeIn(g, host::native(0x6DEF2C9A2589560Cull, {g_open.boat.a, g_open.boat.b}), e[0], e[1], e[2], e[3], g_open.placed = placed(boat));
    if (g_open.at.on != stands::On::trailer) g_open.at.trailer.z = g.floor + stands::kWheels - kUnder;
    g_open.along = g_open.at.along, g_open.turn = g_open.at.heading - g.heading, g_open.stand = {g_open.at.boat.x, g_open.at.boat.y, g_open.at.boat.z};
}
// The boat and what it stands on to their places in the garage.
void stand(uint32_t boat) {
    workOut(boat);
    const stands::Place& p = g_open.at;
    place(g_open.trailer, p.trailer.x, p.trailer.y, p.trailer.z, p.heading);
    if (!g_open.outside) place(g_open.boat, p.boat.x, p.boat.y, p.boat.z, p.heading);
    props();
}
// The game puts a vehicle that was just made on the ground, or on the water, up to 11 frames later, also one that is held, and wherever it is by then: a boat
// or a trailer already in its place jumped 0.2 to 3 m (2026-12-25). So first that, then to its place.
void rested() {
    for (int i = 0; i < 18; i++) host::wait(0);
}
// Twice a second: the boat and the trailer still stand where they were put. The game can let go of what was held (a boat slid down its trailer, B-034).
void steady() {
    static int n = 0;
    if (!g_open.inside() || !calls::exists(g_open.boat) || !calls::exists(g_open.trailer)) return;
    static bool all = true;
    if (++n % 15 && all) return;
    all = props();
    if (n % 15) return;
    const auto from = [](const Handle& h, const stands::Spot& at) {
        const calls::Vec p = calls::position(h);
        return std::hypot(p.x - at.x, p.y - at.y, p.z - at.z);
    };
    const float off = from(g_open.boat, g_open.at.boat), trailerOff = from(g_open.trailer, g_open.at.trailer);
    if (off < .03f && trailerOff < .03f && calls::frozen(g_open.boat) && calls::frozen(g_open.trailer)) return;
    game::logf("the boat was %.2f m from its place, held %d, its trailer %.2f m, held %d: put back", off, calls::frozen(g_open.boat), trailerOff, calls::frozen(g_open.trailer));
    hold(g_open.boat, true), hold(g_open.trailer, true);
    stand(static_cast<uint32_t>(host::native(0x6DEF2C9A2589560Cull, {g_open.boat.a, g_open.boat.b})));
}
bool intoGarage(const Handle& boat) {
    const shops::Shop& s = shops::kAll[g_open.shop];
    const shops::Garage& g = s.garage;
    const uint64_t model = host::native(0x6DEF2C9A2589560Cull, {boat.a, boat.b});  // GET_ENTITY_MODEL
    alignas(16) float low[4] = {}, high[4] = {};
    host::native(0x2FAB58182347222Aull, {model, reinterpret_cast<uint64_t>(low), reinterpret_cast<uint64_t>(high)});  // GET_MODEL_DIMENSIONS: it is loaded
    propsAway();
    const float ends[4] = {low[1], high[1], low[2], high[2]};
    memcpy(g_open.ends, ends, sizeof(ends));
    workOut(static_cast<uint32_t>(model));
    const stands::Place& to = g_open.at;
    if (to.on == stands::On::water) return game::logf("the boat stays in the water: %.1f m long and %.1f m high, it does not fit this garage", high[1] - low[1], high[2] - low[2]), false;
    const uint64_t tm = shops::kTrailers[to.trailerKind].model;
    const Model loaded(tm);
    if (!loaded.ready) return game::logf("the trailer did not load"), false;
    const float trX = to.trailer.x, trY = to.trailer.y;
    const float tz = g.floor + stands::kWheels;  // a trailer's own point is that high above its wheels
    const auto atSpot = [&](const Handle& h) {
        const calls::Vec p = calls::position(h);
        return std::hypot(p.x - g.x, p.y - g.y) < 9 && (std::fabs(p.z - tz) < 2.5f || std::fabs(p.z - (tz - kUnder)) < 2.5f);  // ours: in the garage, or put under it
    };
    Handle tr;  // ours from before, if it is the one that fits
    calls::vehiclesNear(g.x, g.y, 9, [&](const Handle& h) {
        if (!tr && host::native(0x6DEF2C9A2589560Cull, {h.a, h.b}) == tm && atSpot(h)) tr = h;
    });
    clearHall(g, boat, tr);
#ifdef VGB_EDITOR
    if (!tr) if (tr = kept(tm); tr) place(tr, trX, trY, tz, g.heading);
#endif
    if (!tr) {
        if (static_cast<int32_t>(host::native(0x5649534543525631ull, {tm, calls::two(trX, trY), bits(tz), bits(g.heading * kDegree)})) != 1)  // VISE::_CREATE_VEHICLE
            return game::logf("no trailer was made"), false;
        for (int i = 0; i < 180 && !tr; i++, host::wait(0))  // usually a few frames; with little memory free it took over 60
            calls::vehiclesNear(g.x, g.y, 7, [&](const Handle& h) {
                if (!tr && host::native(0x6DEF2C9A2589560Cull, {h.a, h.b}) == tm && atSpot(h)) tr = h;
            });
        if (!tr) return game::logf("the trailer was not found"), false;
        hold(tr, true), rested();
    }
    inTheWay(g, true);
    hold(tr, true);
    host::native(0x37B27ED0E86B4B03ull, {tr.a, tr.b, to.on == stands::On::trailer});  // SET_ENTITY_VISIBLE: it was put away unseen
    g_open.trailer = tr;
    if (const Handle l = loadOf(tr, g.x, g.y); l && !(l == boat)) unseen(l);
    selfTying(tr, false), selfTying(boat, false);
    aside(true, s.x, s.y, g_open.waterZ + 1), unmark(boat);
    host::native(0x7DDC3C721FC840F9ull, {boat.a, boat.b, tr.a, tr.b, 0});  // SET_ENTITY_NO_COLLISION_ENTITY: the two do not push each other
    stand(static_cast<uint32_t>(model)), camera(), workersAside();
    // Who stood on the boat went along with it into the garage, and then wherever the boat was taken (150 m under the ground with a test boat: the
    // game stopped, 2026-12-24). So once more to where the boat lay, now that it is gone from there.
    for (int i = 0; i < 2; i++) host::wait(0), aside(true, s.x, s.y, g_open.waterZ + 1);
    char on[48];
    snprintf(on, sizeof(on), stands::hitchOf(model) ? "trailer %d, at its hitch point" : "trailer %d", to.trailerKind);
    game::logf("the boat stands on %s in the garage%s", to.on == stands::On::stands ? "boat stands" : to.on == stands::On::floor ? "the floor" : on,
        (host::native(0x40A63F48119529C5ull, {boat.a, boat.b}) & 0xFF) ? ", and it is tied to something" : "");  // IS_ENTITY_ATTACHED
    return true;
}
void seen() { aside(false, 0, 0, 0); }
// In the garage the game draws none of a boat's deck, cabin and underwater lights (2026-12-23: the same boat glowed as soon as it was out in the
// water): while the lights are looked at, the boat lies in front of the shop, still held.
void outOfTheWay();
void outside(bool on) {
    if (!g_open.trailer || on == g_open.outside || !calls::exists(g_open.boat)) return;
    const shops::Shop& s = shops::kAll[g_open.shop];
    g_open.outside = on;
    // The player waits unseen where the boat now goes: the game would offer what lies on its deck to take, over the menu (B-081).
    if (on) outOfTheWay();
    if (const shops::Shop w = onWater(); on) lay(g_open.boat, w);
    else place(g_open.boat, g_open.stand.x, g_open.stand.y, g_open.stand.z, s.garage.heading + g_open.turn), host::wait(0), aside(true, s.x, s.y, g_open.waterZ + 1);
    camera();
    char page[12];
    pageKey(page);
    if (sight::Shot o; own(page, 0, o)) show(o), g_open.shown = &kByHand;
}
void outOfGarage() {
    if (!g_open.trailer) return;
    const shops::Shop s = afloat();
    const Handle b = g_open.boat;
    inTheWay(s.garage, false);
    propsAway();
    if (calls::exists(g_open.trailer)) {  // it stays, frozen, under the floor (see dropTrailer): where the game puts a boat of its own into the garage
        const calls::Vec p = calls::position(g_open.trailer);  // later, the two would hit each other (one burnt, 2026-12-21)
        place(g_open.trailer, p.x, p.y, s.garage.floor + stands::kWheels - kUnder, s.garage.heading);
        host::native(0x37B27ED0E86B4B03ull, {g_open.trailer.a, g_open.trailer.b, 0});  // SET_ENTITY_VISIBLE
    }
    // Only then the boat, still frozen, back in the water: the game can tie it to its trailer, and a trailer that is moved takes it along (the
    // user came out under water, 2026-12-23). Looked at for some frames, before it is let go and after.
    const auto settled = [&](int frames) {
        for (int i = 0; i < frames && calls::exists(b); i++, host::wait(0))
            if (const calls::Vec p = calls::position(b); std::fabs(p.z - g_open.waterZ) > 1.5f || std::hypot(p.x - s.x, p.y - s.y) > 8)
                game::logf("the boat was at %.1f %.1f %.1f: put back in the water", p.x, p.y, p.z), lay(b, s);
    };
    if (calls::exists(b)) lay(b, s);
    host::wait(0);
    settled(5);
    g_open.trailer = {};
    selfTying(b, true);
    workersBack(), seen();
    remark(b);
    if (calls::exists(b)) hold(b, false), atTheWheel(b), settled(15);
}
// The player, unseen and held, away from where boats come and go: one who stands on a boat goes wherever it is taken.
void outOfTheWay() {
    const shops::Shop& s = shops::kAll[g_open.shop];
    const float h = s.heading * kDegree;
    aside(true, s.x - std::sin(h) * 40, s.y + std::cos(h) * 40, g_open.waterZ + 1), host::wait(0);
}
// Our trailer under the garage's floor and unseen, the hall as it was (as outOfGarage does it).
void trailerAway() {
    if (!g_open.trailer) return;
    const shops::Garage& g = shops::kAll[g_open.shop].garage;
    inTheWay(g, false), workersBack(), propsAway();
    if (calls::exists(g_open.trailer)) {
        const calls::Vec p = calls::position(g_open.trailer);
        place(g_open.trailer, p.x, p.y, g.floor + stands::kWheels - kUnder, g.heading);
        host::native(0x37B27ED0E86B4B03ull, {g_open.trailer.a, g_open.trailer.b, 0});  // SET_ENTITY_VISIBLE
    }
    g_open.trailer = {}, g_open.outside = false;
}
#ifdef VGB_EDITOR
// Each boat once: the game has three of them twice (dock::sameModel), and as kindOf names the first of the two, "the next one" went back from there for ever.
bool shown(const boats::Kind& k) {
    static uint64_t models[boats::kCount];
    if (!models[boats::kCount - 1])
        for (int i = 0; i < boats::kCount; i++) models[i] = host::native(0x745232A5EAF4CDBFull, {boats::kKinds[i].model});
    const auto good = [](const boats::Kind& o) { return o.keeps && o.size() != sizes::Size::none; };
    const int at = static_cast<int>(&k - boats::kKinds);
    for (int i = 0; i < at; i++)
        if (models[i] == models[at] && good(boats::kKinds[i])) return false;
    return good(k);
}
void howItStands() {  // into the log, 3 seconds after it was put there and then every 10
    static uint64_t who = 0;
    static ULONGLONG since = 0;
    static int said = 0;
    const ULONGLONG now = GetTickCount64();
    if (!g_open.trailer) return void(who = 0);
    if (who != g_open.boat.b) who = g_open.boat.b, since = now, said = 0;
    if (!g_open.inside() || now - since < (said ? 10000u * said : 3000u)) return;
    said++;
    const calls::Vec b = calls::position(g_open.boat), t = calls::position(g_open.trailer);
    const stands::Place& p = g_open.at;
    int there = 0;
    for (const Prop& k : g_props) there += k.made && calls::exists(k.made) && hallOf(k.made);
    const char* on[] = {"water", "trailer", "floor", "stands"};
    game::logf("STANDS %08X shop %d on %s %d (%d props in the hall) after %d s: boat %.1f cm off, trailer %.1f cm off", static_cast<uint32_t>(host::native(0x6DEF2C9A2589560Cull, {g_open.boat.a, g_open.boat.b})), g_open.shop + 1, on[static_cast<int>(p.on)],
        p.trailerKind, there, static_cast<int>((now - since) / 1000), 100 * std::hypot(b.x - p.boat.x, b.y - p.boat.y, b.z - p.boat.z), 100 * std::hypot(t.x - p.trailer.x, t.y - p.trailer.y, t.z - p.trailer.z));
}
void withEditor() {  // each frame: what is shown goes to the editor, what it changed is shown at once
    howItStands();
    shopview::Link* l = editor();
    if (!l) return;
    static uint32_t changed = 0;
    const uint32_t boat = static_cast<uint32_t>(host::native(0x6DEF2C9A2589560Cull, {g_open.boat.a, g_open.boat.b}));
    if (l->changed != changed) {
        changed = l->changed;
        const Placed p = placed(boat);
        if (g_open.trailer && memcmp(&p, &g_open.placed, sizeof(p))) stand(boat);  // not at every step of the camera
        g_open.shown = &kByHand, point(g_pointed, g_pointedItem);
        if (g_open.since) show(g_open.to), g_open.since = 0;
    }
    char page[12];
    pageKey(page);
    const parts::Model* m = modelHere();
    l->boat = boat, l->item = g_page == Page::part && !(partsHere() && g_part < partsHere()->count && parts::kParts[partsHere()->first + g_part].colour) ? g_pointedItem : 0,  // colours: one view for the page
     l->inside = g_open.inside(), l->still = !g_open.since;
    snprintf(l->page, sizeof(l->page), "%s%s", l->inside ? "" : "w:", page);
    const boats::Kind* kind = dock::kindOf(g_open.boat);
    nameOf(kind ? kind->item : 0, l->boatName, sizeof(l->boatName));
    l->itemName[0] = 0;
    if (g_page == Page::part && m && g_part >= 0 && g_part < m->count) {
        partName(*m, g_part, l->pageName, sizeof(l->pageName));
        choiceName(parts::kParts[m->first + g_part], l->item, l->itemName, sizeof(l->itemName));
    } else if (g_page == Page::parts && groupOf(g_list)) set(l->pageName, groupOf(g_list)->name);
    else if (g_page == Page::respray) snprintf(l->pageName, sizeof(l->pageName), g_zone ? "Respray, zone %d" : "Respray", g_zone);
    else set(l->pageName, g_page == Page::upgrade ? "Performance" : "Whole boat");
    const calls::Vec b = calls::position(g_open.boat);
    const sight::Vec at{b.x, b.y, b.z}, e = sight::turned(g_open.now.eye - at, -g_open.heading()), a = sight::turned(g_open.now.aim - at, -g_open.heading());
    l->now = {{e.x, e.y, e.z}, {a.x, a.y, a.z}, g_open.now.fov};
    l->kind = l->kinds = 0;
    for (const boats::Kind& k : boats::kKinds)
        if (shown(k)) l->kinds++, l->kind = &k == kind ? l->kinds : l->kind;
    l->seen = GetTickCount64();
}
#endif
// The fishing rods (rods.h): the game's own, each set in the holders of this boat is one item of a slot of the game's.
uint32_t rodsBoat() {  // the list may name the game's other item for the same model
    const boats::Kind* k = dock::kindOf(g_open.boat);
    if (!k || rods::set(k->item, 0)) return k ? k->item : 0;
    const boats::Kind* twin = dock::sameModel(*k);
    return twin ? twin->item : k->item;
}
int rodsNow(const upgrades::Boat& b) { return rods::which(rodsBoat(), partNow(b, rods::kSlot)); }  // -1: none
const sight::Focus* rodsFocus(int n) {
    static sight::Focus f[rods::kSets];  // one each: the camera tells them apart by where they are kept
    const rods::Set* s = n >= 0 && n < rods::kSets ? rods::set(rodsBoat(), n) : nullptr;
    return s ? &(f[n] = rods::focusOf(*s)) : nullptr;
}
// What the open page is about, before anything on it is chosen.
void pointAtPage() {
    const parts::Model* m = modelHere();
    if (g_page == Page::respray) return point(m && g_zone && m->zoneFocus[g_zone - 1] >= 0 ? &parts::kFocus[m->zoneFocus[g_zone - 1]] : nullptr);
    if (g_page == Page::gear) {  // the spot under the pointer, else where it is, else the first
        const auto gear = static_cast<carried::Gear>(g_gear);
        const int at = g_gearShown > 0 ? g_gearShown - 1 : carried::spotOf(upgrades::of(hooks::lookOf(g_open.boat.a, g_open.boat.b)), gear);
        return point(carried::focus(gear, std::max(at, 0)));
    }
    if (g_page == Page::rods) return point(rodsFocus(std::max(rodsNow(upgrades::of(hooks::lookOf(g_open.boat.a, g_open.boat.b))), 0)));
    if (g_page == Page::part && m && g_part < m->count) {
        const parts::Part& p = parts::kParts[m->first + g_part];
        const uint32_t now = wornAs(p, partNow(upgrades::of(hooks::lookOf(g_open.boat.a, g_open.boat.b)), p.slot));
        return point(focusOf(p, now), now ? now : upgrades::kNone);
    }
    point(nullptr);
}
void minimap(bool on) { host::native(0xA1EA197B49682366ull, {on}); }                          // _SET_SHOW_MINIMAP_OVERRIDE

// What a part needs before it shows (pictures of every roof with each of them, 2026-12-23): the colors of a Tao's canvas need one of its three
// canvas tops, what hangs on a Lure Predator's roof needs a roof. Null: nothing.
constexpr uint32_t kRoof = 0xBC96A7E5;
// Engine colors and stickers show on outboards only: not on the drives a Clarion comes with.
constexpr uint32_t kOutboards = 0xBE7E6E4D, kDrives = 0xAA14A0FD, kStickers = 0x39352203;
constexpr uint32_t kLivery = 0x805D8F10, kDecals = 0x46268FEE, kBare = 0xF75A4F43;  // kBare: a Lure Predator's engines without a casing
constexpr uint32_t kUnpainted[] = {0xCEEF7B58, 0xDCBA96EE};  // a Skivvy's Classic 200 and Big 200: the game leaves every casing color off them (all tried, 2026-12-25)
const char* lacks(const parts::Model& m, uint32_t slot, uint32_t roof, uint32_t engine, uint32_t livery) {
    if (slot == kDecals)
        for (const uint32_t l : parts::kNoDecals)
            if (l == livery) return EN("Doesn't go with this livery");
    if (slot == kDecals && !livery)  // without one the game leaves every decal off, on each boat that has liveries (all tried, 2026-12-25)
        for (int i = 0; i < m.count; i++)
            if (parts::kParts[m.first + i].slot == kLivery) return EN("Needs a livery");
    if (const PartName* n = named(slot); engine == kDrives && (slot == kStickers || (n && n->where == Where::engine))) return EN("Needs outboards");
    if (const PartName* n = named(slot); engine == kBare && n && n->where == Where::engine) return EN("Bare engines have no casing");
    if (const PartName* n = named(slot); n && n->where == Where::engine)
        for (const uint32_t e : kUnpainted)
            if (e == engine) return EN("Needs the Slim 200 Outboard");
    if (slot == 0xE1E4BC6B && engine == 0x3F3BB0BD) return EN("Needs the Racing Outboards");  // Casing Detail 3 on a Clarion's Twin 640 Classic: every color left off (2026-12-25)
    if (slot == 0xAB67274F || slot == 0x1966440B) return roof == 0x24C7AF2E || roof == 0x76CB5858 || roof == 0x8901FCC5 ? nullptr : EN("Needs a canvas top");
    if (slot == 0xD4C4E6B3)  // the hardtop's color: on the boats that have a choice of roofs
        for (int i = 0; i < m.count; i++)
            if (parts::kParts[m.first + i].slot == kRoof) return roof == 0x29C760BE || roof == 0x9D42A48E ? nullptr : EN("Needs a hard top");
    if ((m.model == 0x4F16D5EA || m.model == 0x24746B27) && (slot == 0xFF4FB4A6 || slot == 0x253270AB || slot == 0x4BA8C802)) return roof ? nullptr : EN("Needs a roof");
    return nullptr;
}
// A Fortune's Tall Mast & Generator: listed for it, but the game takes it off whatever else is on the boat (each deck gear alone, all gear and the
// searchlights off, 2026-12-25).
constexpr uint32_t kNeverStays = 0xC16E32C9;
// A row that opens a part's page.
void partRow(wire::Row& r, const parts::Model& m, int i, const upgrades::Boat& b) {
    const parts::Part& p = parts::kParts[m.first + i];
    const uint32_t now = wornAs(p, partNow(b, p.slot)), roof = partNow(b, kRoof), engine = partNow(b, kOutboards), livery = partNow(b, kLivery);
    snprintf(r.id, sizeof(r.id), "s%d", i);
    partName(m, i, r.label, sizeof(r.label)), set(r.title, r.label), set(r.act, EN("SELECT"));
    if (const Lying l = upgrades::several(p.slot) ? lying(b, p.slot) : Lying{}; !upgrades::several(p.slot) || l.n == 1) choiceName(p, now, r.status, sizeof(r.status));
    else if (l.n) words::fill(r.status, TR("{count} on the boat"), {{"count", words::Number(l.n)}});
    else set(r.status, EN("None"));
    if (now && p.colour) r.rgb = swatchOf(b, now);
    const char* dark = nullptr;  // on a Nepa and a Rhode the accent lights' Off is off for the deck's too (2026-12-26)
    if (((m.model == 0x3AA11345 && p.slot == 0x3B8F9DA8) || (m.model == 0x7352BF49 && p.slot == 0x04266861)) && partNow(b, 0xF3B1D1AB) == 0x7B107214) dark = EN("Cabin Accent Lights are off");
    if (const char* why = dark ? dark : lacks(m, p.slot, roof, engine, livery)) r.off = true, r.rgb = -1, set(r.icon, "lock"), set(r.sign, "lock"), set(r.status, why);
}
uint32_t priceOf(const Handle& boat) {
    const boats::Kind* kind = dock::kindOf(boat);
    uint32_t price = 0;
    return kind && listing::ownPrice(kind->item, price) ? price : 0;
}

// What the shop pays for the boat in it, owned or not. 0: it does not buy it.
uint32_t salePrice() {
    const boats::Kind* kind = dock::kindOf(g_open.boat);
    uint32_t dollars = 0;
    const bool theirs = hooks::lookOf(g_open.boat.a, g_open.boat.b) != 0;
    if (!kind) return 0;
    if (const boats::Kind* twin = dock::sameModel(*kind); !listing::sale(kind->item, theirs, dollars) && !(twin && listing::sale(twin->item, theirs, dollars))) return 0;
    return sale::sellPrice(dollars, shops::repairDollars(body(g_open.boat), engine(g_open.boat), priceOf(g_open.boat)));
}

uint32_t modelKey() { return static_cast<uint32_t>(host::native(0x6DEF2C9A2589560Cull, {g_open.boat.a, g_open.boat.b})); }
// The rows of the open page.
void fillPage(wire::State& s, uint32_t look, uint64_t dollars) {
    const upgrades::Boat b = upgrades::of(look);
    if (g_page == Page::respray) {
        set(s.page, zoneCalled(g_zone).name), s.swatch = true;
        const int groups = static_cast<int>(sizeof(paints::kGroups) / sizeof(paints::kGroups[0]));
        for (int g = 0; g < groups && g < 16; g++) set(s.group[s.groups++], paints::kGroups[g].name);
        s.groupAt = g_group, set(s.type, paints::kTypes[g_type].name), s.typeAt = g_type, s.types = typesHere();
        const paints::Group& g = paints::kGroups[g_group];
        const uint32_t slot = mods::slotOf(zoneColour(g.first)[0]);
        const uint32_t now = b.in(slot) ? b.in(slot) : mods::in(g_was, slot);
        const bool sameType = g_type == typeOf(b);
        for (int i = g.first; i < g.first + g.count && s.subs < 64; i++) {
            const paints::Colour& c = paints::kColours[i];
            wire::Row& r = s.sub[s.subs++];
            snprintf(r.id, sizeof(r.id), "c%d", i);
            nameOf(c.name, r.label, sizeof(r.label), EN("Paint")), set(r.title, r.label), set(r.act, EN("BUY"));
            r.rgb = static_cast<int>(paints::kRgb[i]);
            if (now == zoneColour(i)[0] && sameType) r.off = true, set(r.sign, "check"), set(r.status, EN("Applied"));
            else wire::dollars(r.price, sizeof(r.price), kTypePrice[g_type], "$"), r.lacking = r.off = dollars < kTypePrice[g_type], set(r.status, EN("Not owned"));
        }
    } else if (g_page == Page::upgrade) {
        const upgrades::Kinds& k = upgrades::kAll[g_kind];
        set(s.page, k.name), s.step = true;
        for (int l = 0; l < k.levels && s.subs < 64; l++) {
            wire::Row& r = s.sub[s.subs++];
            snprintf(r.id, sizeof(r.id), "u%d%d", g_kind, l);
            set(r.label, k.names[l]), set(r.desc, upgrades::kAbout[g_kind]), set(r.act, EN("BUY"));
            if (b.up.at[g_kind] == l) {
                r.off = true, set(r.icon, "check"), set(r.sign, "check"), set(r.status, EN("Installed"));
                continue;
            }
            upgrades::Levels with = b.up;
            with.at[g_kind] = static_cast<uint8_t>(l);
            if (const stats::Speed v = stats::of(modelKey(), with); v.top > 0) r.would[0] = stats::bar(v.top, stats::kTopFull), r.would[1] = stats::bar(v.pull, stats::kPullFull);
            const uint32_t cost = upgrades::kPrice[g_kind][l];
            if (cost) wire::dollars(r.price, sizeof(r.price), cost, "$");
            r.lacking = r.off = dollars < cost;
        }
    } else if (g_page == Page::gear) {
        const Carried& c = kCarried[g_gear];
        set(s.page, c.name), s.step = true;
        const auto gear = static_cast<carried::Gear>(g_gear);
        const int at = carried::spotOf(b, gear);
        for (int on = 0; on <= carried::kSpots; on++) {  // none, then its spots: it is in one of them
            const char* spot = on ? carried::spotName(g_open.boat, gear, on - 1) : nullptr;
            if (on && !spot) continue;
            const char* no = on ? carried::whyNot(gear, on - 1) : nullptr;
            const bool here = at == on - 1;
            wire::Row& r = s.sub[s.subs++];
            snprintf(r.id, sizeof(r.id), "e%d", on);
            set(r.label, on ? spot : EN("None")), set(r.title, r.label), set(r.desc, c.about), set(r.act, !on ? EN("REMOVE") : at < 0 ? EN("BUY") : EN("MOVE"));
            if (here) r.off = true, set(r.sign, "check"), set(r.status, !on ? EN("Nothing on the boat") : no ? no : EN("On the boat"));
            else if (on && no) r.off = true, set(r.sign, "lock"), set(r.status, no);
            else if (on && at >= 0) set(r.status, EN("Moves it here"));
            else if (on) wire::dollars(r.price, sizeof(r.price), c.price, "$"), r.lacking = r.off = dollars < c.price, set(r.status, EN("Not owned"));
            else set(r.status, EN("Takes it off"));
        }
    } else if (g_page == Page::rods) {
        set(s.page, kRods.name), s.step = true;
        const int at = rodsNow(b);
        for (int on = 0; on <= rods::kSets; on++) {  // none, then the sets there are for this boat
            const rods::Set* one = on ? rods::set(rodsBoat(), on - 1) : nullptr;
            if (on && !one) break;
            wire::Row& r = s.sub[s.subs++];
            snprintf(r.id, sizeof(r.id), "r%d", on);
            set(r.label, on ? one->name : EN("None")), set(r.title, r.label), set(r.desc, kRods.about), set(r.act, !on ? EN("REMOVE") : at < 0 ? EN("BUY") : EN("MOVE"));
            if (at == on - 1) r.off = true, set(r.sign, "check"), set(r.status, on ? EN("On the boat") : EN("Nothing on the boat"));
            else if (on && at >= 0) set(r.status, EN("Moves them here"));
            else if (on) wire::dollars(r.price, sizeof(r.price), kRods.price, "$"), r.lacking = r.off = dollars < kRods.price, set(r.status, EN("Not owned"));
            else set(r.status, EN("Takes them off"));
        }
    } else if (const parts::Model* m = partsHere(); m && g_page == Page::parts) {
        const Group* list = groupOf(g_list);
        set(s.page, list ? list->name : EN("Parts"));
        for (int i = 0; i < m->count && s.subs < 64; i++)
            if (const parts::Part& p = parts::kParts[m->first + i]; whereOf(p) == g_list) partRow(s.sub[s.subs++], *m, i, b);
    } else if (m && g_page == Page::part && g_part >= 0 && g_part < m->count) {
        const parts::Part& p = parts::kParts[m->first + g_part];
        char name[40];
        partName(*m, g_part, name, sizeof(name)), set(s.page, name), s.step = !p.colour, s.swatch = p.colour;
        if (g_list != Where::hidden) set(s.under, groupOf(g_list)->name);
        const uint32_t now = wornAs(p, partNow(b, p.slot));
        const Lying all = upgrades::several(p.slot) ? lying(b) : Lying{};
        for (int n = 0; n < choices(p) && s.subs < 64; n++) {
            if (upgrades::several(p.slot)) {  // each is put on and taken off by itself
                wire::Row& r = s.sub[s.subs++];
                const uint32_t item = choice(p, n), other = item ? inTheWayOf(all, item) : 0;
                snprintf(r.id, sizeof(r.id), "p%d", n);
                choiceName(p, item, r.label, sizeof(r.label)), set(r.title, r.label), set(r.act, EN("BUY"));
                if (!item) set(r.act, EN("REMOVE")), r.off = !lying(b, p.slot).n, set(r.status, r.off ? EN("Nothing on the boat") : EN("Takes everything off"));
                else if (lies(all, item)) set(r.act, EN("REMOVE")), set(r.sign, "check"), set(r.status, EN("On the boat"));
                else if (other) {
                    char t[48];
                    choiceName(p, other, t, sizeof(t));
                    r.off = true, set(r.sign, "lock"), words::fill(r.status, TR("No room: {part} is in the way. Remove it first."), {{"part", words::get(t)}});
                } else {
                    const uint32_t cost = partPrice(p, item);
                    wire::dollars(r.price, sizeof(r.price), cost, "$"), r.lacking = r.off = dollars < cost, set(r.status, EN("Not owned"));
                }
                continue;
            }
            wire::Row& r = s.sub[s.subs++];
            snprintf(r.id, sizeof(r.id), "p%d", n);
            choiceName(p, choice(p, n), r.label, sizeof(r.label)), set(r.title, r.label), set(r.act, EN("BUY"));
            if (p.colour && choice(p, n)) r.rgb = swatchOf(b, choice(p, n));
            if (choice(p, n) == now) r.off = true, set(r.sign, "check"), set(r.status, EN("Applied"));
            else if (choice(p, n) == kNeverStays) r.off = true, set(r.sign, "lock"), set(r.status, EN("Doesn't fit on this boat"));
            else {
                const uint32_t cost = partPrice(p, choice(p, n));
                wire::dollars(r.price, sizeof(r.price), cost, "$"), r.lacking = r.off = dollars < cost, set(r.status, EN("Not owned"));
            }
        }
    }
}

int g_home = 0;  // the furthest home the player owns
// What the menu shows now, from the game as it is.
void fill(uint8_t* base, const bool (&owned)[marinas::kCount]) {
    wire::State& s = g_state;
    s = {};
    // The list says what is on the boat, also before a page was opened. Not read again here: a part just tried on may still be coming off.
    if (!g_was.n && calls::exists(g_open.boat)) mods::on(g_open.boat, g_was);
    const boats::Kind* kind = dock::kindOf(g_open.boat);
    const uint32_t price = priceOf(g_open.boat);
    owned::Money m;
    if (!owned::money(base, m)) game::logf("the player's money was not found"), m = {};
    wire::dollars(s.bank, sizeof(s.bank), m.dollars);
    set(s.title, shops::kAll[g_open.shop].name);
    if (kind) nameOf(kind->item, s.model, sizeof(s.model));
    const uint64_t model = host::native(0x6DEF2C9A2589560Cull, {g_open.boat.a, g_open.boat.b});
    if (const uint32_t maker = model ? static_cast<uint32_t>(host::native(0xC25D404CF77FA2CDull, {model})) : 0) nameOf(maker, s.make, sizeof(s.make), "");  // _GET_VEHICLE_MAKE_NAME_HASH_FROM_MODEL
    s.services = 4, s.performances = upgrades::kKinds;
    const auto fact = [&s](const char* name, const char* text) { set(s.fact[s.facts].name, name), set(s.fact[s.facts].text, text), s.facts++; };
    char text[64], number[32];
    if (const stats::Speed v = stats::of(modelKey(), upgrades::of(hooks::lookOf(g_open.boat.a, g_open.boat.b)).up); v.top > 0) {
        s.bars = 2;
        set(s.bar[0].name, EN("Top speed")), s.bar[0].value = stats::bar(v.top, stats::kTopFull);
        set(s.bar[1].name, EN("Acceleration")), s.bar[1].value = stats::bar(v.pull, stats::kPullFull);
        s.rating = (s.bar[0].value + s.bar[1].value) / 2;
        words::fill(text, TR("{speed} mph"), {{"speed", words::Number(stats::mph(v.top))}}), fact(EN("Top speed"), text);
    }
    fact(EN("Type"), kind && kind->jetski ? EN("Jet ski") : EN("Boat"));
    snprintf(number, sizeof(number), "%.0f", g_open.length * 3.28084f), words::fill(text, TR("{length} ft"), {{"length", number}}), fact(EN("Length"), text);
    if (const float kg = asFloat(host::native(0xA558E927B96DD88Cull, {g_open.boat.a, g_open.boat.b})); kg > 1 && kg < 1e6f)  // _GET_ENTITY_MASS
        wire::dollars(number, sizeof(number), static_cast<uint64_t>(kg * 2.20462f)), words::fill(text, TR("{weight} lb"), {{"weight", number}}), fact(EN("Weight"), text);

    wire::Row& fix = s.service[0];
    set(fix.id, "repair"), set(fix.label, EN("Repair")), set(fix.title, EN("Repair")), set(fix.desc, EN("Repairs engine and collision damage.")), set(fix.act, EN("BUY"));
    if (const uint32_t cost = shops::repairDollars(body(g_open.boat), engine(g_open.boat), priceOf(g_open.boat))) {
        wire::dollars(fix.price, sizeof(fix.price), cost, "$");
        fix.lacking = fix.off = m.dollars < cost;
    } else fix.off = true, set(fix.icon, "check"), set(fix.status, EN("Repaired")), set(fix.sign, "check");

    const auto locked = [](wire::Row& r, const char* why) { r.off = true, set(r.icon, "lock"), set(r.sign, "lock"), set(r.status, why); };
    const uint32_t look = hooks::lookOf(g_open.boat.a, g_open.boat.b);
    const auto page = [&](wire::Row& r, const char* id, const char* name, const char* about) {
        set(r.id, id), set(r.label, name), set(r.title, name), set(r.desc, about), set(r.act, EN("SELECT"));
        if (!look && !trying()) locked(r, EN("Register the boat first"));
    };
    // A page for each paint the boat wears: by itself, or by what was chosen for its hull. Respray, the whole boat at once, only where there is one paint
    // (the user, 2026-12-24: with a page for each it only paints over them all).
    s.cosmetics = 0;
    uint8_t zones = modelHere() ? modelHere()->zones : 0;
    for (const uint32_t slot : {kUpperHull, kLowerHull})
        if (const int worn = modelHere() ? wornZone(partNow(upgrades::of(look), slot)) : 0) zones |= 1 << (worn - 1);
    for (int k = 0; k < kZoneCount; k++) {
        const int z = calledZone(modelHere() ? modelHere()->model : 0, k);  // primary first, whichever paint that is here
        if (z == 0 ? !(zones & ~1) : (zones & ~1) && (z == 1 || (zones >> (z - 1) & 1))) page(s.cosmetic[s.cosmetics++], kZones[z].id, zoneCalled(z).name, zoneCalled(z).about);
    }
    // Bodywork: the parts this boat can have, each a page of its choices, and each bought by itself. Liveries and the boat's name are
    // Cosmetics, as in the car mod shops, and so are the lists of colors and lights.
    if (const parts::Model* ours = partsHere()) {
        const upgrades::Boat b = upgrades::of(look);
        for (int i = 0; i < ours->count; i++) {
            const parts::Part& p = parts::kParts[ours->first + i];
            const Where where = whereOf(p);
            if (where != Where::cosmetics && where != Where::bodywork) continue;
            if (where == Where::cosmetics ? s.cosmetics >= 12 : s.bodyworks >= 48) continue;
            wire::Row& r = where == Where::cosmetics ? s.cosmetic[s.cosmetics++] : s.bodywork[s.bodyworks++];
            partRow(r, *ours, i, b);
            if (!look && !trying()) locked(r, EN("Register the boat first"));
        }
        for (const Group& g : kGroups) {
            int n = 0;
            for (int k = 0; k < ours->count; k++) n += whereOf(parts::kParts[ours->first + k]) == g.where;
            if (n) page(s.cosmetic[s.cosmetics++], g.id, g.name, g.about);
        }
    }
    for (int g = 0; kind && g < carried::kGears && s.bodyworks < 48; g++) {
        const boats::Kind* twin = dock::sameModel(*kind);
        if (!carried::offered(kind->item, static_cast<carried::Gear>(g)) && !(twin && carried::offered(twin->item, static_cast<carried::Gear>(g)))) continue;
        wire::Row& r = s.bodywork[s.bodyworks++];
        page(r, kCarried[g].id, kCarried[g].name, kCarried[g].about);
        if (look) set(r.status, carried::has(upgrades::of(look), static_cast<carried::Gear>(g)) ? EN("On the boat") : EN("None"));
    }
    if (kind && rods::set(rodsBoat(), 0) && s.bodyworks < 48) {
        wire::Row& r = s.bodywork[s.bodyworks++];
        page(r, kRods.id, kRods.name, kRods.about);
        if (look) {
            const int at = rodsNow(upgrades::of(look));
            set(r.status, at < 0 ? EN("None") : rods::set(rodsBoat(), at)->name);
        }
    }
    for (int k = 0; k < upgrades::kKinds; k++) {
        char id[8];
        snprintf(id, sizeof(id), "k%d", k);
        page(s.performance[k], id, upgrades::kAll[k].name, upgrades::kAbout[k]);
        if (look) set(s.performance[k].status, upgrades::kAll[k].names[upgrades::of(look).up.at[k]]);
        if (!stats::gains(modelKey())) locked(s.performance[k], EN("This boat gains nothing from it"));
    }

    // Restore: the dirt and wear on the hull come off. The car mod shops do that when a car drives in; ours is a service, for
    // $200 (the user, 2026-12-22). A boat that gets dirty again can be restored again.
    wire::Row& clean = s.service[1];
    set(clean.id, "restore"), set(clean.label, EN("Restore")), set(clean.title, EN("Restore")), set(clean.desc, EN("The Rub 'n' Tug Special: we go over every inch. Happy finish guaranteed.")), set(clean.act, EN("BUY"));
    if (!look) locked(clean, EN("Register the boat first"));
    else if (mods::On has; !mods::dirty(g_open.boat) &&  // the item: what was paid for counts, as the game says for some frames more that it is on
             (upgrades::of(look).in(mods::kDirtSlot) == upgrades::kNone || !mods::on(g_open.boat, has) || !mods::in(has, mods::kDirtSlot)))
        clean.off = true, set(clean.icon, "check"), set(clean.status, EN("Restored")), set(clean.sign, "check");
    else wire::dollars(clean.price, sizeof(clean.price), kRestorePrice, "$"), clean.lacking = clean.off = m.dollars < kRestorePrice;

    wire::Row& reg = s.service[2];
    set(reg.id, "register"), set(reg.label, EN("Register")), set(reg.title, EN("Register")), set(reg.desc, EN("Swap plates and register this vehicle as yours.")), set(reg.act, EN("BUY"));
    bool any = false;
    for (const bool o : owned) any |= o;
    const sizes::Size size = kind ? kind->size() : sizes::Size::none;
    const dock::Room room = dock::room(base, owned, size);
    set(reg.icon, "boat");
    if (dock::isMine(g_open.boat)) reg.off = true, set(reg.icon, "check"), set(reg.sign, "check"), set(reg.status, EN("Registered"));
    else if (!kind || !kind->keeps || !price) locked(reg, EN("This boat can't be registered"));
    else {
        const uint32_t fee = sale::boatFee(price, static_cast<int>(size), settings::now().registering);
        wire::dollars(reg.price, sizeof(reg.price), fee, "$"), reg.lacking = m.dollars < fee;
        char t[96];
        words::fill(t, TR("{stored}/{spaces} Stored boats"), {{"stored", words::Number(room.all - room.free)}, {"spaces", words::Number(room.all)}});
        if (size == sizes::Size::none) locked(reg, EN("Too big for any marina"));
        else if (!any) locked(reg, sale::whyNoMarina(g_home));
        else if (!room.all) locked(reg, size == sizes::Size::big ? EN("You need a marina with a big spot") : EN("You need a marina with a medium spot"));
        else if (room.free <= 0) locked(reg, t);
        else set(reg.sign, "boat"), set(reg.status, t), reg.off = reg.lacking;
    }

    wire::Row& sell = s.service[3];
    set(sell.id, "sell"), set(sell.label, EN("Sell")), set(sell.title, EN("Sell")), set(sell.desc, EN("Sell a vehicle to make money.")), set(sell.act, EN("SELL"));
    if (const uint32_t get = salePrice(); !get) locked(sell, EN("This boat can't be sold"));
    else if (!gifts::canPay(m)) locked(sell, EN("You have no bank account yet")), g_asked = false;
    else {
        wire::dollars(sell.price, sizeof(sell.price), get, "+ $"), set(sell.status, EN("Can be sold"));
        if (char sum[32]; g_asked) wire::dollars(sum, sizeof(sum), get, "$"), words::fill(s.ask, TR("SELL FOR {price}?"), {{"price", sum}});
    }

    if (g_page != Page::none && (look || trying())) fillPage(s, look, m.dollars);
    else g_page = Page::none;
    if (!owned::read(base, g_all)) return;
    for (int i = 0; i < g_all.count && s.stored < 64; i++) {
        const owned::Vehicle& v = g_all.all[i];
        if (!v.boat || v.empty()) continue;
        wire::Row& r = s.boat[s.stored++];
        snprintf(r.id, sizeof(r.id), "%08X%08X", v.idHi, v.idLo);
        nameOf(v.key, r.label, sizeof(r.label));
        const int g = marinas::byItem(v.garage);
        set(r.icon, "boat"), set(r.sign, "boat"), set(r.status, g >= 0 ? marinas::kAll[g].name : EN("Not in a marina"));
    }
}
void send() {
    static constexpr const char* kTexts[] = {EN("SERVICES"), EN("COSMETICS"), EN("BODYWORK"), EN("PERFORMANCE"), EN("STORED BOATS"), EN("Nothing here for this boat."), EN("You have no registered boats."), EN("This boat comes one way only."), EN("RATING"), EN("NONE"), EN("PAINT TYPE"), EN("BACK"), EN("EXIT"), EN("YES"), EN("NO"), EN("This can't be undone.")};
    if (wire::wordsJson(kTexts, static_cast<int>(sizeof(kTexts) / sizeof(kTexts[0])), g_json, sizeof(g_json), words::get)) emit("vicegarage.boatshop.words", g_json);
    // VISE drops a longer one, and the menu would stand still: fewer boats, and a long page in a language of longer texts goes out in English.
    constexpr size_t kMost = 6400;
    const auto size = [](wire::Say say) { const size_t n = wire::stateJson(g_state, g_json, sizeof(g_json), say); return n ? n : sizeof(g_json); };
    while (g_state.stored > 0 && size(words::get) > kMost) g_state.stored--;
    const wire::Say say = size(words::get) > kMost ? wire::asItIs : words::get;
    if (const size_t n = wire::stateJson(g_state, g_json, sizeof(g_json), say)) {
        if (n > 6000) game::logf("the shop's menu: %zu bytes", n);  // near what Luau takes
        emit(kState, g_json);
    }
    else game::logf("the shop's menu is too big to send");
}

#ifdef VGB_EDITOR
// Another kind of boat in the place of the one in the shop, made for it. The player's own waits out on the water, held and unseen. One too long for
// the garage lies in the water before the shop, with the player at its wheel, as when somebody comes with one.
void tryAnother(int by) {
    const shops::Shop& s = shops::kAll[g_open.shop];
    g_state.busy = true, send();
    putBack(), g_page = Page::none, g_list = Where::hidden, g_hover = -1;
    outside(false), lamps(false);
    const boats::Kind* kind = dock::kindOf(g_open.boat);
    int at = kind ? static_cast<int>(kind - boats::kKinds) : 0;
    for (int tries = 0; tries < 6; tries++) {
        do at = (at + by + boats::kCount) % boats::kCount;
        while (!shown(boats::kKinds[at]));
        const uint64_t model = host::native(0x745232A5EAF4CDBFull, {boats::kKinds[at].model});  // the 64-bit one, as in dock::kindOf
        if (!model) { game::logf("test boat %08X: no model", boats::kKinds[at].item); continue; }
        const Model loaded(model);
        if (!loaded.ready) { game::logf("test boat %08X: its model did not load", boats::kKinds[at].item); continue; }
        const auto sizeOf = [](uint64_t m, float (&low)[4], float (&high)[4]) { host::native(0x2FAB58182347222Aull, {m, reinterpret_cast<uint64_t>(low), reinterpret_cast<uint64_t>(high)}); };  // GET_MODEL_DIMENSIONS
        alignas(16) float low[4] = {}, high[4] = {};
        sizeOf(model, low, high);
        const bool fits = stands::placeIn(s.garage, model, low[1], high[1], low[2], high[2], {}).on != stands::On::water;
        const Handle before = g_open.boat;
        outOfTheWay();
        if (!g_mine) {
            g_mine = before, g_mineMarked = g_open.marked, g_mineMark = g_open.mark;
            const float h = s.heading * kDegree;
            place(before, s.x - std::sin(h) * 90, s.y + std::cos(h) * 90, g_open.waterZ, s.heading), hold(before, true);  // well past where one lies while its lights are looked at
            host::native(0x37B27ED0E86B4B03ull, {before.a, before.b, 0});  // SET_ENTITY_VISIBLE
        }
        Handle made = kept(model);
        if (made) lay(made, s);
        else if (static_cast<int32_t>(host::native(0x5649534543525631ull, {model, calls::two(s.x, s.y), bits(g_open.waterZ), bits(s.heading * kDegree)})) == 1)  // VISE::_CREATE_VEHICLE
            for (int i = 0; i < 180 && !made; i++, host::wait(0))
                calls::vehiclesNear(s.x, s.y, 12, [&](const Handle& h) {
                    if (!made && !(h == before) && !(h == g_mine) && host::native(0x6DEF2C9A2589560Cull, {h.a, h.b}) == model && !dock::isMine(h)) made = h;
                });
        if (!made) { game::logf("test boat %08X: it was not made", boats::kKinds[at].item); continue; }
        dock::giveOwner(calls::player(), made);  // else the player, unseen on a boat in the water, trespasses
        hold(made, true);
        g_open.boat = made, g_open.length = lengthOf(made), g_open.frames = 0, g_open.marked = false, g_was = {};
        g_pointed = nullptr, g_pointedItem = 0;
        rested();
        if (!fits) trailerAway();
        if (!(before == g_mine) && calls::exists(before)) keep(before);
        if (!fits) {
            const shops::Shop w = afloat();
            lay(made, w), seen(), atTheWheel(made);
            for (int i = 0; i < 60 && !(calls::vehicleOf(calls::player()) == made); i++) host::wait(0);
            return hold(made, true), camera(), game::logf("test boat %08X, %.1f m, in the water", boats::kKinds[at].item, g_open.length);
        }
        if (intoGarage(made)) return game::logf("test boat %08X, %.1f m", boats::kKinds[at].item, g_open.length);
    }
    game::logf("no other boat could be shown");
}
// The player's own boat is the one in the shop again; what stood in for it: to be taken away.
Handle mineAgain() {
    if (!g_mine) return {};
    const Handle other = g_open.boat;
    g_open.boat = g_mine, g_open.marked = g_mineMarked, g_open.mark = g_mineMark, g_mine = {}, g_was = {};
    if (calls::exists(g_open.boat)) g_open.length = lengthOf(g_open.boat), host::native(0x37B27ED0E86B4B03ull, {g_open.boat.a, g_open.boat.b, 1});  // SET_ENTITY_VISIBLE
    return other;
}
#endif
void close() {
    if (g_open.shop < 0) return;
    emit(kState, "{\"v\":1,\"open\":false}");
    putBack(), texts(false), lamps(false);
#ifdef VGB_EDITOR
    if (const Handle other = mineAgain(); other && calls::exists(other)) {
        outOfTheWay(), keep(other);
        if (!g_open.trailer) {  // that one lay in the water: the player's own is put back here, else by outOfGarage
            const Handle b = g_open.boat;
            g_open.length = lengthOf(b);
            const shops::Shop w = afloat();
            lay(b, w), host::wait(0), seen(), remark(b), hold(b, false), atTheWheel(b);
        }
    }
#endif
    outOfGarage(), noCamera(), minimap(true);
    seatGuests(g_open.boat), g_guestCount = 0;
    if (calls::exists(g_open.boat)) hold(g_open.boat, false);
    SetEnvironmentVariableA(kOpen, nullptr);
    game::logf("the player leaves %s", shops::kAll[g_open.shop].name);
    g_open = {}, g_was = {}, g_page = Page::none, g_list = Where::hidden, g_hover = -1, g_gate.shut();
}

// The boat is sold: the money comes, its record goes, and the player stands before the hall. No money, no sale: the boat stays (B-111). When the game
// keeps the record the money goes back.
void sellIt(uint8_t* base) {
    const uint32_t get = salePrice(), look = hooks::lookOf(g_open.boat.a, g_open.boat.b);
    const boats::Kind* kind = dock::kindOf(g_open.boat);
    g_asked = false;
    const owned::Vehicle* v = look && owned::read(base, g_all) ? g_all.byLook(look) : nullptr;
    if (!get || !kind || (look && !v) || (!look && !gifts::pay(base, get))) return host::subtitle(EN("The boat could not be sold."));
    if (look) {
        owned::Money before;
        uint32_t full = 0;
        if (!owned::money(base, before)) return host::subtitle(EN("The boat could not be sold."));
        listing::sale(v->key, true, full);
        // Refused, or no answer in time: what counts is whether the record is still there.
        if (!gifts::sellOff(v->inventory, *v) && !(owned::read(base, g_all) && !g_all.byLook(look))) return host::subtitle(EN("The boat could not be sold."));
        gifts::settle(base, before.dollars, full, get);
        upgrades::set(look, {}), lost_boats::changed();
        if (dock::outLook() == look) dock::out(0);
    }
    game::logf("%08X sold for $%u%s", kind->item, get, look ? ": it is no longer registered" : ", not the player's own");
#ifdef VGB_EDITOR
    if (trying()) return close();  // it goes, and the player's own is back
#endif
    const Handle sold = g_open.boat;
    const shops::Shop s = shops::kAll[g_open.shop];
    emit(kState, "{\"v\":1,\"open\":false}");
    putBack(), texts(false), lamps(false), trailerAway(), outOfTheWay();
    if (calls::exists(sold)) dock::takeAway(sold);
    const Handle ped = calls::player();
    host::native(0x53E25C7ADC65CCAEull, {ped.a, ped.b, calls::two(s.onFoot.x, s.onFoot.y), bits(s.onFoot.z), 0, 0, 0, 0});  // SET_ENTITY_COORDS_NO_OFFSET
    for (int i = 0; i < g_guestCount; i++)
        if (Guest& g = g_guests[i]; stillHere(g, sold)) {
            g.put = true, g.x = s.onFoot.x + 1.2f * static_cast<float>(i + 1), g.y = s.onFoot.y;
            host::native(0x53E25C7ADC65CCAEull, {g.ped.a, g.ped.b, calls::two(g.x, g.y), bits(s.onFoot.z), 0, 0, 0, 0});
        }
    seen(), g_guestCount = 0, noCamera(), minimap(true), SetEnvironmentVariableA(kOpen, nullptr);
    g_open = {}, g_was = {}, g_page = Page::none, g_list = Where::hidden, g_hover = -1, g_gate.shut();
}

void open(uint8_t* base, int at, const Handle& boat, const bool (&owned)[marinas::kCount]) {
    AcquireSRWLockShared(&g_lock);
    const bool here = g_here;
    ReleaseSRWLockShared(&g_lock);
    if (!here) {
        emit(kAsk, "{\"v\":1}");
        return host::subtitle(EN("The boat shop's menu needs VISE's Luau scripts (vise-luau.asi, part of VISE's default install)."));
    }
    const shops::Shop& s = shops::kAll[at];
    g_open = {}, g_open.shop = at, g_open.boat = boat, g_open.length = lengthOf(boat);
    SetEnvironmentVariableA(kOpen, "1");
    const float z = calls::position(boat).z;
    g_open.waterZ = z;
    company(boat);
    if (const shops::Shop w = afloat(); true) lay(boat, w);
    hold(boat, true);
    if (!intoGarage(boat)) camera();
    char was[32];
    snprintf(was, sizeof(was), "%d %.2f", at, z);
    SetEnvironmentVariableA(kOpen, was);  // a reload while it is in the garage puts it back into the water
    minimap(false), forget(), texts(true);
    fill(base, owned), send();
    game::logf("a boat of %.1f m is in %s", g_open.length, s.name);
}

// Whether that part really stays on the boat: the game leaves off what doesn't go with the rest, without a word. Asked before it is paid.
bool staysOn(uint32_t item) {
    g_state.busy = true, send();  // the menu takes no keys meanwhile
    wear(&item, 1);
    for (int i = 0; i < 14 && g_settle; i++) moveCamera(), workLight(), host::wait(0), settle();
    mods::On has;
    return !calls::exists(g_open.boat) || !mods::on(g_open.boat, has) || mods::in(has, mods::slotOf(item)) == item;
}
// A row of a page chosen: paid, kept with the boat, put on it.
void buy(uint8_t* base, const wire::Do& d, uint32_t inventory, const bool (&owned)[marinas::kCount]) {
    const uint32_t look = hooks::lookOf(g_open.boat.a, g_open.boat.b);
    upgrades::Boat b = upgrades::of(look);
    uint32_t cost = 0;
    int k = -1, l = -1;
    char what[48] = "";
    const int n = atoi(d.id + 1);
    if (g_page == Page::upgrade && sscanf_s(d.id, "u%1d%1d", &k, &l) == 2 && k >= 0 && k < upgrades::kKinds && l >= 0 && l < upgrades::kAll[k].levels)
        cost = upgrades::kPrice[k][l], b.up.at[k] = static_cast<uint8_t>(l), set(what, upgrades::kAll[k].names[l]);
    else if (g_page == Page::respray && d.id[0] == 'c' && n >= 0 && n < paints::kColourCount) {  // the colour, in the paint type shown
        cost = kTypePrice[g_type];
        for (int i = 0; i < zoneColours(); i++) b.put(mods::slotOf(zoneColour(n)[i]), zoneColour(n)[i]);
        for (int i = 0; i < zoneTypes(); i++) b.put(mods::slotOf(zoneType(g_type)[i]), zoneType(g_type)[i]);
        snprintf(what, sizeof(what), "%s %08X, %s", zoneCalled(g_zone).name, paints::kColours[n].name, paints::kTypes[g_type].name);
    } else if (g_page == Page::gear && d.id[0] == 'e' && n >= 0 && n <= carried::kSpots) {
        const auto gear = static_cast<carried::Gear>(g_gear);
        if (n && (!carried::spotName(g_open.boat, gear, n - 1) || carried::whyNot(gear, n - 1))) return send();
        cost = n && !carried::has(b, gear) ? kCarried[g_gear].price : 0;  // it is paid for once: another spot costs nothing
        if (!carried::choose(b, gear, n - 1)) return host::subtitle("This boat can take no more changes."), fill(base, owned), send();
        g_gearShown = -1, snprintf(what, sizeof(what), "%s %s", n ? "with" : "without", kCarried[g_gear].name);
    } else if (g_page == Page::rods && d.id[0] == 'r' && n >= 0 && n <= rods::kSets) {
        const rods::Set* one = n ? rods::set(rodsBoat(), n - 1) : nullptr;
        if (n && !one) return send();
        if (one && !staysOn(one->item)) {
            game::logf("fishing rods %08X don't stay on this boat: not sold", one->item);
            return host::subtitle(EN("That doesn't go with what is on the boat now.")), putBack(), fill(base, owned), send();
        }
        cost = one && rodsNow(b) < 0 ? kRods.price : 0;  // paid for once: other holders cost nothing
        if (!b.put(rods::kSlot, one ? one->item : upgrades::kNone)) return host::subtitle("This boat can take no more changes."), fill(base, owned), send();
        snprintf(what, sizeof(what), "fishing rods: %s", one ? one->name : "none");
    } else if (const parts::Model* pm = partsHere(); pm && g_page == Page::part && d.id[0] == 'p' && g_part < pm->count && n >= 0 && n < choices(parts::kParts[pm->first + g_part])) {
        const parts::Part& p = parts::kParts[pm->first + g_part];
        const uint32_t item = choice(p, n);
        if (upgrades::several(p.slot)) {
            const Lying had = lying(b, p.slot);
            const bool off = !item || lies(had, item);
            if (!off && inTheWayOf(lying(b), item)) return fill(base, owned), send();
            if (!off) {
                g_state.busy = true, send(), wearAlso(p.slot, item);
                for (int i = 0; i < 26 && g_settle; i++) moveCamera(), workLight(), host::wait(0), settle();
                bool stays = true;
                if (mods::On on; mods::on(g_open.boat, on))
                    for (int i = 0; i < g_look.n; i++) stays &= g_look.slot[i] != p.slot || mods::has(on, g_look.item[i]);
                if (!stays) {
                    game::logf("part %08X: %08X doesn't stay on this boat: not sold", p.slot, item);
                    return host::subtitle(EN("That doesn't go with what is on the boat now.")), putBack(), fill(base, owned), send();
                }
            }
            cost = off ? 0 : partPrice(p, item);
            b.clear(p.slot);
            bool room = true;
            for (int i = 0; i < had.n; i++)
                if (item && had.item[i] != item) room &= b.add(p.slot, had.item[i]);
            if (!off) room &= b.add(p.slot, item);
            else if (!b.in(p.slot)) room &= b.put(p.slot, upgrades::kNone);
            if (!room) return host::subtitle(EN("This boat can take no more changes.")), putBack(), fill(base, owned), send();
            snprintf(what, sizeof(what), "part %08X: %s %08X", p.slot, off ? "without" : "with", item);
        } else {
        cost = partPrice(p, choice(p, n));
        if (choice(p, n) && !staysOn(choice(p, n))) {
            game::logf("part %08X: %08X doesn't stay on this boat: not sold", p.slot, choice(p, n));
            return host::subtitle(EN("That doesn't go with what is on the boat now.")), putBack(), fill(base, owned), send();
        }
        if (!b.put(p.slot, choice(p, n) ? choice(p, n) : upgrades::kNone)) return host::subtitle(EN("This boat can take no more changes.")), fill(base, owned), send();
        snprintf(what, sizeof(what), "part %08X: %08X", p.slot, choice(p, n));
        }
    } else return fill(base, owned), send();
    owned::Money m;
    g_state.busy = true, send();
    if (!look || (cost && (!owned::money(base, m) || !gifts::spend(inventory, m, cost)))) host::subtitle(EN("That could not be bought.")), putBack();
    else {
        if (const int at = carried::spotOf(b, carried::kScuba), to = at < 0 ? at : carried::roomFor(carried::kScuba, at); to != at && carried::choose(b, carried::kScuba, to))
            game::logf("the scuba gear moves from spot %d to %d: something stands there now", at, to);
        upgrades::set(look, b), wear(nullptr, 0), g_tried = false, game::logf("boat %08X: %s for $%u", look, what, cost);
        AcquireSRWLockExclusive(&g_lock);
        g_todo.changed(GetTickCount64());
        ReleaseSRWLockExclusive(&g_lock);
    }
    fill(base, owned), send();
}

void choose(uint8_t* base, const wire::Do& d, uint32_t inventory, const bool (&owned)[marinas::kCount]) {
    fill(base, owned);  // what counts is how it is now, not what the menu showed
    const wire::Row* r = nullptr;
    const auto find = [&](const wire::Row* rows, int n) {
        for (int i = 0; i < n; i++)
            if (!strcmp(rows[i].id, d.id)) r = &rows[i];
    };
    if (d.list == kServices) find(g_state.service, g_state.services);
    if (d.list == kCosmetics) find(g_state.cosmetic, g_state.cosmetics);
    if (d.list == kBodywork) find(g_state.bodywork, g_state.bodyworks);
    if (d.list == kPerformance) find(g_state.performance, g_state.performances);
    if (d.list == kPage) find(g_state.sub, g_state.subs);
    if (!r || r->off) return send();
    if (d.list == kCosmetics && d.id[0] == 'g') {  // a list of parts opens
        for (const Group& g : kGroups)
            if (!strcmp(g.id, d.id)) g_list = g.where, g_page = Page::parts;
        if (!mods::on(g_open.boat, g_was)) game::logf("the boat's mods were not read");
        g_tried = false, g_hover = -1;
        pointAtPage();
        return fill(base, owned), send();
    }
    if (d.list == kBodywork && d.id[0] == 'r') {
        if (!mods::on(g_open.boat, g_was)) game::logf("the boat's mods were not read");
        g_tried = false, g_hover = -1, g_page = Page::rods;
        pointAtPage();
        return fill(base, owned), send();
    }
    if (d.list == kBodywork && d.id[0] == 'e') {
        if (!mods::on(g_open.boat, g_was)) game::logf("the boat's mods were not read");
        g_tried = false, g_hover = -1, g_page = Page::gear, g_gear = atoi(d.id + 1) % carried::kGears, g_gearShown = -1;
        pointAtPage();
        return fill(base, owned), send();
    }
    if (d.list == kBodywork || (d.list == kPage && g_page == Page::parts) || (d.list == kCosmetics && d.id[0] == 's' && d.id[1] >= '0' && d.id[1] <= '9')) {  // one of the parts opens
        const parts::Model* m = partsHere();
        if (!m || d.id[0] != 's' || atoi(d.id + 1) < 0 || atoi(d.id + 1) >= m->count) return send();
        if (!mods::on(g_open.boat, g_was)) game::logf("the boat's mods were not read");
        g_tried = false, g_hover = -1, g_page = Page::part, g_part = atoi(d.id + 1);
        pointAtPage();
        return fill(base, owned), send();
    }
    if (d.list == kCosmetics || d.list == kPerformance) {  // a page opens
        if (!mods::on(g_open.boat, g_was)) game::logf("the boat's mods were not read");
        g_tried = false, g_group = 0, g_hover = -1;
        if (!strncmp(d.id, "respray", 7)) {
            g_page = Page::respray, g_zone = (d.id[7] - '0') >= 1 && (d.id[7] - '0') < kZoneCount ? d.id[7] - '0' : 0, g_type = typeOf(upgrades::of(hooks::lookOf(g_open.boat.a, g_open.boat.b)));
            const upgrades::Boat b = upgrades::of(hooks::lookOf(g_open.boat.a, g_open.boat.b));  // it opens on the group the boat's colour is in
            const uint32_t slot = mods::slotOf(zoneColour(0)[0]), now = b.in(slot) ? b.in(slot) : mods::in(g_was, slot);
            for (int g = 0; g < static_cast<int>(sizeof(paints::kGroups) / sizeof(paints::kGroups[0])); g++)
                for (int i = 0; i < paints::kGroups[g].count; i++)
                    if (zoneColour(paints::kGroups[g].first + i)[0] == now) g_group = g;
        } else g_page = Page::upgrade, g_kind = atoi(d.id + 1) % upgrades::kKinds;
        pointAtPage();
        return fill(base, owned), send();
    }
    // A test boat can be registered, and from then on it is one of the player's like any other.
    if (!strcmp(d.id, "sell")) return g_asked = true, fill(base, owned), send();
    if (trying() && strcmp(d.id, "register") && !hooks::lookOf(g_open.boat.a, g_open.boat.b)) return host::subtitle(EN("This is a test boat: register it to buy something for it.")), send();
    if (d.list == kPage) return buy(base, d, inventory, owned);
    g_state.busy = true, send();
    if (!strcmp(d.id, "repair")) {
        const uint32_t cost = shops::repairDollars(body(g_open.boat), engine(g_open.boat), priceOf(g_open.boat));
        owned::Money m;
        if (cost && owned::money(base, m) && gifts::spend(inventory, m, cost)) {
            host::native(0x562E51A9867EED7Dull, {g_open.boat.a, g_open.boat.b});  // SET_VEHICLE_FIXED
            g_open.mended = GetTickCount64() + 300;
            game::logf("repaired for $%u", cost);
        } else host::subtitle(EN("The boat could not be repaired."));
    } else if (!strcmp(d.id, "restore")) {
        const uint32_t look = hooks::lookOf(g_open.boat.a, g_open.boat.b);
        upgrades::Boat b = upgrades::of(look);
        owned::Money m;
        if (look && b.put(mods::kDirtSlot, upgrades::kNone) && owned::money(base, m) && gifts::spend(inventory, m, kRestorePrice)) {
            mods::wash(g_open.boat), upgrades::set(look, b);
            game::logf("boat %08X: restored for $%u", look, kRestorePrice);
        } else host::subtitle(EN("The boat could not be restored."));
    } else if (!strcmp(d.id, "register")) {
        const uint32_t out = dock::outLook();
        const bool done = dock::enroll(base, g_open.boat, inventory, owned);
        if (done && trying()) dock::out(out);  // it goes to its berth, and the boat the player came with stays the one out
        if (!done) host::subtitle(EN("The boat could not be registered."));
        else if (g_open.trailer) unmark(g_open.boat);  // now it has the mark: off again while it is in the garage
    }
    fill(base, owned), send();
}

}  // namespace

void start() {
    g_file.write(201, 202, L"vicegarageboats_shop", 206);
    const vise_host_api_v1* a = host::api();
    if (!a || !a->subscribe_event || !a->emit_event) return game::logf("the shop's menu: this VISE has no events");
    if (const vise_status_t s = a->subscribe_event(a->ctx, view(kDo), heard, nullptr, &g_sub); s != VISE_OK) return game::logf("the shop's menu: no events: %s", vise_status_name(s));
    emit(kAsk, "{\"v\":1}");  // for a script that was there first
}
void stop() {
    if (g_open.shop >= 0) emit(kState, "{\"v\":1,\"open\":false}");
    const vise_host_api_v1* a = host::api();
    if (a && a->unsubscribe_event && (g_sub.id || g_sub.generation)) a->unsubscribe_event(a->ctx, g_sub), g_sub = {};
    g_file.remove();
}
// The letters of the boats' and makers' names, for VISE to draw before a menu opens (words::Letters); those of our own texts come from family.cpp.
constexpr const char* kModels[] = {"squalo", "speeder700gt", "fortune", "seashark", "seaenchantress", "airgator", "dibnah", "azure", "marquis", "flatdeck", "dinghy", "skivvy", "tao", "torlan",
                                   "nepa", "hemming", "seacab", "rhode", "shasa", "cretacean", "clarion", "calder", "sedna", "yakuruna", "kayak"};
void sendLetters() {
    static uint32_t done = 0;
    const uint32_t now = words::language();
    AcquireSRWLockShared(&g_lock);
    const bool here = g_here;
    ReleaseSRWLockShared(&g_lock);
    if (!here || !now || now == done) return;
    done = now;
    const auto all = std::make_unique<words::Letters>();
    for (const boats::Kind& k : boats::kKinds) {
        char name[128];
        nameOf(k.item, name, sizeof(name), ""), all->add(name);
    }
    for (const char* m : kModels) {
        char name[128];
        if (const uint32_t maker = static_cast<uint32_t>(host::native(0xC25D404CF77FA2CDull, {signs::key64(m)}))) nameOf(maker, name, sizeof(name), ""), all->add(name);  // _GET_VEHICLE_MAKE_NAME_HASH_FROM_MODEL
    }
    if (!all->count()) return;
    emit("vicegarage.boatshop.letters", ("{\"v\":1,\"text\":\"" + all->text() + "\"}").c_str());
    game::logf("the shop's menu: %d letters of names asked for before it opens", all->count());
}
void saveLoaded() { close(), g_gate.open(); }
void home(int reached) { g_home = reached; }
Handle boat() { return g_open.boat; }

void frame(uint8_t* base, const Handle& ped, const bool (&owned)[marinas::kCount]) {
    static bool first = true;
    if (g_open.shop < 0) sendLetters();
    settle();
    upgrades::inShop(g_open.shop >= 0 ? g_open.boat.a : 0, g_open.shop >= 0 ? g_open.boat.b : 0);
    if (g_open.shop >= 0 && calls::exists(g_open.boat)) {
        const upgrades::Boat b = upgrades::of(hooks::lookOf(g_open.boat.a, g_open.boat.b));
        const auto on = [&](carried::Gear g) { return g_page == Page::gear && g_gear == g && g_gearShown >= 0 ? g_gearShown - 1 : carried::spotOf(b, g); };
        carried::tryOn(g_open.boat, on(carried::kScuba));
    } else carried::tryOn({}, -1);
    const Handle v = calls::vehicleOf(ped);
    if (first) {
        first = false;
        char t[32];
        if (GetEnvironmentVariableA(kOpen, t, sizeof(t))) {  // the copy before went while a boat was in the shop
            int at = -1;
            float z = 0;
            if (v && sscanf_s(t, "%d %f", &at, &z) == 2 && at >= 0 && at < shops::kCount) {
                const shops::Shop w = ahead(shops::kAll[at], shops::farther(shops::kAll[at], lengthOf(v), widthOf(v)));
                place(v, w.x, w.y, z, w.heading);
            }
            noCamera(), minimap(true), seen(), SetEnvironmentVariableA(kOpen, nullptr), g_gate.shut();
            if (v) hold(v, false);
        }
    }
    if (g_open.shop >= 0) {
        if (host::native(0x18AFB44582A4E077ull, {ped.a, ped.b}) & 0xFF) return game::logf("the player died in the shop"), close();  // IS_ENTITY_DEAD
        if (!calls::exists(g_open.boat) || (!g_open.trailer && !(v == g_open.boat))) return close();
        // The game can put a boat of its own into the hall just after ours went in (one stood in ours, 2026-12-22): looked after for half a minute.
        if (g_open.trailer && g_open.frames < 900 && ++g_open.frames % 45 == 0) clearHall(shops::kAll[g_open.shop].garage, g_open.boat, g_open.trailer);
        static int look = 0;
        if (g_open.inside() && ++look % 30 == 0) workersAside();
        outside(g_list == Where::lights), moveCamera(),
#ifdef VGB_EDITOR
            withEditor(),
#endif
            workLight(), lamps(g_list == Where::lights), steady();
#ifdef VGB_EDITOR
        if (shopview::Link* l = editor(); l && l->step) {
            const int by = l->step;
            tryAnother(by), l->step = 0;
            return forget(), fill(base, owned), send();
        }
#endif
        const wire::Do d = next();
        if (g_open.mended && GetTickCount64() >= g_open.mended) g_open.mended = 0, fill(base, owned), send();
        if (g_asked && d.what != wire::What::none) {  // yes, or anything else for no
            g_asked = false;
            if (d.what == wire::What::row && !strcmp(d.id, "yes")) { const AtWork now; g_state.busy = true, send(), sellIt(base); }
            if (g_open.shop < 0) return;
            if (d.what != wire::What::exit) return fill(base, owned), send();
        }
        if (d.what == wire::What::exit) return close();
        if (d.what == wire::What::back) {  // from a part to the list it was opened from, else to the tabs
            putBack(), g_gearShown = -1;
            if (g_page == Page::part && g_list != Where::hidden) g_page = Page::parts;
            else g_page = Page::none, g_list = Where::hidden;
            return point(nullptr), fill(base, owned), send();
        }
        if (g_page == Page::gear && d.what == wire::What::hover) return g_gearShown = d.id[0] == 'e' ? std::clamp(atoi(d.id + 1), 0, carried::kSpots) : 0, pointAtPage();
        if (g_page == Page::rods && d.what == wire::What::hover) {  // tried on
            const int n = d.id[0] == 'r' ? atoi(d.id + 1) : 0;
            const rods::Set* one = n > 0 ? rods::set(rodsBoat(), n - 1) : nullptr;
            const uint32_t item = one ? one->item : 0;
            wear(&item, one ? 1 : 0, nullptr, 0, one ? 0 : rods::kSlot);
            return point(rodsFocus(one ? n - 1 : 0));
        }
        if (g_page == Page::part && d.what == wire::What::hover) {  // tried on
            const parts::Model* m = partsHere();
            const int n = atoi(d.id + 1);
            if (!m || g_part >= m->count || d.id[0] != 'p' || n < 0 || n >= choices(parts::kParts[m->first + g_part])) return;
            const parts::Part& p = parts::kParts[m->first + g_part];
            const uint32_t item = choice(p, n);
            if (!item || !upgrades::several(p.slot)) wear(&item, item ? 1 : 0, nullptr, 0, item ? 0 : p.slot);
            else if (lies(lying(upgrades::of(hooks::lookOf(g_open.boat.a, g_open.boat.b)), p.slot), item)) wear(nullptr, 0);
            else wearAlso(p.slot, item);
            point(focusOf(p, item), item ? item : upgrades::kNone);
            return;
        }
        if (g_page == Page::respray && (d.what == wire::What::hover || d.what == wire::What::group || d.what == wire::What::type)) {
            const int n = atoi(d.what == wire::What::hover ? d.id + 1 : d.id);
            const upgrades::Boat b = upgrades::of(hooks::lookOf(g_open.boat.a, g_open.boat.b));
            const int groups = static_cast<int>(sizeof(paints::kGroups) / sizeof(paints::kGroups[0]));
            if (d.what == wire::What::hover && d.id[0] == 'c' && n >= 0 && n < paints::kColourCount) g_hover = n;
            if (d.what == wire::What::group && n >= 0 && n < groups) g_group = n, g_hover = -1;
            if (d.what == wire::What::type && n >= 0 && n < typesHere()) g_type = n;
            preview();
            if (d.what != wire::What::hover) fill(base, owned), send();  // another group's colours, or other prices
            return;
        }
        if (d.what == wire::What::row) { const AtWork now; choose(base, d, calls::inventoryOf(ped), owned); }
        return;
    }
    const calls::Vec p = calls::position(v ? v : ped);  // far from every shop, in a boat or not: the next one may open
    bool by = false;
    for (const shops::Shop& s : shops::kAll) by |= std::hypot(s.x - p.x, s.y - p.y) < shops::kGone + 5;
    if (!by) return g_gate.open();
    if (!v || !dock::isBoat(v)) return;
    if (const int at = g_gate.ask(p.x, p.y, calls::speed(v)); at >= 0) open(base, at, v, owned);
}

}  // namespace shop
