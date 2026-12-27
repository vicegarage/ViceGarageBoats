// The shop's views and places made by hand, for a boat, a page of the menu and a choice on it (0: the whole page); where there is none the
// camera finds its own (sight.h). On the boat's own axes, in cm: so one is right in every shop.
#pragma once
#include <cstdint>

namespace views {
struct Own { uint32_t boat; char page[12]; uint32_t item; int16_t eye[3], aim[3]; uint16_t fov; };  // fov: tenths of a degree
struct Stand { uint32_t boat; int16_t along, aside, up, turn, boatAlong, boatUp; };  // turn: tenths of a degree
inline constexpr Own kOwn[] = {
    {0x053F1E1D, "w:main", 0x00000000, {-859, 723, 655}, {326, 190, 96}, 500},  // Sea Enchantress, Whole boat
    {0x053F1E1D, "w:paint1", 0x00000000, {-859, 723, 655}, {326, 190, 96}, 500},  // Sea Enchantress, Respray, zone 1
    {0x053F1E1D, "w:paint2", 0x00000000, {-859, 723, 655}, {326, 190, 96}, 500},  // Sea Enchantress, Respray, zone 2
    {0x053F1E1D, "w:s232D2B5F", 0x00000001, {-398, -988, 415}, {230, 228, 59}, 500},  // Sea Enchantress, Deck Extras, Remove All
    {0x053F1E1D, "w:s232D2B5F", 0xC0213A93, {-398, -988, 415}, {230, 228, 59}, 500},  // Sea Enchantress, Deck Extras, Rubber Mats
    {0x053F1E1D, "w:s29D37C44", 0x00000000, {-610, 611, 1071}, {120, 282, -95}, 500},  // Sea Enchantress, Primary Decking
    {0x053F1E1D, "w:s349B3AB8", 0x00000000, {-859, 723, 655}, {326, 190, 96}, 500},  // Sea Enchantress, Cabin
    {0x053F1E1D, "w:s3B8F9DA8", 0x00000000, {-1223, -882, 830}, {-103, -1, 121}, 425},  // Sea Enchantress, Deck Lights
    {0x053F1E1D, "w:s3B8F9DA8", 0x68558998, {-1223, -882, 830}, {-103, -1, 121}, 425},  // Sea Enchantress, Deck Lights, Blue
    {0x053F1E1D, "w:s805D8F10", 0x00000000, {-859, 723, 655}, {326, 190, 96}, 500},  // Sea Enchantress, Livery
    {0x053F1E1D, "w:s805D8F10", 0x00000001, {-859, 723, 655}, {326, 190, 96}, 500},  // Sea Enchantress, Livery, None
    {0x053F1E1D, "w:sA065F82A", 0x00000000, {-859, 723, 655}, {326, 190, 96}, 500},  // Sea Enchantress, Handrails
    {0x053F1E1D, "w:sA228DD7A", 0x00000000, {-859, 723, 655}, {326, 190, 96}, 500},  // Sea Enchantress, Hull
    {0x053F1E1D, "w:sAC89920D", 0x00000001, {-859, 723, 655}, {326, 190, 96}, 500},  // Sea Enchantress, Deck Gear, Remove All
    {0x053F1E1D, "w:sAC89920D", 0x0CCE5A05, {-399, -988, 414}, {230, 228, 58}, 500},  // Sea Enchantress, Deck Gear, American Flag 5
    {0x053F1E1D, "w:sAC89920D", 0x213A318E, {769, 1048, 906}, {107, 159, 204}, 459},  // Sea Enchantress, Deck Gear, Small Ice Chest
    {0x053F1E1D, "w:sAC89920D", 0x22B4A235, {770, 1048, 906}, {107, 158, 204}, 459},  // Sea Enchantress, Deck Gear, Big American Flag
    {0x053F1E1D, "w:sAC89920D", 0x83C3EC46, {769, 1048, 906}, {107, 159, 204}, 459},  // Sea Enchantress, Deck Gear, Get Armed Banner
    {0x053F1E1D, "w:sAC89920D", 0xEF1F1D28, {-398, -988, 415}, {230, 228, 59}, 500},  // Sea Enchantress, Deck Gear, Dive Tanks
    {0x053F1E1D, "w:sAC89920D", 0xF17621D6, {-399, -988, 414}, {230, 228, 58}, 500},  // Sea Enchantress, Deck Gear, Dive Vest
    {0x053F1E1D, "w:sB3D79042", 0x00000000, {-107, -463, 700}, {-98, -93, 384}, 500},  // Sea Enchantress, Secondary Decking
    {0x053F1E1D, "w:sEF0E2FA3", 0x00000000, {-859, 723, 655}, {326, 190, 96}, 500},  // Sea Enchantress, Cabin 2
    {0x08CE965F, "w:main", 0x00000000, {-1761, 2276, 1042}, {408, 210, 18}, 500},  // Yakuruna, Whole boat
    {0x0B283C70, "main", 0x00000000, {-343, 315, 163}, {270, 38, 37}, 580},  // Kayak, Whole boat
    {0x1CBF2B96, "w:main", 0x00000000, {-1405, 1163, 880}, {376, 135, -87}, 453},  // Fortune, Whole boat
    {0x1CBF2B96, "w:paint1", 0x00000000, {-1226, 1060, 783}, {376, 135, -87}, 453},  // Fortune, Respray, zone 1
    {0x1CBF2B96, "w:paint2", 0x00000000, {-1226, 1060, 783}, {376, 135, -87}, 453},  // Fortune, Respray, zone 2
    {0x1CBF2B96, "w:s29D37C44", 0x00000000, {-859, 776, 1407}, {295, 109, -143}, 453},  // Fortune, Primary Decking
    {0x1CBF2B96, "w:s6DDF749B", 0x00000001, {-1226, 1060, 783}, {376, 135, -87}, 453},  // Fortune, Kits, None
    {0x1CBF2B96, "w:s6DDF749B", 0x98DA63F7, {-2139, 1671, 1504}, {244, -447, 302}, 453},  // Fortune, Kits, Trawl Rig, Booms Down
    {0x1CBF2B96, "w:s6DDF749B", 0xC0D28352, {-2139, 1671, 1504}, {244, -447, 302}, 453},  // Fortune, Kits, Trawl Rig, Booms Up
    {0x1CBF2B96, "w:s6DDF749B", 0xC16E32C9, {-1087, 928, 1115}, {354, -352, 357}, 421},  // Fortune, Kits, Tall Mast & Generator
    {0x1CBF2B96, "w:s6DDF749B", 0xC22C8D28, {-1577, 990, 1361}, {403, -164, 282}, 423},  // Fortune, Kits, Short Mast
    {0x1CBF2B96, "w:sAC89920D", 0x00000001, {-1226, 1060, 783}, {376, 135, -87}, 453},  // Fortune, Deck Gear, Remove All
    {0x1CBF2B96, "w:sAC89920D", 0x2CB99E5B, {-572, -1030, 847}, {-55, -932, 137}, 500},  // Fortune, Deck Gear, Blue Barrel
    {0x1CBF2B96, "w:sAC89920D", 0x3800F54E, {-611, -504, 536}, {86, -1146, 377}, 500},  // Fortune, Deck Gear, Ropes & Crab Pots
    {0x1CBF2B96, "w:sAC89920D", 0x4EFAE2DD, {-572, -1030, 847}, {-55, -932, 137}, 500},  // Fortune, Deck Gear, Net, Bin & Barrel
    {0x1CBF2B96, "w:sAC89920D", 0x61A3CE1D, {-572, -1030, 847}, {-55, -932, 137}, 500},  // Fortune, Deck Gear, Old Buoy
    {0x1CBF2B96, "w:sAC89920D", 0x79F7002E, {-611, -504, 536}, {86, -1146, 377}, 500},  // Fortune, Deck Gear, Crates & Green Barrel
    {0x1CBF2B96, "w:sAC89920D", 0x8906FF82, {-572, -1030, 847}, {-55, -932, 137}, 500},  // Fortune, Deck Gear, Crab Pot Stack
    {0x1CBF2B96, "w:sAC89920D", 0x8A8D9FF0, {-572, -1030, 847}, {-55, -932, 137}, 500},  // Fortune, Deck Gear, White Ice Chest 2
    {0x1CBF2B96, "w:sAC89920D", 0x93F42A8C, {-611, -504, 536}, {86, -1146, 377}, 500},  // Fortune, Deck Gear, Crates & Barrels 1
    {0x1CBF2B96, "w:sAC89920D", 0xA2324708, {-611, -504, 536}, {86, -1146, 377}, 500},  // Fortune, Deck Gear, Blue Drums 1
    {0x1CBF2B96, "w:sD4C4E6B3", 0x00000000, {-594, 711, 1062}, {167, 283, 316}, 500},  // Fortune, Hardtop
    {0x1CBF2B96, "w:sFF4FB4A6", 0x00000000, {-368, 798, 927}, {-69, 610, 624}, 500},  // Fortune, Roof Attachments
    {0x1CBF2B96, "w:sFF4FB4A6", 0x54A748ED, {-368, 798, 927}, {-69, 610, 624}, 500},  // Fortune, Roof Attachments, Searchlights
    {0x24660D3C, "main", 0x00000000, {509, 337, 174}, {100, 51, 66}, 401},  // Boat, Whole boat
    {0x24660D3C, "paint1", 0x00000000, {413, 300, 368}, {100, 51, 68}, 401},  // Boat, Respray, zone 1
    {0x24660D3C, "paint2", 0x00000000, {516, 344, 24}, {100, 51, 66}, 401},  // Boat, Respray, zone 2
    {0x24660D3C, "paint3", 0x00000000, {242, 294, 301}, {38, 53, 50}, 500},  // Boat, Respray, zone 3
    {0x24660D3C, "s31168094", 0x00000000, {511, 340, 158}, {100, 51, 66}, 401},  // Boat, Name & Number
    {0x24660D3C, "s31168094", 0xE2436259, {-349, 109, 151}, {-110, 274, 45}, 500},  // Boat, Name & Number, Number Aft 2
    {0x24660D3C, "s39352203", 0x00000000, {83, -418, 119}, {-43, -307, 60}, 500},  // Boat, Outboard Stickers
    {0x24660D3C, "s7B77A566", 0x00000000, {122, -414, 106}, {-70, -295, 4}, 500},  // Boat, Engine Casing
    {0x24660D3C, "s7B77A566", 0x03C13C30, {186, -36, 233}, {31, -123, 61}, 500},  // Boat, Engine Casing, White 2
    {0x24660D3C, "s7B77A566", 0x23A47BF6, {122, -415, 106}, {-70, -295, 4}, 500},  // Boat, Engine Casing, Black 2
    {0x24660D3C, "s7B77A566", 0x40488DB5, {122, -414, 106}, {-70, -295, 4}, 500},  // Boat, Engine Casing, Charcoal 2
    {0x24660D3C, "s805D8F10", 0x00000000, {378, -409, 34}, {20, -121, 24}, 401},  // Boat, Livery
    {0x24660D3C, "s9783690B", 0x44521B26, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Interior Hull 2, Dark Gray 1
    {0x24660D3C, "s9783690B", 0xA3422B9F, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Interior Hull 2, Charcoal
    {0x24660D3C, "s9783690B", 0xAF219DC3, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Interior Hull 2, Dark Gray 2
    {0x24660D3C, "s9783690B", 0xD04E5D24, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Interior Hull 2, Light Gray
    {0x24660D3C, "sA00E9BB6", 0x265FB7C6, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Primary Fabric, Sand
    {0x24660D3C, "sA00E9BB6", 0x541E059A, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Primary Fabric, Light Gray 1
    {0x24660D3C, "sA00E9BB6", 0x640DC19C, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Primary Fabric, Light Gray 2
    {0x24660D3C, "sA00E9BB6", 0x830455DF, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Primary Fabric, Silver
    {0x24660D3C, "sA00E9BB6", 0x929052E7, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Primary Fabric, Black 3
    {0x24660D3C, "sA00E9BB6", 0xA601E260, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Primary Fabric, Light Gray 3
    {0x24660D3C, "sA00E9BB6", 0xADFA50D4, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Primary Fabric, Light Gray 4
    {0x24660D3C, "sA00E9BB6", 0xAF1F7F10, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Primary Fabric, Black 2
    {0x24660D3C, "sA00E9BB6", 0xBDC56797, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Primary Fabric, Navy
    {0x24660D3C, "sA00E9BB6", 0xC13FAA46, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Primary Fabric, Beige
    {0x24660D3C, "sA00E9BB6", 0xC79B8D37, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Primary Fabric, Light Gray 5
    {0x24660D3C, "sA00E9BB6", 0xD39938EB, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Primary Fabric, Cream
    {0x24660D3C, "sA00E9BB6", 0xD79EC2C1, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Primary Fabric, Yellow 1
    {0x24660D3C, "sA00E9BB6", 0xE443B596, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Primary Fabric, Dark Gray
    {0x24660D3C, "sA00E9BB6", 0xED4FC859, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Primary Fabric, Light Gray 6
    {0x24660D3C, "sA00E9BB6", 0xEED65C99, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Primary Fabric, Orange
    {0x24660D3C, "sA00E9BB6", 0xF4EE42F9, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Primary Fabric, Yellow 2
    {0x24660D3C, "sA00E9BB6", 0xF55BC333, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Primary Fabric, Black 1
    {0x24660D3C, "sA00E9BB6", 0xF770D132, {174, -21, 237}, {18, -108, 65}, 500},  // Boat, Primary Fabric, Purple
    {0x24660D3C, "sD4C4E6B3", 0x00000000, {126, 118, 373}, {-34, -135, 114}, 653},  // Boat, Hardtop
    {0x24660D3C, "sD4C4E6B3", 0x62DA06E5, {126, 118, 373}, {-34, -135, 114}, 653},  // Boat, Hardtop, Bare Metal
    {0x24660D3C, "sD4C4E6B3", 0x6AF649FE, {126, 118, 373}, {-34, -135, 114}, 653},  // Boat, Hardtop, White
    {0x24660D3C, "sD4C4E6B3", 0xCD368E9D, {126, 118, 373}, {-34, -135, 114}, 653},  // Boat, Hardtop, Hull Color
    {0x297907DC, "main", 0x00000000, {-394, 342, 186}, {424, -30, -94}, 550},  // Tao, Whole boat
    {0x297907DC, "paint1", 0x00000000, {-394, 342, 186}, {424, -30, -94}, 550},  // Tao, Respray, zone 1
    {0x297907DC, "paint2", 0x00000000, {-394, 342, 186}, {424, -30, -94}, 550},  // Tao, Respray, zone 2
    {0x297907DC, "s1966440B", 0x00000000, {-228, 148, 334}, {24, 81, 129}, 800},  // Tao, Soft Top
    {0x297907DC, "s31168094", 0x00000000, {36, -520, 134}, {-18, -349, 22}, 442},  // Tao, Name & Number
    {0x297907DC, "s31168094", 0x4F4805B7, {36, -520, 134}, {-18, -349, 22}, 442},  // Tao, Name & Number, Number on the Stern 2
    {0x297907DC, "s32A87BF6", 0x00000000, {-222, 256, 295}, {291, 23, -270}, 550},  // Tao, Secondary Fabric
    {0x297907DC, "s46268FEE", 0x00000000, {-435, 313, 60}, {389, -102, -79}, 550},  // Tao, Decals
    {0x297907DC, "s72C8FC3A", 0x00000000, {-28, -28, 157}, {239, 220, -85}, 550},  // Tao, Dashboard
    {0x297907DC, "s805D8F10", 0x00000000, {-435, 313, 60}, {389, -102, -79}, 550},  // Tao, Livery
    {0x297907DC, "s805D8F10", 0x03EB45AF, {-435, 313, 60}, {389, -102, -79}, 550},  // Tao, Livery, Happy Holidays!
    {0x297907DC, "s8D608FF1", 0x00000000, {-148, -379, 106}, {-26, -190, 50}, 500},  // Tao, Towing
    {0x297907DC, "s8D608FF1", 0x7FF3A35C, {-148, -379, 106}, {-26, -190, 50}, 500},  // Tao, Towing, Ski Tow Post 2
    {0x297907DC, "s9783690B", 0x00000000, {78, 262, 156}, {-43, 88, 29}, 500},  // Tao, Interior Hull 2
    {0x297907DC, "sA00E9BB6", 0x00000000, {-222, 256, 295}, {291, 23, -270}, 550},  // Tao, Primary Fabric
    {0x297907DC, "sAB67274F", 0x00000000, {-228, 148, 334}, {24, 81, 129}, 800},  // Tao, Canopy
    {0x297907DC, "sAC89920D", 0x00000000, {-322, 411, 387}, {-14, 196, 90}, 500},  // Tao, Deck Gear
    {0x297907DC, "sAC89920D", 0x22BDEA5C, {-322, 411, 387}, {-14, 196, 90}, 500},  // Tao, Deck Gear, Snowman
    {0x297907DC, "sB60B7D76", 0x00000000, {-222, 256, 295}, {291, 23, -270}, 550},  // Tao, Upholstery
    {0x297907DC, "sBC96A7E5", 0x00000000, {-366, 285, 362}, {67, 8, 114}, 467},  // Tao, Roof
    {0x297907DC, "sBC96A7E5", 0x24C7AF2E, {-366, 285, 362}, {67, 8, 114}, 467},  // Tao, Roof, Umbrella Top
    {0x297907DC, "w:g3", 0x00000000, {-364, 310, 372}, {109, 79, -9}, 500},  // Tao, Lights
    {0x297907DC, "w:s3B8F9DA8", 0x00000000, {-364, 310, 372}, {109, 79, -9}, 500},  // Tao, Deck Lights
    {0x297907DC, "w:s3B8F9DA8", 0x68558998, {-366, 311, 369}, {109, 79, -9}, 500},  // Tao, Deck Lights, Blue
    {0x297907DC, "w:s3B8F9DA8", 0x836059C3, {-346, 311, 394}, {109, 79, -9}, 500},  // Tao, Deck Lights, Emerald
    {0x31E0F119, "main", 0x00000000, {461, 310, 205}, {88, 81, 70}, 679},  // 700 GT, Whole boat
    {0x31E0F119, "paint1", 0x00000000, {374, 287, 434}, {68, 86, 75}, 679},  // 700 GT, Respray, zone 1
    {0x31E0F119, "paint2", 0x00000000, {486, 443, 76}, {73, 140, 40}, 679},  // 700 GT, Respray, zone 2
    {0x31E0F119, "paint3", 0x00000000, {141, -329, 296}, {2, -78, 42}, 500},  // 700 GT, Respray, zone 3
    {0x31E0F119, "s31168094", 0x00000000, {498, -5, 54}, {-179, 231, 25}, 500},  // 700 GT, Name & Number
    {0x31E0F119, "s349B3AB8", 0x00000000, {17, 450, 296}, {61, 285, 110}, 500},  // 700 GT, Upper Hull
    {0x31E0F119, "sA228DD7A", 0x00000000, {-886, 848, -5}, {305, 283, -20}, 654},  // 700 GT, Lower Hull
    {0x31E0F119, "sBE7E6E4D", 0x00000000, {289, -559, 137}, {-19, -568, -38}, 500},  // 700 GT, Outboards
    {0x5B245C35, "main", 0x00000000, {-445, 420, 149}, {483, 0, 76}, 587},  // Boat, Whole boat
    {0x5B245C35, "paint1", 0x00000000, {-481, 266, 240}, {464, 5, -47}, 587},  // Boat, Respray, zone 1
    {0x5B245C35, "paint5", 0x00000000, {-391, 419, 329}, {463, 5, -48}, 587},  // Boat, Respray, zone 5
    {0x5B245C35, "s1324C9DA", 0x00000000, {-14, -582, 268}, {-10, -245, 175}, 500},  // Boat, Engine
    {0x5B245C35, "s232D2B5F", 0x00000000, {-314, 267, 516}, {-10, 54, 69}, 500},  // Boat, Deck Extras
    {0x5B245C35, "s257F3440", 0x00000000, {-95, -166, 334}, {149, -353, 251}, 580},  // Boat, Engine Cage
    {0x5B245C35, "s29D37C44", 0x00000000, {-356, 25, 442}, {27, 24, -43}, 550},  // Boat, Primary Decking
    {0x5B245C35, "s32A87BF6", 0x00000000, {-184, 109, 343}, {10, 37, 112}, 462},  // Boat, Secondary Fabric
    {0x5B245C35, "s36B46B15", 0x00000000, {-196, -23, 171}, {31, -200, 123}, 717},  // Boat, Secondary Trim
    {0x5B245C35, "s3CD412B5", 0x00000000, {-26, -567, 170}, {-73, -262, 144}, 500},  // Boat, Propeller Color
    {0x5B245C35, "s46268FEE", 0x00000000, {-478, -194, 100}, {373, 159, 67}, 580},  // Boat, Decals
    {0x5B245C35, "s55B394D5", 0x00000000, {-242, -441, 148}, {364, 210, 36}, 580},  // Boat, Rudder
    {0x5B245C35, "s59682587", 0x00000000, {-184, 109, 343}, {10, 37, 112}, 462},  // Boat, Seat Inserts
    {0x5B245C35, "s707A6C65", 0x00000000, {-143, 153, 287}, {59, -223, 172}, 498},  // Boat, Roof Accessories
    {0x5B245C35, "s805D8F10", 0x00000000, {-446, -352, 102}, {323, 277, 67}, 580},  // Boat, Livery
    {0x5B245C35, "s9BBFB64C", 0x00000000, {-449, 438, 330}, {-49, 180, 96}, 500},  // Boat, Body Kit
    {0x5B245C35, "sA00E9BB6", 0x00000000, {-184, 109, 343}, {10, 37, 112}, 462},  // Boat, Primary Fabric
    {0x5B245C35, "sA065F82A", 0x00000000, {-157, 144, 167}, {146, 22, 44}, 717},  // Boat, Handrails
    {0x5B245C35, "sAC89920D", 0x00000000, {-314, 267, 516}, {-10, 54, 69}, 500},  // Boat, Deck Gear
    {0x5B245C35, "sBE7EF588", 0x00000000, {261, -671, 242}, {-13, -397, 150}, 500},  // Boat, Roof Spoiler
    {0x5B245C35, "w:g3", 0x00000000, {-725, 390, 500}, {114, 80, -1}, 500},  // Boat, Lights
    {0x66E7DC59, "w:main", 0x00000000, {-1461, 1138, 898}, {470, 320, 77}, 500},  // Dibnah, Whole boat
    {0x66E7DC59, "w:paint1", 0x00000000, {-1461, 1138, 898}, {470, 320, 77}, 500},  // Dibnah, Respray, zone 1
    {0x66E7DC59, "w:paint2", 0x00000000, {-1461, 1138, 898}, {470, 320, 77}, 500},  // Dibnah, Respray, zone 2
    {0x66E7DC59, "w:s216993EA", 0x5761A87F, {-897, -1416, 753}, {-197, -775, 334}, 561},  // Dibnah, Interior, Palm Terrace
    {0x66E7DC59, "w:s216993EA", 0xD385C689, {-897, -1416, 753}, {-197, -775, 334}, 561},  // Dibnah, Interior, Sun Loungers
    {0x66E7DC59, "w:s216993EA", 0xEAFB304F, {-897, -1416, 753}, {-197, -775, 334}, 561},  // Dibnah, Interior, Three-Seat Sofa
    {0x66E7DC59, "w:s216993EA", 0xED498C3A, {-897, -1416, 753}, {-197, -775, 334}, 561},  // Dibnah, Interior, Palm & Bar
    {0x66E7DC59, "w:s29D37C44", 0x00000000, {-24, -1713, 497}, {-45, -1097, 160}, 500},  // Dibnah, Primary Decking
    {0x66E7DC59, "w:s349B3AB8", 0x00000000, {-1461, 1138, 898}, {470, 320, 77}, 500},  // Dibnah, Cabin
    {0x66E7DC59, "w:s6F3BF3CB", 0x00000000, {35, -824, 280}, {14, -694, 261}, 499},  // Dibnah, Interior Decor 2
    {0x66E7DC59, "w:s9791C476", 0x00000000, {226, -712, 598}, {18, -505, 502}, 552},  // Dibnah, Interior Decor
    {0x66E7DC59, "w:sA228DD7A", 0x00000000, {-1461, 1138, 898}, {470, 320, 77}, 500},  // Dibnah, Hull
    {0x66E7DC59, "w:sA9F7760A", 0x00000001, {-980, -1442, 632}, {12, -145, 95}, 461},  // Dibnah, Outside Ceiling Lights, None
    {0x66E7DC59, "w:sA9F7760A", 0x14CFE03F, {-980, -1442, 632}, {12, -145, 95}, 461},  // Dibnah, Outside Ceiling Lights, Ceiling Lights
    {0x66E7DC59, "w:sAC89920D", 0x00000001, {-507, -1328, 695}, {-202, -1015, 256}, 500},  // Dibnah, Deck Gear, Remove All
    {0x66E7DC59, "w:sAC89920D", 0x2E3DC70F, {-507, -1328, 695}, {-202, -1015, 256}, 500},  // Dibnah, Deck Gear, Twin Leonida Flags
    {0x66E7DC59, "w:sAC89920D", 0x3349F9BF, {-231, 335, 634}, {125, -150, 463}, 500},  // Dibnah, Deck Gear, Beach Ball & Towels 1
    {0x66E7DC59, "w:sAC89920D", 0x36A9463E, {-507, -1328, 695}, {-202, -1015, 256}, 500},  // Dibnah, Deck Gear, American Flag 1
    {0x66E7DC59, "w:sAC89920D", 0x46FB4604, {-231, 335, 634}, {125, -150, 463}, 500},  // Dibnah, Deck Gear, Red Raft & Tote
    {0x66E7DC59, "w:sAC89920D", 0x503BE958, {-231, 335, 634}, {125, -150, 463}, 500},  // Dibnah, Deck Gear, Orange Raft
    {0x66E7DC59, "w:sAC89920D", 0x61C1F80D, {-231, 335, 634}, {125, -150, 463}, 500},  // Dibnah, Deck Gear, Drink & Side Table
    {0x66E7DC59, "w:sAC89920D", 0x9CCD0262, {-231, 335, 634}, {125, -150, 463}, 500},  // Dibnah, Deck Gear, Cooler
    {0x66E7DC59, "w:sAC89920D", 0xB51E7D3A, {-231, 335, 634}, {125, -150, 463}, 500},  // Dibnah, Deck Gear, Potted Palm
    {0x66E7DC59, "w:sAC89920D", 0xC6FCDA7B, {-495, -979, 951}, {-190, -667, 512}, 500},  // Dibnah, Deck Gear, Small Cooler 1
    {0x66E7DC59, "w:sAC89920D", 0xDE0352C9, {-231, 335, 634}, {125, -150, 463}, 500},  // Dibnah, Deck Gear, Patio Heater & Stool
    {0x66E7DC59, "w:sAC89920D", 0xE58C4C43, {-507, -1328, 695}, {-202, -1015, 256}, 500},  // Dibnah, Deck Gear, Leonida Flag
    {0x66E7DC59, "w:sD56EB2A0", 0x00000000, {-143, -503, 606}, {-135, -384, 577}, 114},  // Dibnah, Instrument Panel
    {0x66E7DC59, "w:sE3285A0D", 0x00000000, {-219, -1276, 342}, {20, -230, 44}, 500},  // Dibnah, Cabin Lights
    {0x66E7DC59, "w:sE3285A0D", 0xCFFA86D1, {-219, -1276, 342}, {20, -230, 44}, 500},  // Dibnah, Cabin Lights, Warm White
    {0x66E7DC59, "w:sFF4FB4A6", 0x00000001, {-406, -622, 1138}, {-82, -256, 690}, 500},  // Dibnah, Roof Attachments, Remove All
    {0x66E7DC59, "w:sFF4FB4A6", 0x1AE77E44, {-406, -622, 1138}, {-82, -256, 690}, 500},  // Dibnah, Roof Attachments, Flagpole
    {0x722EF2D7, "main", 0x00000000, {522, 451, 257}, {163, 262, 104}, 791},  // Rhode, Whole boat
    {0x722EF2D7, "paint1", 0x00000000, {382, 377, 260}, {163, 261, 104}, 791},  // Rhode, Respray, zone 1
    {0x722EF2D7, "paint2", 0x00000000, {546, 462, 84}, {163, 261, 104}, 791},  // Rhode, Respray, zone 2
    {0x722EF2D7, "paint3", 0x00000000, {474, 486, 396}, {58, 209, 65}, 515},  // Rhode, Respray, zone 3
    {0x722EF2D7, "s31168094", 0x00000000, {513, 146, 29}, {245, 24, 15}, 791},  // Rhode, Name & Number
    {0x722EF2D7, "s31168094", 0x04FE92F8, {513, 146, 29}, {245, 24, 15}, 791},  // Rhode, Name & Number, On the Sides 4
    {0x722EF2D7, "s31168094", 0x22B7CE6A, {513, 146, 29}, {245, 24, 15}, 791},  // Rhode, Name & Number, No Name 6
    {0x722EF2D7, "s32A87BF6", 0x00000000, {369, -29, 334}, {47, 99, 81}, 500},  // Rhode, Secondary Fabric
    {0x722EF2D7, "s39352203", 0x00000000, {297, -1189, 130}, {-23, -759, -33}, 334},  // Rhode, Outboard Stickers
    {0x722EF2D7, "s39352203", 0x19AE0E8F, {297, -1189, 130}, {-23, -759, -33}, 334},  // Rhode, Outboard Stickers, Shitzu 360
    {0x722EF2D7, "s41727B85", 0x00000000, {297, -1189, 130}, {-23, -759, -33}, 334},  // Rhode, Casing Detail
    {0x722EF2D7, "s46268FEE", 0x00000000, {554, 427, -21}, {173, 226, 19}, 791},  // Rhode, Decals
    {0x722EF2D7, "s46268FEE", 0xE6A4A304, {554, 427, -21}, {173, 226, 19}, 791},  // Rhode, Decals, White Bow
    {0x722EF2D7, "s707A6C65", 0x00000000, {300, 109, 332}, {223, 6, 288}, 772},  // Rhode, Roof Accessories
    {0x722EF2D7, "s805D8F10", 0x00000000, {554, 427, -21}, {173, 226, 19}, 791},  // Rhode, Livery
    {0x722EF2D7, "s805D8F10", 0x00000001, {522, 450, 257}, {163, 261, 104}, 791},  // Rhode, Livery, None
    {0x722EF2D7, "s805D8F10", 0xEC0BE680, {554, 427, -21}, {173, 226, 19}, 791},  // Rhode, Livery, Pink Fade
    {0x722EF2D7, "s9783690B", 0x00000000, {244, -834, 262}, {-19, -457, -3}, 500},  // Rhode, Interior Hull 2
    {0x722EF2D7, "sA00E9BB6", 0x00000000, {369, -29, 334}, {47, 99, 81}, 500},  // Rhode, Primary Fabric
    {0x722EF2D7, "sB60B7D76", 0x00000000, {369, -29, 334}, {47, 99, 81}, 500},  // Rhode, Upholstery
    {0x722EF2D7, "sFF4FB4A6", 0x00000000, {300, 109, 332}, {223, 6, 288}, 772},  // Rhode, Roof Attachments
    {0x722EF2D7, "sFF4FB4A6", 0x79A84D67, {300, 109, 333}, {222, 6, 289}, 772},  // Rhode, Roof Attachments, Radar, Horns & Antennas
    {0x722EF2D7, "w:g3", 0x00000000, {-719, 651, 356}, {338, -41, 47}, 500},  // Rhode, Lights
    {0x7E065833, "w:main", 0x00000000, {-1403, 1207, 739}, {409, 308, 391}, 500},  // Marquis, Whole boat
    {0x7E065833, "w:paint1", 0x00000000, {-1403, 1207, 739}, {409, 308, 391}, 500},  // Marquis, Respray, zone 1
    {0x7E065833, "w:paint2", 0x00000000, {-1403, 1207, 739}, {409, 308, 391}, 500},  // Marquis, Respray, zone 2
    {0x7E065833, "w:s29D37C44", 0x00000000, {-550, 599, 1262}, {102, 276, 36}, 500},  // Marquis, Primary Decking
    {0x7E065833, "w:s349B3AB8", 0x00000000, {-1403, 1207, 739}, {409, 308, 391}, 500},  // Marquis, Cabin
    {0x7E065833, "w:s4BA8C802", 0x00000001, {-1403, 1207, 739}, {409, 308, 391}, 500},  // Marquis, Auxiliary Lights, None
    {0x7E065833, "w:s4BA8C802", 0x2E2352BB, {-1403, 1207, 739}, {409, 308, 391}, 500},  // Marquis, Auxiliary Lights, Floodlights
    {0x7E065833, "w:sAC89920D", 0x00000001, {-906, 615, 764}, {492, 154, -247}, 500},  // Marquis, Deck Gear, Remove All
    {0x7E065833, "w:sAC89920D", 0x07E6E1CA, {-442, -1030, 383}, {356, 12, -333}, 500},  // Marquis, Deck Gear, American Flag 3
    {0x7E065833, "w:sAC89920D", 0x1C6AE751, {-442, -1030, 383}, {356, 12, -333}, 500},  // Marquis, Deck Gear, White Box 1
    {0x7E065833, "w:sAC89920D", 0x2A682A01, {-906, 615, 764}, {492, 154, -247}, 500},  // Marquis, Deck Gear, Bait Bucket & Tackle
    {0x7E065833, "w:sAC89920D", 0x35F69E0B, {-906, 615, 764}, {492, 154, -247}, 500},  // Marquis, Deck Gear, White Cooler 1
    {0x7E065833, "w:sAC89920D", 0x842E8DA1, {-906, 615, 764}, {492, 154, -247}, 500},  // Marquis, Deck Gear, Bow Cooler
    {0x7E065833, "w:sAC89920D", 0xA9F92167, {-906, 615, 764}, {492, 154, -247}, 500},  // Marquis, Deck Gear, White Bucket
    {0x7E065833, "w:sAC89920D", 0xBA7B4F0D, {-442, -1031, 383}, {357, 12, -333}, 500},  // Marquis, Deck Gear, Leonida Flag & Cooler
    {0x7E065833, "w:sAC89920D", 0xC1664AF1, {-906, 615, 764}, {492, 154, -247}, 500},  // Marquis, Deck Gear, Beer & Cooler
    {0x7E065833, "w:sAC89920D", 0xFCC4CFA1, {-906, 615, 764}, {492, 154, -247}, 500},  // Marquis, Deck Gear, Inflatable Raft
    {0x7E065833, "w:sD56EB2A0", 0x00000000, {-239, -656, 310}, {-156, -593, 216}, 500},  // Marquis, Instrument Panel
    {0x7E065833, "w:sEF0E2FA3", 0x00000000, {-1403, 1207, 739}, {409, 308, 391}, 500},  // Marquis, Cabin 2
    {0x7E065833, "w:sF3B1D1AB", 0x00000000, {-704, -803, 570}, {79, -253, 51}, 500},  // Marquis, Cabin Accent Lights
    {0x7E065833, "w:sF3B1D1AB", 0xC5EA56AD, {-704, -803, 570}, {79, -253, 51}, 500},  // Marquis, Cabin Accent Lights, Warm White
    {0x83E7E218, "g0", 0x00000000, {-526, 418, 47}, {194, 95, 2}, 554},  // Squalo, Hull & Deck Colors
    {0x83E7E218, "g1", 0x00000000, {-129, -50, 305}, {-22, -135, 78}, 500},  // Squalo, Interior Colors
    {0x83E7E218, "main", 0x00000000, {-526, 419, 47}, {194, 95, 2}, 554},  // Squalo, Whole boat
    {0x83E7E218, "paint0", 0x00000000, {-526, 418, 47}, {194, 95, 2}, 554},  // Squalo, Respray
    {0x83E7E218, "s29D37C44", 0x00000000, {-279, -607, 308}, {-59, -354, -16}, 470},  // Squalo, Primary Decking
    {0x83E7E218, "s32A87BF6", 0x00000000, {-129, -50, 305}, {-22, -135, 78}, 500},  // Squalo, Secondary Fabric
    {0x83E7E218, "s46268FEE", 0x00000000, {-526, 418, 47}, {194, 95, 2}, 554},  // Squalo, Decals
    {0x83E7E218, "s805D8F10", 0x00000000, {-526, 418, 47}, {194, 95, 2}, 554},  // Squalo, Livery
    {0x83E7E218, "sA00E9BB6", 0x00000000, {-129, -50, 305}, {-22, -135, 78}, 500},  // Squalo, Primary Fabric
    {0x83E7E218, "sAC89920D", 0x00000000, {19, -239, 332}, {57, -258, 88}, 500},  // Squalo, Deck Gear
    {0x83E7E218, "sFF4FB4A6", 0x00000000, {-128, -384, 353}, {3, -293, 251}, 637},  // Squalo, Roof Attachments
    {0x83E7E218, "w:g3", 0x00000000, {-359, -694, 367}, {46, -269, -85}, 500},  // Squalo, Lights
    {0x83E7E218, "w:s960A3BB8", 0x00000000, {-180, -702, 389}, {31, -221, -39}, 500},  // Squalo, Deck Ceiling Lights
    {0x83E7E218, "w:sCD9DE464", 0x00000000, {-192, -785, 90}, {46, -269, -85}, 500},  // Squalo, Underglow
    {0x8B1D0469, "w:main", 0x00000000, {-1739, 939, 942}, {379, 265, -150}, 500},  // CB69, Whole boat
    {0x91657C2A, "main", 0x00000000, {-384, 260, 183}, {441, -45, 13}, 624},  // Como, Whole boat
    {0x91657C2A, "paint0", 0x00000000, {-366, 260, 262}, {407, -32, -83}, 624},  // Como, Respray
    {0x91657C2A, "paint1", 0x00000000, {-372, 317, 235}, {427, -39, -60}, 624},  // Como, Respray, zone 1
    {0x91657C2A, "paint2", 0x00000000, {-318, 274, 202}, {387, -40, -142}, 624},  // Como, Respray, zone 2
    {0x91657C2A, "s2B768E01", 0x00000000, {-223, -293, 46}, {441, -45, 13}, 624},  // Como, Badges
    {0x91657C2A, "s349B3AB8", 0x00000000, {-157, 220, 164}, {317, -126, -134}, 624},  // Como, Upper Hull
    {0x91657C2A, "s39352203", 0x00000000, {-108, -397, 74}, {18, -254, 77}, 733},  // Como, Outboard Stickers
    {0x91657C2A, "s7B77A566", 0x00000000, {-150, -508, 85}, {-18, -273, 24}, 500},  // Como, Engine Casing
    {0x91657C2A, "s9BBFB64C", 0x00000000, {-274, 343, 251}, {69, 131, 70}, 500},  // Como, Body Kit
    {0x91657C2A, "sA00E9BB6", 0x00000000, {-204, -3, 202}, {263, -213, -89}, 624},  // Como, Primary Fabric
    {0x91657C2A, "sA065F82A", 0x00000000, {-165, -5, 145}, {273, -272, -15}, 624},  // Como, Handrails
    {0x91657C2A, "sA228DD7A", 0x00000000, {-384, 310, -2}, {-28, 128, 18}, 500},  // Como, Lower Hull
    {0x91657C2A, "sAC89920D", 0x00000000, {-243, -88, 456}, {203, 99, -297}, 624},  // Como, Deck Gear
    {0x91657C2A, "sBC96A7E5", 0x00000000, {-423, 277, 426}, {36, -28, 121}, 500},  // Como, Roof
    {0x91657C2A, "sFF4FB4A6", 0x00000000, {-423, 277, 426}, {36, -28, 121}, 500},  // Como, Roof Attachments
    {0xA4FF74E6, "main", 0x00000000, {-428, 485, 283}, {425, 186, -67}, 709},  // Shasa, Whole boat
    {0xB42CC155, "main", 0x00000000, {-215, 164, 139}, {216, 38, -46}, 580},  // Azure, Whole boat
    {0xB42CC155, "paint1", 0x00000000, {-215, 164, 139}, {216, 38, -45}, 580},  // Azure, Respray, zone 1
    {0xB42CC155, "paint2", 0x00000000, {-222, -145, 83}, {143, 152, -33}, 580},  // Azure, Respray, zone 2
    {0xB42CC155, "s2B768E01", 0x00000000, {-251, -155, 186}, {-85, -40, 72}, 344},  // Azure, Badges
    {0xB42CC155, "s2B768E01", 0x93DDBFBD, {-251, -155, 186}, {-85, -39, 72}, 344},  // Azure, Badges, Seashark Badge 1
    {0xB42CC155, "s2D2757FB", 0x00000000, {-147, 261, 175}, {-12, 111, 61}, 344},  // Azure, Primary Trim
    {0xB42CC155, "s46268FEE", 0x00000000, {-215, 164, 139}, {216, 38, -46}, 580},  // Azure, Decals
    {0xB42CC155, "s46268FEE", 0x0077B400, {-215, 164, 139}, {216, 38, -46}, 580},  // Azure, Decals, Splinter, Dark Hull
    {0xB42CC155, "s805D8F10", 0x00000000, {-215, 164, 139}, {216, 38, -46}, 580},  // Azure, Livery
    {0xB42CC155, "s805D8F10", 0x00000001, {-215, 164, 139}, {216, 38, -46}, 580},  // Azure, Livery, None
    {0xBE07D567, "main", 0x00000000, {406, 232, 241}, {-11, 19, 33}, 1000},  // '85 Hemming, Whole boat
    {0xBE07D567, "paint1", 0x00000000, {406, 232, 241}, {-11, 19, 33}, 1000},  // '85 Hemming, Respray, zone 1
    {0xBE07D567, "paint2", 0x00000000, {319, 188, 387}, {-11, 19, 33}, 1000},  // '85 Hemming, Respray, zone 2
    {0xBE07D567, "paint3", 0x00000000, {445, 252, 16}, {-11, 19, 33}, 1000},  // '85 Hemming, Respray, zone 3
    {0xBE07D567, "s232D2B5F", 0x00000000, {289, -555, 233}, {-227, -365, -8}, 1000},  // '85 Hemming, Deck Extras
    {0xBE07D567, "s232D2B5F", 0x00000001, {289, -555, 233}, {-227, -365, -8}, 1000},  // '85 Hemming, Deck Extras, Remove All
    {0xBE07D567, "s31168094", 0x00000000, {146, -734, 126}, {-168, -45, 6}, 1000},  // '85 Hemming, Name & Number
    {0xBE07D567, "s31168094", 0xC416B8A6, {367, 363, 7}, {-11, 19, 33}, 1000},  // '85 Hemming, Name & Number, No Name 3
    {0xBE07D567, "s6DDF749B", 0x00000000, {524, 286, 348}, {-119, -366, -110}, 1000},  // '85 Hemming, Kits
    {0xBE07D567, "s6DDF749B", 0x00000001, {524, 286, 348}, {-119, -366, -110}, 1000},  // '85 Hemming, Kits, None
    {0xBE07D567, "s6DDF749B", 0x4967D18D, {524, 285, 349}, {-119, -366, -110}, 1000},  // '85 Hemming, Kits, Trawl Rig
    {0xBE07D567, "s805D8F10", 0x00000000, {406, 232, 241}, {-11, 19, 33}, 1000},  // '85 Hemming, Livery
    {0xBE07D567, "s805D8F10", 0x00000001, {406, 232, 241}, {-11, 19, 33}, 1000},  // '85 Hemming, Livery, None
    {0xBE07D567, "sAC89920D", 0x00000000, {289, -555, 233}, {-227, -365, -8}, 1000},  // '85 Hemming, Deck Gear
    {0xBE07D567, "sAC89920D", 0xE080548C, {289, -555, 233}, {-227, -366, -8}, 1000},  // '85 Hemming, Deck Gear, Leonida Flag & Crates
    {0xBE07D567, "sFF4FB4A6", 0x00000000, {262, 131, 354}, {-49, -28, 114}, 1000},  // '85 Hemming, Roof Attachments
    {0xBE07D567, "sFF4FB4A6", 0xB661D9F9, {262, 131, 354}, {-49, -28, 114}, 1000},  // '85 Hemming, Roof Attachments, Radar & Aerials 1
    {0xCA42BEF4, "main", 0x00000000, {-375, 524, 212}, {395, 60, -53}, 675},  // Seacab, Whole boat
    {0xCA42BEF4, "paint1", 0x00000000, {-351, 509, 294}, {395, 60, -53}, 675},  // Seacab, Respray, zone 1
    {0xCA42BEF4, "paint3", 0x00000000, {-433, 467, 110}, {395, 60, -50}, 675},  // Seacab, Respray, zone 3
    {0xCA42BEF4, "s253270AB", 0x00000000, {-370, 231, 338}, {9, 6, 211}, 500},  // Seacab, Roof Lights
    {0xCA42BEF4, "s253270AB", 0x71C8FA47, {-370, 231, 338}, {9, 6, 211}, 500},  // Seacab, Roof Lights, Taxi Sign
    {0xCA42BEF4, "s29D37C44", 0x00000000, {-160, 441, 221}, {294, 68, -202}, 675},  // Seacab, Primary Decking
    {0xCA42BEF4, "s31168094", 0x00000000, {-305, 578, 139}, {-178, 463, 55}, 500},  // Seacab, Name & Number
    {0xCA42BEF4, "s31168094", 0xBDFF136F, {-305, 578, 139}, {-178, 463, 55}, 500},  // Seacab, Name & Number, No Number on the Bow
    {0xCA42BEF4, "s349B3AB8", 0x00000000, {-236, 457, 263}, {272, -63, -46}, 675},  // Seacab, Cabin
    {0xCA42BEF4, "s39352203", 0x00000000, {-168, -676, 134}, {-10, -486, 35}, 500},  // Seacab, Outboard Stickers
    {0xCA42BEF4, "s39352203", 0x92FCC94A, {-169, -674, 134}, {-10, -486, 35}, 500},  // Seacab, Outboard Stickers, Nagasaki 450
    {0xCA42BEF4, "s7B77A566", 0x00000000, {-187, -688, 101}, {-40, -492, -1}, 500},  // Seacab, Engine Casing
    {0xCA42BEF4, "s805D8F10", 0x00000000, {-498, 350, 72}, {284, -103, -51}, 675},  // Seacab, Livery
    {0xCA42BEF4, "s805D8F10", 0x0354398B, {-498, 350, 72}, {284, -103, -51}, 675},  // Seacab, Livery, Aqua Jet Water Taxi
    {0xCA42BEF4, "s805D8F10", 0x9D7EEB7B, {-516, -42, 127}, {284, -103, -51}, 675},  // Seacab, Livery, Hellyeah! Ad
    {0xCA42BEF4, "s805D8F10", 0xEA590532, {-527, -51, 54}, {286, -114, -54}, 675},  // Seacab, Livery, Hellyeah! Ad, Marked Hull
    {0xCA42BEF4, "sA065F82A", 0x00000000, {-375, 524, 212}, {395, 60, -53}, 675},  // Seacab, Handrails
    {0xCA42BEF4, "sA228DD7A", 0x00000000, {-507, 304, 48}, {370, -10, -54}, 675},  // Seacab, Hull
    {0xCA42BEF4, "sD4C4E6B3", 0x00000000, {-360, 302, 404}, {210, 61, 106}, 787},  // Seacab, Hardtop
    {0xCA42BEF4, "sEF0E2FA3", 0x00000000, {-346, -138, 124}, {369, -86, -160}, 675},  // Seacab, Cabin 2
    {0xD28ACF7A, "w:sCD9DE464", 0x00000000, {-150, -1080, 260}, {0, -600, -30}, 500},  // Nepa, Underglow: from astern
    {0xD28ACF7A, "g0", 0x00000000, {-225, 261, 448}, {269, 39, -225}, 684},  // Nepa, Hull & Deck Colors
    {0xD28ACF7A, "main", 0x00000000, {-344, 316, 275}, {348, 3, -136}, 684},  // Nepa, Whole boat
    {0xD28ACF7A, "paint1", 0x00000000, {-367, 326, 228}, {360, -2, -105}, 684},  // Nepa, Respray, zone 1
    {0xD28ACF7A, "paint2", 0x00000000, {-306, 313, 355}, {308, 36, -186}, 684},  // Nepa, Respray, zone 2
    {0xD28ACF7A, "paint3", 0x00000000, {-308, 204, 206}, {360, -2, -105}, 684},  // Nepa, Respray, zone 3
    {0xD28ACF7A, "s29D37C44", 0x00000000, {-132, 391, 317}, {6, 445, 125}, 500},  // Nepa, Primary Decking
    {0xD28ACF7A, "s32A87BF6", 0x00000000, {-149, -434, 263}, {-50, -280, 119}, 478},  // Nepa, Secondary Fabric
    {0xD28ACF7A, "s41727B85", 0x00000000, {-148, -650, 270}, {-25, -524, 90}, 500},  // Nepa, Casing Detail
    {0xD28ACF7A, "s7B77A566", 0x00000000, {-199, -702, 130}, {-25, -524, 90}, 500},  // Nepa, Engine Casing
    {0xD28ACF7A, "sA00E9BB6", 0x00000000, {-149, -434, 263}, {-50, -280, 119}, 478},  // Nepa, Primary Fabric
    {0xD28ACF7A, "sE1E4BC6B", 0x00000000, {-149, -651, 269}, {-25, -524, 90}, 500},  // Nepa, Casing Detail 3
    {0xD28ACF7A, "w:g3", 0x00000000, {-416, 255, 430}, {152, -11, 41}, 500},  // Nepa, Lights
    {0xD4DC5EFF, "main", 0x00000000, {-264, 166, 72}, {295, -4, 30}, 580},  // Hydroblast, Whole boat
    {0xD4DC5EFF, "paint1", 0x00000000, {-264, 166, 72}, {295, -4, 30}, 580},  // Hydroblast, Respray, zone 1
    {0xD4DC5EFF, "paint2", 0x00000000, {-255, -114, 107}, {32, 5, -10}, 500},  // Hydroblast, Respray, zone 2
    {0xD4DC5EFF, "s2B768E01", 0x00000000, {-58, -17, 147}, {5, 56, 52}, 500},  // Hydroblast, Badges
    {0xD4DC5EFF, "s2D2757FB", 0x00000000, {-39, 252, 136}, {38, 104, 31}, 500},  // Hydroblast, Primary Trim
    {0xD4DC5EFF, "s31168094", 0x00000000, {-144, 87, 68}, {278, 133, -17}, 580},  // Hydroblast, Name & Number
    {0xD4DC5EFF, "s46268FEE", 0x00000000, {-191, 105, 62}, {-8, 29, 24}, 500},  // Hydroblast, Decals
    {0xD4DC5EFF, "s805D8F10", 0x00000000, {-255, -114, 107}, {32, 5, -10}, 500},  // Hydroblast, Livery
    {0xE110FEDB, "g0", 0x00000000, {-566, 463, 360}, {269, 195, -16}, 797},  // Torlan, Hull & Deck Colors
    {0xE110FEDB, "main", 0x00000000, {-566, 463, 360}, {269, 195, -16}, 797},  // Torlan, Whole boat
    {0xE110FEDB, "paint1", 0x00000000, {-566, 463, 360}, {269, 195, -16}, 797},  // Torlan, Respray, zone 1
    {0xE110FEDB, "paint2", 0x00000000, {-473, 582, 220}, {269, 195, -16}, 797},  // Torlan, Respray, zone 2
    {0xE110FEDB, "s29D37C44", 0x00000000, {-187, -878, 256}, {150, 31, -271}, 797},  // Torlan, Primary Decking
    {0xE110FEDB, "s31168094", 0x00000000, {110, -954, 145}, {29, -713, 119}, 536},  // Torlan, Name & Number
    {0xE110FEDB, "s31168094", 0x862FDB8E, {110, -954, 145}, {29, -713, 119}, 536},  // Torlan, Name & Number, On the Stern 7
    {0xE110FEDB, "s349B3AB8", 0x00000000, {-420, 252, 335}, {245, 44, 36}, 797},  // Torlan, Cabin
    {0xE110FEDB, "s707A6C65", 0x00000000, {-217, 116, 393}, {71, -158, 252}, 600},  // Torlan, Roof Accessories
    {0xE110FEDB, "s707A6C65", 0x9922AE70, {-277, 116, 448}, {57, -147, 212}, 660},  // Torlan, Roof Accessories, Open Sunroof
    {0xE110FEDB, "s707A6C65", 0xAD132782, {-217, 116, 393}, {71, -158, 252}, 600},  // Torlan, Roof Accessories, Closed Sunroof
    {0xE110FEDB, "s805D8F10", 0x00000000, {-554, 385, 252}, {246, 123, -16}, 797},  // Torlan, Livery
    {0xE110FEDB, "s805D8F10", 0x00000001, {-566, 463, 360}, {269, 195, -16}, 797},  // Torlan, Livery, None
    {0xE110FEDB, "s805D8F10", 0xC5A920E4, {-554, 385, 252}, {245, 122, -16}, 797},  // Torlan, Livery, Ark Orange
    {0xE110FEDB, "sA228DD7A", 0x00000000, {-671, 304, 138}, {250, 105, -16}, 797},  // Torlan, Hull
    {0xE110FEDB, "sEF0E2FA3", 0x00000000, {-401, -703, 282}, {217, -213, -66}, 797},  // Torlan, Cabin 2
    {0xE110FEDB, "sFF4FB4A6", 0x00000001, {-366, -302, 422}, {-1, -455, 388}, 500},  // Torlan, Roof Attachments, Remove All
    {0xE110FEDB, "sFF4FB4A6", 0x68D54499, {-366, -302, 422}, {-1, -455, 388}, 500},  // Torlan, Roof Attachments, Radar & Aerials 2
    {0xE110FEDB, "w:sCD9DE464", 0x00000000, {-43, -1431, 485}, {-46, -702, 67}, 389},  // Torlan, Underglow
    {0xE110FEDB, "w:sCD9DE464", 0x05155CE2, {-43, -1431, 485}, {-46, -702, 67}, 389},  // Torlan, Underglow, White
    {0xE110FEDB, "w:sE3285A0D", 0x00000000, {-489, -1045, 315}, {108, -78, 15}, 500},  // Torlan, Cabin Lights
    {0xE110FEDB, "w:sE3285A0D", 0x0F707645, {-489, -1045, 315}, {108, -78, 15}, 500},  // Torlan, Cabin Lights, Red
    {0xE110FEDB, "w:sF3B1D1AB", 0x00000000, {-489, -1045, 315}, {108, -78, 15}, 500},  // Torlan, Cabin Accent Lights
};
inline constexpr Stand kStand[] = {
    {0x24660D3C, -60, 223, -5, 408, -68, 5},  // Boat
    {0x31E0F119, -128, 210, 1, 399, 0, 0},  // 700 GT
    {0x722EF2D7, -8, -11, 0, 395, 0, 0},  // Rhode
    {0x83E7E218, 18, 88, 0, 406, 0, 0},  // Squalo
    {0xBE07D567, 85, 8, -5, 409, 0, -49},  // '85 Hemming
    {0xE110FEDB, 155, -36, 0, 391, 31, 0},  // Torlan
};
}  // namespace views
