// Made by a script from the game: do not edit. Each print is the size, the length looked at and the checksum of one function of the game (find.h says how); each place is
// such a function, or what the number at "at" inside it points to. No address of the game is written down anywhere.
#pragma once
#include "find.h"

namespace where {
enum Place { kScriptName, kBuildList, kFreePlaces, kExitPlaces, kFreeSpots, kNearest, kIsBoat, kIsJetski, kWaterHeight, kEnter, kLeave, kFindText, kIconOf, kPositionOf, kEntries, kPath, kItems, kPrices, kAwards, kPlaceList, kProperties, kUnlocks, kInventories, kVehicleData, kListType, kLoadItems, kVehicleKind, kPlaceType, kPlaceState, kPlaceShown, kPlaceSpecial, kPlaceCategory, kPadMove, kPadBack, kTypes, kRay, kRaySeen, kPeek, kMakeName, kPlaceAt, kOnGround, kPutDown, kEquip, kPin, kUnpin, kPresetBack, kGroupMembers, kLocationTypeData, kLocationCoords, kBlipForLocation, kLocationNameHash, kLocationDiscovered, kSetLocations, kLocationEntryCount, kLocationUnseen, kHighlightLocation, kViewedLocation, kFilterRecord, kPlaceOfBlip, kPlaceOfBlipAndIndex, kEstateSpots, kEstateFree, kPlaceFlags, kBlipPicture, kMakeText, kIconWithStyle, kListTold, kAddedAt, kPlaces };
constexpr uint32_t kImageSize = 0xB06D000;  // of the game these were made from
constexpr find::Print kPrints[] = {
    {0x4C, 0x4C, 0xAD306D49FFB58B16ull},
    {0xF03, 0xF03, 0xD9404969FD84BE12ull},
    {0x75, 0x75, 0xDFF0E4AACADE544Aull},
    {0xAE, 0xAE, 0xA29900623782267Bull},
    {0x693, 0x95, 0xBF06EB78B18BB5C7ull},
    {0x128, 0x29, 0x85998CA3A4F79BA1ull},
    {0x53, 0x53, 0x9ED5BDBE8C705B1Cull},
    {0x53, 0x53, 0x60DF677088CE0150ull},
    {0x61, 0x61, 0x6ABE31E7944E81F8ull},
    {0x534, 0x534, 0x43AA3384005FA3D6ull},
    {0x447, 0x447, 0x74580FA8FCBB1FB8ull},
    {0x75, 0x75, 0x18E10BB8E4CFE5CDull},
    {0x54, 0x54, 0x6AF59C1A478311F7ull},
    {0xB9, 0xB9, 0x0B914F7B8B30D317ull},
    {0x4F, 0x4F, 0x279AB2DD43FEC6F0ull},
    {0x403, 0x403, 0xAB320E4858B58784ull},
    {0x7BA, 0x7BA, 0x4BFE1B3EC84EA5C4ull},
    {0xA28, 0xA28, 0x4100EFD4B4D97CA3ull},
    {0xA4, 0xA4, 0x662DFBCA153EF1F4ull},
    {0x718, 0x718, 0xB09EAFEFAE791B54ull},
    {0x1496, 0x1496, 0x4378C11F39306FD8ull},
    {0xA03, 0xA03, 0x2BA30A7AA70EB1E7ull},
    {0xDC, 0xDC, 0x728187B71103532Full},
    {0x701, 0x701, 0xE1E7721611F179E6ull},
    {0x6D, 0x6D, 0x9EDE3D33A15E572Dull},
    {0x3C, 0x3C, 0x01E0C4A6524FBA16ull},
    {0x65, 0x65, 0x95E4D2C497BCA055ull},
    {0x52, 0x52, 0x479179D0AD16D1DEull},
    {0x59, 0x59, 0x88CC3FE839E608F7ull},
    {0x51, 0x51, 0x53FE920AA025C6C1ull},
    {0x56, 0x56, 0xCD55045CB86A0271ull},
    {0x843, 0x843, 0x6245A3DDDE052130ull},
    {0x1F4, 0x1F4, 0xBD4D1ED9DB8C2C9Eull},
    {0x5A78, 0x5A78, 0x8030122445BA3C75ull},
    {0x86, 0x86, 0x174C21F7BE04AA4Aull},
    {0x6F, 0x6F, 0x7C2D4A8F478FEBCCull},
    {0x31, 0x31, 0x3DB6EC89E908723Dull},
    {0x5F, 0x5F, 0xA6939B36B2AA41B9ull},
    {0x85, 0x85, 0x046383EF713337FAull},
    {0x70, 0x70, 0x4CE754EE116CE34Full},
    {0x80, 0x80, 0x7CA7F9515AB7A42Aull},
    {0x68, 0x68, 0x10D71040F6FDE17Eull},
    {0x1CA, 0x1CA, 0xB357DC1CB83C60C9ull},
    {0x247, 0x28, 0xC61457AB7E8AF998ull},
    {0x5E, 0x5E, 0x356BB82AD96700E8ull},
    {0x4F, 0x4F, 0xE9119004B4F5E3CDull},
    {0x56, 0x56, 0x8170983A2980B72Cull},
    {0x56, 0x56, 0x6300E2E6C79862DFull},
    {0x51, 0x51, 0x03D224046AFFA53Eull},
    {0x56, 0x56, 0x76FF1F2F9BD5CCBBull},
    {0x52, 0x52, 0x19806B7155A7E08Bull},
    {0x4F, 0x4F, 0x77E9CB00FF6CBEEAull},
    {0x56, 0x56, 0xFD3496347E9AC9A9ull},
    {0x52, 0x52, 0xEC7F94726FA43BB3ull},
    {0x48, 0x48, 0xAA03D6BF6D590A4Bull},
    {0x48, 0x48, 0xCBCCCFDEC7769366ull},
    {0x3B, 0x3B, 0x998CF81FA9364A74ull},
    {0x65, 0x65, 0x552E1CE51EA56A7Eull},
    {0x4F, 0x4F, 0x73BDD3EA948A7D1Full},
    {0x5E, 0x5E, 0xF03736DA052D8860ull},
    {0x56, 0x56, 0xEEDDB699E35C17C5ull},
    {0x51, 0x51, 0x565F07A53ED39C32ull},
    {0x53, 0x53, 0x6CD456B0302649FFull},
    {0xAE, 0xAE, 0xFAAA3709B95209C3ull},
    {0x51, 0x51, 0xF38A3209E4529E66ull},
    {0x81, 0x81, 0x3790DC4EE2D7541Aull},
    {0x4C, 0x4C, 0x4533A3B2233DB777ull},
};
constexpr find::From kFrom[kPlaces] = {
    {0, 0x0},  // ScriptName
    {1, 0x0},  // BuildList
    {2, 0x0},  // FreePlaces
    {3, 0x0},  // ExitPlaces
    {4, 0x0},  // FreeSpots
    {5, 0x0},  // Nearest
    {6, 0x0},  // IsBoat
    {7, 0x0},  // IsJetski
    {8, 0x0},  // WaterHeight
    {9, 0x0},  // Enter
    {10, 0x0},  // Leave
    {11, 0x0},  // FindText
    {12, 0x27},  // IconOf
    {13, 0x0},  // PositionOf
    {14, 0x0},  // Entries
    {15, 0x0},  // Path
    {16, 0x258},  // Items
    {17, 0x1A},  // Prices
    {16, 0x6D},  // Awards
    {18, 0x49},  // PlaceList
    {19, 0x598},  // Properties
    {20, 0xD51},  // Unlocks
    {21, 0x1C},  // Inventories
    {22, 0x3D},  // VehicleData
    {23, 0x77},  // ListType
    {24, 0x0},  // LoadItems
    {25, 0x10},  // VehicleKind
    {26, 0x0},  // PlaceType
    {27, 0x0},  // PlaceState
    {28, 0x0},  // PlaceShown
    {29, 0x0},  // PlaceSpecial
    {30, 0x0},  // PlaceCategory
    {31, 0x75F},  // PadMove
    {32, 0x1D1},  // PadBack
    {33, 0x2CC},  // Types
    {34, 0x0},  // Ray
    {35, 0x0},  // RaySeen
    {36, 0x0},  // Peek
    {37, 0x0},  // MakeName
    {38, 0x0},  // PlaceAt
    {39, 0x0},  // OnGround
    {40, 0x0},  // PutDown
    {41, 0x0},  // Equip
    {42, 0xA1},  // Pin
    {43, 0x0},  // Unpin
    {44, 0x4F},  // PresetBack
    {45, 0x0},  // GroupMembers
    {46, 0x0},  // LocationTypeData
    {47, 0x0},  // LocationCoords
    {48, 0x0},  // BlipForLocation
    {49, 0x0},  // LocationNameHash
    {50, 0x0},  // LocationDiscovered
    {51, 0x0},  // SetLocations
    {52, 0x0},  // LocationEntryCount
    {53, 0x0},  // LocationUnseen
    {54, 0x0},  // HighlightLocation
    {55, 0x0},  // ViewedLocation
    {56, 0x0},  // FilterRecord
    {57, 0x0},  // PlaceOfBlip
    {58, 0x0},  // PlaceOfBlipAndIndex
    {59, 0x0},  // EstateSpots
    {60, 0x0},  // EstateFree
    {61, 0x0},  // PlaceFlags
    {62, 0x0},  // BlipPicture
    {63, 0x0},  // MakeText
    {64, 0x0},  // IconWithStyle
    {65, 0x0},  // ListTold
    {66, 0x0},  // AddedAt
};
constexpr int kPrintCount = sizeof(kPrints) / sizeof(kPrints[0]);
}  // namespace where
