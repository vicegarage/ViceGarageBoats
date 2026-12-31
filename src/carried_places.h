// Where the scuba gear is on each boat (carried_rules.h). Variants before the plain line of a boat.
#pragma once
#include "carried_rules.h"
#include "words.h"

namespace carried {

// The models used below.
inline constexpr const char* kModels[] = {
    "prop_am_equipment_diving_01a", "prop_am_con_bag_player_scuba_01a",
};
inline constexpr Place kPlaces[] = {
    // No room: these parts of the game stand where the vest would go (looked at from above, each part on each boat, 2026-12-29)
    {0xDD431655, kScuba, 0xAC89920D, 0x91015C2F, 0, 0, 0, {}, 3},  // bombora: Red Life Vest 1
    {0xDD431655, kScuba, 0xAC89920D, 0x66C43838, 0, 0, 0, {}, 3},  // bombora: Orange Life Vest 1
    {0xDD431655, kScuba, 0xAC89920D, 0x4A8ACD6D, 0, 0, 0, {}, 3},  // bombora: Bucket & Dry Bags
    {0xDD431655, kScuba, 0xAC89920D, 0x06C10B06, 0, 0, 0, {}, 1},  // bombora: Crates & Fuel Cans
    {0xDD431655, kScuba, 0xAC89920D, 0x06C10B06, 0, 0, 0, {}, 3},  // bombora: Crates & Fuel Cans
    {0xDD431655, kScuba, 0xAC89920D, 0xB4E52369, 0, 0, 0, {}, 3},  // bombora: Bucket & Tackle Box 1
    {0xDD431655, kScuba, 0xAC89920D, 0xFD108528, 0, 0, 0, {}, 1},  // bombora: Tool Boxes
    {0xDD431655, kScuba, 0xAC89920D, 0x4E2ECC31, 0, 0, 0, {}, 1},  // bombora: Bait Boxes
    {0xAC74C599, kScuba, 0xAC89920D, 0x0D6942CF, 0, 0, 0, {}, 0},  // shasa: Orange Air Mattress 1
    {0x86C1DB22, kScuba, 0x6DDF749B, 0x4967D18D, 0, 0, 0, {}, 0},  // hemming: Trawl Rig
    {0x86C1DB22, kScuba, 0x6DDF749B, 0x8C6CC5E7, 0, 0, 0, {}, 0},  // hemming: Trap Hauler Rig
    {0x86C1DB22, kScuba, 0xAC89920D, 0x3195F285, 0, 0, 0, {}, 3},  // hemming: Barrels & Crates
    {0x86C1DB22, kScuba, 0xAC89920D, 0xE080548C, 0, 0, 0, {}, 3},  // hemming: Leonida Flag & Crates
    {0x86C1DB22, kScuba, 0xAC89920D, 0x8084693F, 0, 0, 0, {}, 3},  // hemming: Barrels & Ropes
    {0x86C1DB22, kScuba, 0xAC89920D, 0x6F3646A3, 0, 0, 0, {}, 1},  // hemming: American Flag & Ropes
    {0x86C1DB22, kScuba, 0xAC89920D, 0x6F3646A3, 0, 0, 0, {}, 3},  // hemming: American Flag & Ropes
    {0x86C1DB22, kScuba, 0xAC89920D, 0xD3FDFBFD, 0, 0, 0, {}, 2},  // hemming: Cable Reels & US Flag
    {0x86C1DB22, kScuba, 0xAC89920D, 0xD3FDFBFD, 0, 0, 0, {}, 3},  // hemming: Cable Reels & US Flag
    {0x86C1DB22, kScuba, 0xAC89920D, 0xF7E9C3D4, 0, 0, 0, {}, 0},  // hemming: Cable Reels & State Flag
    {0x86C1DB22, kScuba, 0xAC89920D, 0xF7E9C3D4, 0, 0, 0, {}, 1},  // hemming: Cable Reels & State Flag
    {0x86C1DB22, kScuba, 0xAC89920D, 0xF7E9C3D4, 0, 0, 0, {}, 3},  // hemming: Cable Reels & State Flag
    {0x86C1DB22, kScuba, 0xAC89920D, 0x04D86774, 0, 0, 0, {}, 0},  // hemming: Cable Reels
    {0x86C1DB22, kScuba, 0xAC89920D, 0x04D86774, 0, 0, 0, {}, 2},  // hemming: Cable Reels
    {0x86C1DB22, kScuba, 0xAC89920D, 0x04D86774, 0, 0, 0, {}, 3},  // hemming: Cable Reels
    {0x86C1DB22, kScuba, 0xAC89920D, 0x15FB9CCF, 0, 0, 0, {}, 3},  // hemming: Cable Reels & Barrels
    {0x86C1DB22, kScuba, 0xAC89920D, 0x295B30F7, 0, 0, 0, {}, 1},  // hemming: Blue Drums 2
    {0x86C1DB22, kScuba, 0xAC89920D, 0x295B30F7, 0, 0, 0, {}, 3},  // hemming: Blue Drums 2
    {0x86C1DB22, kScuba, 0xAC89920D, 0x196F9B6D, 0, 0, 0, {}, 1},  // hemming: Crates & White Ice Chest
    {0x86C1DB22, kScuba, 0xAC89920D, 0x196F9B6D, 0, 0, 0, {}, 3},  // hemming: Crates & White Ice Chest
    {0x86C1DB22, kScuba, 0xAC89920D, 0x4D9BFB1D, 0, 0, 0, {}, 3},  // hemming: Surfboard & Tube
    {0x86C1DB22, kScuba, 0xAC89920D, 0x7663A866, 0, 0, 0, {}, 2},  // hemming: Big Bucket & Net
    {0x86C1DB22, kScuba, 0xAC89920D, 0xCA8E0D68, 0, 0, 0, {}, 2},  // hemming: Beach Party Set
    {0x86C1DB22, kScuba, 0x232D2B5F, 0x728F9FC7, 0, 0, 0, {}, 2},  // hemming: Band Gear & Leonida Flag
    {0x86C1DB22, kScuba, 0x232D2B5F, 0x728F9FC7, 0, 0, 0, {}, 3},  // hemming: Band Gear & Leonida Flag
    {0xE4CBF4DE, kScuba, 0xAC89920D, 0x594E5A85, 0, 0, 0, {}, 1},  // lurepredator: Pool Party Set
    {0x4D6DE464, kScuba, 0xAC89920D, 0xBBB32933, 0, 0, 0, {}, 1},  // skivvy: Tool Box & Buckets
    {0x188EADB9, kScuba, 0xAC89920D, 0x2DF31B59, 0, 0, 0, {}, 1},  // airgator: Dead Gator
    {0x188EADB9, kScuba, 0xAC89920D, 0x2DF31B59, 0, 0, 0, {}, 3},  // airgator: Dead Gator
    {0x188EADB9, kScuba, 0xAC89920D, 0x1D32A5B1, 0, 0, 0, {}, 1},  // airgator: Lawn Chair & Tote
    {0x188EADB9, kScuba, 0xAC89920D, 0x1D32A5B1, 0, 0, 0, {}, 3},  // airgator: Lawn Chair & Tote
    {0x188EADB9, kScuba, 0xAC89920D, 0xDA272586, 0, 0, 0, {}, 1},  // airgator: Brown Sofa
    {0x188EADB9, kScuba, 0xAC89920D, 0xDA272586, 0, 0, 0, {}, 3},  // airgator: Brown Sofa
    {0x188EADB9, kScuba, 0xAC89920D, 0x70433254, 0, 0, 0, {}, 1},  // airgator: Floral Sofa
    {0x188EADB9, kScuba, 0xAC89920D, 0x70433254, 0, 0, 0, {}, 3},  // airgator: Floral Sofa
    {0x188EADB9, kScuba, 0xAC89920D, 0x38645678, 0, 0, 0, {}, 1},  // airgator: Leather Sofa
    {0x188EADB9, kScuba, 0xAC89920D, 0x38645678, 0, 0, 0, {}, 3},  // airgator: Leather Sofa
    {0x188EADB9, kScuba, 0xAC89920D, 0x4687C877, 0, 0, 0, {}, 1},  // airgator: Coiled Hose & Bucket
    {0x188EADB9, kScuba, 0xAC89920D, 0x7920B7F7, 0, 0, 0, {}, 1},  // airgator: Teal Ice Chest 1
    {0x188EADB9, kScuba, 0xAC89920D, 0x7920B7F7, 0, 0, 0, {}, 3},  // airgator: Teal Ice Chest 1
    {0x188EADB9, kScuba, 0xAC89920D, 0xEA8DAE64, 0, 0, 0, {}, 1},  // airgator: Open Tackle Box
    {0x188EADB9, kScuba, 0xAC89920D, 0xDA3DB52D, 0, 0, 0, {}, 1},  // airgator: Blue Ice Chest
    {0x188EADB9, kScuba, 0xAC89920D, 0x6C45BDA5, 0, 0, 0, {}, 3},  // airgator: Gray Cooler
    {0x188EADB9, kScuba, 0xAC89920D, 0x143E8B6C, 0, 0, 0, {}, 1},  // airgator: Large Black Cooler
    {0x188EADB9, kScuba, 0x232D2B5F, 0x1F259DEB, 0, 0, 0, {}, 3},  // airgator: Plywood Boards
    {0x12FE6320, kScuba, 0x6DDF749B, 0x98DA63F7, 0, 0, 0, {}, 2},  // fortune: Trawl Rig, Booms Down
    {0x12FE6320, kScuba, 0x6DDF749B, 0xC0D28352, 0, 0, 0, {}, 2},  // fortune: Trawl Rig, Booms Up
    // squalo
    {0x090E2137, kScuba, 0xF225A922, 0x27C16F4A, 0, 0, 1, {{"prop_am_equipment_diving_01a", .2f, -4.8f, -.073f, 0, 0, 0}}, 0, EN("Swim platform, right")},  // those rods bring a vest of the game's own, at 1.05
    {0x090E2137, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .65f, -4.8f, -.073f, 0, 0, 0}}, 0, EN("Swim platform, right")},
    {0x090E2137, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -1.01f, -4.72f, -.08f, 0, 0, 90}}, 1, EN("Swim platform, left")},
    {0x090E2137, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.8f, -3.1f, .27f, 0, 0, 90}}, 2, EN("Cockpit, left")},
    {0x090E2137, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .9f, -3, .27f, 0, 0, 0}}, 3, EN("Cockpit, right")},
    // speeder700gt
    {0x114F2E01, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .68f, -4.4f, .276f, 0, 0, 0}}, 0, EN("Swim platform, right")},
    {0x114F2E01, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .78f, -2.17f, .47f, 0, 0, 90}}, 1, EN("Cockpit, right")},
    {0x114F2E01, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.92f, -2.17f, .47f, 0, 0, 0}}, 2, EN("Cockpit, left")},
    {0x114F2E01, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.82f, -4.57f, .27f, 0, 0, 90}}, 3, EN("Swim platform, left")},
    {0x114F2E01, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.02f, -2.87f, .71f, 0, 0, 90}}, 4, EN("Behind the cockpit")},
    // shasa
    {0xAC74C599, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -1.15f, -4.6f, .54f, 0, 0, 0}}, 0, EN("Stern, left")},
    {0xAC74C599, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 1.15f, -4.94f, .53f, 0, 0, 90}}, 1, EN("Stern, right")},
    {0xAC74C599, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 1.05f, -3.44f, .74f, 0, 0, 90}}, 2, EN("Cockpit, right")},
    {0xAC74C599, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .65f, -4.24f, .53f, 0, 0, 0}}, 3, EN("Stern, middle")},
    // nepa
    {0x817B35AF, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 0, -2.6f, .371f, 0, 0, 0}}, 0, EN("Behind the seats")},
    {0x817B35AF, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .16f, -4.34f, .78f, 0, 0, 90}}, 1, EN("Stern step")},
    {0x817B35AF, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.74f, -1.24f, .36f, 0, 0, 0}}, 2, EN("Beside the seats, left")},
    {0x817B35AF, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .66f, -1.94f, .36f, 0, 0, 0}}, 3, EN("Cockpit, right")},
    // clarion
    {0xB624A8E8, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 0, -2.1f, .542f, 0, 0, 0}}, 0, EN("Behind the seats")},
    {0xB624A8E8, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .08f, -.88f, .53f, 0, 0, 90}}, 1, EN("Between the seats")},
    // seacab
    {0x8EC6F5C1, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 1.25f, -4.1f, .39f, 0, 0, 0}}, 0, EN("Stern, right")},
    {0x8EC6F5C1, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 1.15f, -1.19f, .38f, 0, 0, 90}}, 1, EN("Right side, back")},
    {0x8EC6F5C1, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 1.15f, 3.21f, .38f, 0, 0, 90}}, 2, EN("Right side, front")},
    // dinghy
    {0x4100255F, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .35f, -2.35f, .46f, 0, 0, 0}}, 0, EN("Stern, right")},
    {0x4100255F, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.35f, -2.35f, .46f, 0, 0, 0}}, 1, EN("Stern, left")},
    {0x4100255F, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.4f, 2, .2f, 0, 0, 90}}, 2, EN("Bow")},
    // skivvy
    {0x4D6DE464, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .45f, -2.45f, .494f, 0, 0, 0}}, 0, EN("Stern, right")},
    {0x4D6DE464, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.3f, 2.2f, .53f, 0, 0, 90}}, 1, EN("Bow")},
    {0x4D6DE464, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.5f, 1.3f, .12f, 0, 0, 90}}, 2, EN("Front deck")},
    {0x4D6DE464, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .5f, -.6f, .12f, 0, 0, 0}}, 3, EN("Middle")},
    // tao
    {0x523624C2, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .3f, -3.2f, -.097f, 0, 0, 0}}, 0, EN("Stern, right")},
    {0x523624C2, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.3f, -3.25f, -.1f, 0, 0, 0}}, 1, EN("Stern, left")},
    // bombora
    {0xDD431655, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .25f, -2.35f, .534f, 0, 0, 0}}, 0, EN("Stern, right")},
    {0xDD431655, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.72f, -2.62f, .58f, 0, 0, 90}}, 1, EN("Stern, left")},
    {0xDD431655, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.7f, -.4f, -.04f, 0, 0, 0}}, 2, EN("Beside the console")},
    {0xDD431655, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 0, 2.3f, .61f, 0, 0, 90}}, 3, EN("Bow")},
    // lurepredator
    {0xE4CBF4DE, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .8f, -1.5f, .375f, 0, 0, 0}}, 0, EN("Beside the bench")},
    {0xE4CBF4DE, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .38f, -3.2f, 1.04f, 0, 0, 0}}, 1, EN("Stern box")},
    {0xE4CBF4DE, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.72f, -.1f, .37f, 0, 0, 90}}, 2, EN("Beside the console")},
    {0xE4CBF4DE, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .58f, 1, .36f, 0, 0, 90}}, 3, EN("Front deck, right")},
    {0xE4CBF4DE, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .18f, 1.8f, .36f, 0, 0, 0}}, 4, EN("Bow")},
    // its flags stand in the holders at the stern: then only the front pair
    // airgator
    {0x188EADB9, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .98f, .5f, .37f, 0, 0, 0}}, 0, EN("Right side")},
    {0x188EADB9, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.6f, 1.9f, .37f, 0, 0, 90}}, 1, EN("Front deck, left")},
    {0x188EADB9, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -1.05f, .53f, .36f, 0, 0, 0}}, 2, EN("Left side")},
    {0x188EADB9, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .6f, 1.9f, .37f, 0, 0, 90}}, 3, EN("Front deck, right")},
    {0x188EADB9, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.95f, -.47f, .38f, 0, 0, 90}}, 4, EN("Left side, back")},
    // seashark
    // azure
    // sedna
    // kayak
    // hemming
    {0x86C1DB22, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .5f, -2.35f, .082f, 0, 0, 0}}, 0, EN("Behind the console")},
    {0x86C1DB22, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .9f, -4, .07f, 0, 0, 90}}, 1, EN("Back deck, right")},
    {0x86C1DB22, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -1.2f, -3.7f, .07f, 0, 0, 90}}, 2, EN("Back deck, left")},
    {0x86C1DB22, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .2f, -5.3f, .07f, 0, 0, 90}}, 3, EN("Stern, middle")},
    // torlan
    {0x64E480BD, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .8f, -6.88f, .574f, 0, 0, 0}}, 0, EN("Swim platform, right")},
    {0x64E480BD, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -1.77f, -7.35f, .56f, 0, 0, 90}}, 1, EN("Stern, left")},
    {0x64E480BD, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -1.47f, -5.85f, .96f, 0, 0, 90}}, 2, EN("Stern step")},
    {0x64E480BD, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.37f, -7.55f, .56f, 0, 0, 90}}, 3, EN("Swim platform, middle")},
    {0x64E480BD, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 1.63f, -7.45f, .56f, 0, 0, 90}}, 4, EN("Stern corner, right")},
    // rhode
    {0x9ACF6D9C, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 1.35f, -4.85f, -.352f, 0, 0, 0}}, 0, EN("Stern, right")},
    {0x9ACF6D9C, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.72f, 3.05f, .14f, 0, 0, 0}}, 1, EN("Front deck")},
    {0x9ACF6D9C, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 1.48f, 1.45f, -.11f, 0, 0, 90}}, 2, EN("Right side")},
    {0x9ACF6D9C, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -1.22f, -4.75f, -.35f, 0, 0, 90}}, 3, EN("Stern, left")},
    // its flags stand in the holders at the stern: then the next pair of holders
    // seaenchantress
    {0x183E006D, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 1.4f, -4.5f, 1.908f, 0, 0, 0}}, 0, EN("Bench, right")},
    {0x183E006D, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 0, -6.2f, 1.45f, 0, 0, 90}}, 1, EN("Stern, middle")},
    {0x183E006D, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.6f, -4.8f, 1.45f, 0, 0, 90}}, 2, EN("Deck, left")},
    {0x183E006D, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .4f, -4.28f, 1.45f, 0, 0, 0}}, 3, EN("Deck, middle")},
    // marquis
    {0x3699E536, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .8f, -8.1f, .25f, 0, 0, 0}}, 0, EN("Stern, right")},
    {0x3699E536, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.83f, -8.15f, .24f, 0, 0, 90}}, 1, EN("Stern, left")},
    // blade500
    {0xE2D35A72, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 0, -1.6f, .48f, 0, 0, 0}}, 0, EN("Behind the seats")},
    {0xE2D35A72, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.01f, -.13f, .47f, 0, 0, 90}}, 1, EN("Cockpit, front")},
    {0xE2D35A72, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .89f, -.73f, .47f, 0, 0, 90}}, 2, EN("Cockpit, right")},
    {0xE2D35A72, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.81f, -.73f, .47f, 0, 0, 90}}, 3, EN("Cockpit, left")},
    // fortune
    {0x12FE6320, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -2.5f, -3.3f, 1.781f, 0, 0, 0}}, 0, EN("Left side")},
    {0x12FE6320, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .27f, 8.6f, 2.85f, 0, 0, 90}}, 1, EN("Bow")},
    {0x12FE6320, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 2.77f, -6.4f, 1.72f, 0, 0, 90}}, 2, EN("Stern, right")},
    // dibnah
    {0x20BEDDD0, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .45f, -11.3f, .401f, 0, 0, 0}}, 0, EN("Swim platform, right")},
    {0x20BEDDD0, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -2.5f, -12.09f, .39f, 0, 0, 90}}, 1, EN("Swim platform, left")},
    {0x20BEDDD0, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 2.5f, -11.19f, .39f, 0, 0, 90}}, 2, EN("Swim platform, far right")},
    {0x20BEDDD0, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 1.6f, -12.19f, .39f, 0, 0, 90}}, 3, EN("Swim platform, corner")},
    {0x20BEDDD0, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.3f, -12.39f, .39f, 0, 0, 90}}, 4, EN("Swim platform, middle")},
    // cretacean
    {0xADBF6A2C, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 3.05f, -11.4f, 1.27f, 0, 0, 0}}, 0, EN("Stern, right")},
    {0xADBF6A2C, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -2.83f, 1.11f, 1.25f, 0, 0, 90}}, 1, EN("Left side")},
    {0xADBF6A2C, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -2.93f, -12.89f, 1.29f, 0, 0, 90}}, 2, EN("Stern, left")},
    {0xADBF6A2C, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 1.87f, -6.69f, 1.26f, 0, 0, 90}}, 3, EN("Back deck")},
    // calder
    {0xBA7D8B65, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -2.75f, -6.7f, .344f, 0, 0, 0}}, 0, EN("Left side")},
    {0xBA7D8B65, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 3.75f, -5.71f, .33f, 0, 0, 90}}, 1, EN("Right side")},
    {0xBA7D8B65, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .65f, -7.11f, .33f, 0, 0, 90}}, 2, EN("Stern, middle")},
    {0xBA7D8B65, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 1.8f, -7, .34f, 0, 0, 90}}, 3, EN("Stern, right")},
    // yakuruna
    {0xD7BEA08E, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .45f, -12.75f, .507f, 0, 0, 0}}, 0, EN("Swim platform, right")},
    {0xD7BEA08E, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 1.81f, -13.35f, .5f, 0, 0, 90}}, 1, EN("Stern corner, right")},
    {0xD7BEA08E, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -1.79f, -13.35f, .5f, 0, 0, 90}}, 2, EN("Stern corner, left")},
    {0xD7BEA08E, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", .11f, -13.65f, .5f, 0, 0, 90}}, 3, EN("Swim platform, middle")},
    {0xD7BEA08E, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 2.11f, -12.35f, .69f, 0, 0, 90}}, 4, EN("Right side")},
    // pontoon
    {0xDC91EBD7, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -4.8f, -14.3f, 2.012f, 0, 0, 0}}, 0, EN("Stern, left")},
    {0xDC91EBD7, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -1.12f, 9.06f, 2.39f, 0, 0, 90}}, 1, EN("Wheelhouse")},
    {0xDC91EBD7, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 5.38f, 5.86f, 2, 0, 0, 90}}, 2, EN("Right side")},
    {0xDC91EBD7, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 3.28f, 14.46f, 2, 0, 0, 90}}, 3, EN("Front corner, right")},
    {0xDC91EBD7, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -1.72f, 14.56f, 2, 0, 0, 90}}, 4, EN("Front corner, left")},
    // flatdeck
    {0x38535C4C, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 6.85f, -25.9f, 2.7f, 0, 0, 0}}, 0, EN("Stern, right")},
    {0x38535C4C, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -6.12f, 4.02f, 3.09f, 0, 0, 90}}, 1, EN("Left side, middle")},
    {0x38535C4C, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -6.12f, -7.98f, 3.09f, 0, 0, 90}}, 2, EN("Left side, back")},
    {0x38535C4C, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", 6.08f, -7.98f, 3.09f, 0, 0, 90}}, 3, EN("Right side")},
    {0x38535C4C, kScuba, 0, 0, 0, 0, 1, {{"prop_am_equipment_diving_01a", -.12f, 23.02f, 2.69f, 0, 0, 90}}, 4, EN("Front")},
};
constexpr int kPlaceCount = sizeof(kPlaces) / sizeof(kPlaces[0]);

}  // namespace carried
