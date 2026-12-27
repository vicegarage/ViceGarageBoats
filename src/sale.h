// When the marinas are on sale, what they cost, and when the player is at one. No game calls here.
#pragma once
#include <cstdint>

namespace sale {

// The furthest home the player owns, 2 to 5 (ownsHome is indexed by that number). 0: none of them.
int homeReached(const bool (&ownsHome)[6]);
// That home once it can be trusted: the same for 3 seconds of play since the save was loaded. Until then 0, as right after
// loading the game still lists the homes of the save before.
class HomeGate {
public:
    void saveLoaded() { since_ = 0, settled_ = false; }
    int ask(uint64_t nowMs, bool playing, int home);
    bool settled() const { return settled_; }
private:
    uint64_t since_ = 0;
    int home_ = 0;
    bool settled_ = false;
};
// A marina is for sale from its own home on, also after the story has taken that home away again.
bool onSale(int marina, int home);
#define VGB_WHY_NO_MARINA  // for the test, which is shared with older branches
// Why the player, who has no marina, can't register a boat.
const char* whyNoMarina(int home);
enum class Icon { none, forSale, owned };
constexpr Icon iconFor(bool owned, bool onSale) { return owned ? Icon::owned : onSale ? Icon::forSale : Icon::none; }

// What the game asks for registering a vehicle of that price, times the player's setting (percent).
uint32_t registerFee(uint32_t price, uint32_t percent);
// A boat: as a car of its price (the nicer, the more), but never less than its berth size asks (the user, 2026-12-21: by size and niceness;
// the game prices some big boats lower than a 10 m one). size: 0 small, 1 medium, 2 big.
constexpr uint32_t kLeastFee[3] = {1500, 6000, 20000};
uint32_t boatFee(uint32_t price, int size, uint32_t percent);
// What the shop pays for a boat: the game's sale price, less what its repairs cost; never nothing.
constexpr uint32_t sellPrice(uint32_t dollars, uint32_t repairs) { return dollars > repairs + 5 ? dollars - repairs : dollars ? 5 : 0; }
constexpr uint32_t kMostPercent = 400, kPercentStep = 25;

constexpr uint32_t kMostDollars = 10000000;
// The next price up (way 1) or down (-1) in the menu: round numbers, in bigger steps the higher it is.
uint32_t otherPrice(uint32_t dollars, int way);
// Where a price stands on the app's slider, 0..10.
int32_t pricePlace(uint32_t dollars);

// The marina whose boats should be out, for a player at x, y: within 200 m of a berth, then until 230 m away. before: the answer so far.
int nearBy(float x, float y, int before);
// Among the berths themselves: within 15 m of one, then until 25 m away.

}  // namespace sale
