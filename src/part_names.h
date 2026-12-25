// The names of a boat's part slots in the menu, and where each goes. The game's own data has a label for every slot ("Hull Waterline
// Respray", read 2026-12-22): these are those, put shorter. A slot that is not here is not offered.
#pragma once
#include <cstdint>

// bodywork, cosmetics: a row of that tab. hull, interior, engine, lights: a row of that list, which opens from Cosmetics.
enum class Where : uint8_t { bodywork, cosmetics, hull, interior, engine, lights, hidden };
struct PartName { uint32_t slot; const char* name; Where where; };
// What a slot is on one boat where it is not what it is on the others (looked at 2026-12-24): there what is the cabin elsewhere is this.
struct PartNameOn { uint32_t model, slot; const char* name; };
inline constexpr PartNameOn kPartNamesOn[] = {
    {0x31E0F119, 0x349B3AB8, "Deck Hatch"},  // 700 GT
    {0x91657C2A, 0x349B3AB8, "Console"},     // Como
};
// Choices left out on one boat because they look there like another one that is kept (the user, 2026-12-24: the Tao's upholstery gives a light and a dark
// look only). A boat that wears one is shown as wearing the other. as 0: like nothing at all.
struct Alike { uint32_t item, as; };
inline constexpr Alike kAlike[] = {
    {0xF9E4C310, 0x87F56033}, {0x5A5781BA, 0x87F56033}, {0x1F1C0C68, 0x87F56033}, {0x3E90E6F1, 0x87F56033}, {0xFBB9400D, 0x87F56033},  // light upholstery
    {0x33C85284, 0x108E2170},                                                                                                      // dark
    {0xEF45CACE, 0},                                                                                                               // deck lights that stay dark
};
inline constexpr PartName kPartNames[] = {
    {0x18824E6B, "Dirt", Where::hidden},  // how dirty the boat is: a state, not a part
    {0xBC96A7E5, "Roof", Where::bodywork},
    {0xFF4FB4A6, "Roof Attachments", Where::bodywork},
    {0x707A6C65, "Roof Accessories", Where::bodywork},
    {0xBE7EF588, "Roof Spoiler", Where::bodywork},
    {0x253270AB, "Roof Lights", Where::bodywork},
    {0x9BBFB64C, "Body Kit", Where::bodywork},
    {0x6DDF749B, "Kits", Where::bodywork},
    {0xF7DF3BD4, "Grille", Where::bodywork},
    {0xBE7E6E4D, "Outboards", Where::bodywork},
    {0x1324C9DA, "Engine", Where::bodywork},
    {0xAC89920D, "Deck Gear", Where::bodywork},
    {0x232D2B5F, "Deck Extras", Where::bodywork},
    {0xF225A922, "Cargo", Where::bodywork},
    {0x216993EA, "Interior", Where::bodywork},
    {0xD628C6AD, "Interior Accessories", Where::bodywork},
    {0xF977AF0D, "Seats", Where::bodywork},
    {0xEE6777A4, "Aerials", Where::bodywork},
    {0x9233BA5E, "Aerial Mounts", Where::bodywork},
    {0x8D608FF1, "Towing", Where::bodywork},
    {0x4D2E23EA, "Catches", Where::bodywork},
    {0x1E614435, "Front Lights", Where::bodywork},
    {0xA3F3538A, "Searchlight", Where::bodywork},
    {0x805D8F10, "Livery", Where::cosmetics},
    {0x46268FEE, "Decals", Where::cosmetics},
    {0xF665AA7A, "Hull Stickers", Where::cosmetics},
    {0x0151FE4D, "Side Stickers", Where::cosmetics},
    {0x6AA21B5A, "Accessory Livery", Where::cosmetics},
    {0x8DEEC911, "Extras Livery", Where::cosmetics},
    {0x5405652C, "Stern Stickers", Where::cosmetics},
    {0x7029E21B, "Bow Stickers", Where::cosmetics},
    {0x086FAB61, "Overlays", Where::cosmetics},
    {0x5DCF79C3, "Extra Overlays", Where::cosmetics},
    {0x2B768E01, "Badges", Where::cosmetics},
    {0x39352203, "Outboard Stickers", Where::cosmetics},
    {0x316CE5E1, "Boat Name", Where::cosmetics},
    {0x31168094, "Name & Number", Where::cosmetics},
    {0x578DE5E6, "Name Color", Where::cosmetics},
    {0x349B3AB8, "Cabin", Where::hull},
    {0xEF0E2FA3, "Cabin 2", Where::hull},
    {0xF7474015, "Cabin 3", Where::hull},
    {0xA228DD7A, "Hull", Where::hull},
    {0xD1181C95, "Waterline", Where::hull},
    {0xD4C4E6B3, "Hardtop", Where::hull},
    {0xDD2C2B3B, "Bumper Strip", Where::hull},
    {0x2D2757FB, "Primary Trim", Where::hull},
    {0x36B46B15, "Secondary Trim", Where::hull},
    {0xA065F82A, "Handrails", Where::hull},
    {0x29D37C44, "Primary Decking", Where::hull},
    {0xB3D79042, "Secondary Decking", Where::hull},
    {0xAB67274F, "Canopy", Where::hull},
    {0xD2EAE9D0, "Canopy Rails", Where::hull},
    {0x1966440B, "Soft Top", Where::hull},
    {0xC3D5DE34, "Ropes", Where::hull},
    {0x1467A9B0, "Mast & Boom", Where::hull},
    {0xDF2C750A, "Fuel Cap", Where::hull},
    {0x58EBCB76, "Frame", Where::hull},
    {0xA00E9BB6, "Primary Fabric", Where::interior},
    {0x32A87BF6, "Secondary Fabric", Where::interior},
    {0x7EB78BC5, "Third Fabric", Where::interior},
    {0x3FF7D4B1, "Fourth Fabric", Where::interior},
    {0xB60B7D76, "Upholstery", Where::interior},
    {0x6F306FBD, "Upholstery 2", Where::interior},
    {0x59682587, "Seat Inserts", Where::interior},
    {0x36CEDDE9, "Seat Centers", Where::interior},
    {0x3140AEBB, "Seat Bolsters", Where::interior},
    {0x5D32DCEC, "Seat Backs", Where::interior},
    {0x33AA7C14, "Piping", Where::interior},
    {0x25A87527, "Stitching", Where::interior},
    {0x578961CD, "Steering Wheel", Where::interior},
    {0x3E6B7CF0, "Wheel Details", Where::interior},
    {0x85BCBEED, "Wheel Center", Where::interior},
    {0xD56EB2A0, "Instrument Panel", Where::interior},
    {0x72C8FC3A, "Dashboard", Where::interior},
    {0x864E173B, "Controls", Where::interior},
    {0x9CA144B6, "Control Grips", Where::interior},
    {0xF9391309, "Interior Trim", Where::interior},
    {0x8A6E4EE1, "Interior Hull", Where::interior},
    {0x9783690B, "Interior Hull 2", Where::interior},
    {0x9791C476, "Interior Decor", Where::interior},
    {0x6F3BF3CB, "Interior Decor 2", Where::interior},
    {0xA2489F08, "Flooring", Where::interior},
    {0xCDAC6FC5, "Speakers", Where::interior},
    {0x7B77A566, "Engine Casing", Where::engine},
    {0x41727B85, "Casing Detail", Where::engine},
    {0x26C6462D, "Casing Detail 2", Where::engine},
    {0xE1E4BC6B, "Casing Detail 3", Where::engine},
    {0x55B394D5, "Rudder", Where::engine},
    {0x257F3440, "Engine Cage", Where::engine},
    {0x3CD412B5, "Propeller Color", Where::engine},
    {0x924525B6, "Cylinder Covers", Where::engine},
    {0xCD9DE464, "Underglow", Where::lights},
    {0x4BA8C802, "Auxiliary Lights", Where::lights},
    {0x3B8F9DA8, "Deck Lights", Where::lights},
    {0xE3285A0D, "Cabin Lights", Where::lights},
    {0xF3B1D1AB, "Cabin Accent Lights", Where::lights},
    {0x04266861, "Deck Accent Lights", Where::lights},
    {0x960A3BB8, "Deck Ceiling Lights", Where::lights},
    {0xA9F7760A, "Outside Ceiling Lights", Where::lights},
    {0xD50A60DF, "Cockpit Lights", Where::lights},
    {0xB2B56355, "Outside Accent Lights", Where::lights},
};
