// Generated from Kerosene's npc_kit_items.json (MIT, see THIRD_PARTY.md). {item, pack}: pieces the game's own pedestrians wear.
// The drawable's name tells the cut: loose / regular fit, long length, hu = hood up, c = closed.
#pragma once
#include <cstdint>
struct Piece { uint32_t item, pack; };
// hood up, closed, long sleeves
static const Piece HOODS[] = {
    {0x7E41C355u, 0xA001EA78u},  // Zip Hoodie 3: hoodiezip_fr1_002_regular_c_hu_long_full
    {0xEEFF134Cu, 0xD338E434u},  // Zip Hoodie 3: hoodiezip_fr1_002_regular_c_hu_long_full
    {0xD8E0DEFCu, 0xA03CDD16u},  // Pullover Hoodie 4: hoodiepullover_fr1_003_regular_c_hu_long_full
    {0x21D58A7Eu, 0x44E21C90u},  // Zip Hoodie 3: hoodiezip_fr1_002_regular_c_hu_long_full
    {0x21D58A7Eu, 0x9ED83011u},  // Zip Hoodie 3: hoodiezip_fr1_002_regular_c_hu_long_full
    {0x21D58A7Eu, 0xD859B1DCu},  // Zip Hoodie 3: hoodiezip_fr1_002_regular_c_hu_long_full
    {0x21D58A7Eu, 0xFE3C0583u},  // Zip Hoodie 3: hoodiezip_fr1_002_regular_c_hu_long_full
    {0xA4D4C2D6u, 0xA03CDD16u},  // Zip Hoodie 3: hoodiezip_fr1_002_regular_c_hu_long_full
    {0x4ED5F324u, 0xA03CDD16u},  // Pullover Hoodie 12: hoodiepullover_fr1_011_regular_c_hu_long_full
};
// loose shirt or sweatshirt, closed, long sleeves
static const Piece SHIRTS[] = {
    {0xCAAE870Cu, 0x44E21C90u},  // Casual Shirt 14: shirtcasual_fr1_013_loose_c_oc_un_long_full
    {0xD30B38C1u, 0x05C36E72u},  // Casual Shirt 14: shirtcasual_fr1_013_loose_c_oc_un_long_full
    {0x7941DD9Bu, 0x44E21C90u},  // Blouse Shirt 3: shirtblouse_fr1_002_regular_c_cc_un_long_full
    {0x4409B3BAu, 0x44E21C90u},  // Blouse Shirt 3: shirtblouse_fr1_002_regular_c_cc_un_long_full
    {0xECE69D86u, 0x05C36E72u},  // Casual Shirt 14: shirtcasual_fr1_013_loose_c_oc_un_long_full
    {0x44C2AFE5u, 0x44E21C90u},  // Crewneck Sweatshirt 2: sweatshirtcrewneck_fr1_001_loose_cc_long_full
    {0xA3E35FFCu, 0x44E21C90u},  // V-Neck Sweatshirt 1: sweatshirtvneck_fr1_000_regular_cc_un_long_full
};
// long, loose skirt
static const Piece SKIRTS[] = {
    {0x083C773Du, 0x81413E3Cu},  // Boho Skirt 3: skirtboho_fr1_002_regular_hw_long_full
    {0xDCEE69E2u, 0x44E21C90u},  // Boho Skirt 3: skirtboho_fr1_002_regular_hw_long_full
    {0x7B502388u, 0x44E21C90u},  // Boho Skirt 2: skirtboho_fr1_001_regular_hw_long_full
    {0xB2DA1018u, 0x44E21C90u},  // Boho Skirt 3: skirtboho_fr1_002_regular_hw_long_full
    {0x9B5BA378u, 0x44E21C90u},  // Boho Skirt 3: skirtboho_fr1_002_regular_hw_long_full
    {0x883CAEB7u, 0x44E21C90u},  // Boho Skirt 2: skirtboho_fr1_001_regular_hw_long_full
    {0xFB6E1CB3u, 0x44E21C90u},  // Boho Skirt 2: skirtboho_fr1_001_regular_hw_long_full
    {0xA858A162u, 0x44E21C90u},  // Boho Skirt 3: skirtboho_fr1_002_regular_hw_long_full
    {0x52273CB7u, 0x44E21C90u},  // Pencil Skirt 8: skirtpencil_fr1_007_loose_hw_long_full
    {0x74F0EC77u, 0x44E21C90u},  // Pencil Skirt 8: skirtpencil_fr1_007_loose_hw_long_full
    {0xB3AF3E41u, 0x44E21C90u},  // Pencil Skirt 8: skirtpencil_fr1_007_loose_hw_long_full
    {0xC8D09887u, 0x44E21C90u},  // Pencil Skirt 8: skirtpencil_fr1_007_loose_hw_long_full
    {0x2D8A5DF9u, 0x44E21C90u},  // Boho Skirt 2: skirtboho_fr1_001_regular_hw_long_full
    {0x66829361u, 0x44E21C90u},  // Pencil Skirt 8: skirtpencil_fr1_007_loose_hw_long_full
    {0xCE60C54Du, 0x44E21C90u},  // Pencil Skirt 8: skirtpencil_fr1_007_loose_hw_long_full
};
// long, loose trousers
static const Piece PANTS[] = {
    {0xB46616CCu, 0x44E21C90u},  // Dress Pants 7: pantsdress_fr1_006_loose_mw_long_full
    {0xCD4188B1u, 0x44E21C90u},  // Cargo Pants 22: pantscargo_fr1_021_loose_mw_long_full
    {0xCD4188B1u, 0x0CA9532Au},  // Cargo Pants 22: pantscargo_fr1_021_loose_mw_long_full
    {0x67C81FD0u, 0x44E21C90u},  // Cargo Pants 19: pantscargo_fr1_018_loose_hw_long_full
    {0xB66551D9u, 0xDAFF4881u},  // Cargo Pants 23: pantscargo_fr1_022_loose_mw_long_full
    {0xB46616CCu, 0x0CA9532Au},  // Dress Pants 7: pantsdress_fr1_006_loose_mw_long_full
    {0xE556CF37u, 0xDAFF4881u},  // Track Pants 15: pantstrack_fr1_014_loose_mw_long_full
    {0x67C81FD0u, 0x0CA9532Au},  // Cargo Pants 19: pantscargo_fr1_018_loose_hw_long_full
    {0xD2ED9EB9u, 0x44E21C90u},  // Cargo Pants 22: pantscargo_fr1_021_loose_mw_long_full
    {0xB932CB71u, 0x0CA9532Au},  // Cargo Pants 22: pantscargo_fr1_021_loose_mw_long_full
    {0x1C8D27EEu, 0x44E21C90u},  // Cargo Pants 23: pantscargo_fr1_022_loose_mw_long_full
    {0x8FF7FA03u, 0x44E21C90u},  // Cargo Pants 23: pantscargo_fr1_022_loose_mw_long_full
    {0xFE2FFB27u, 0x44E21C90u},  // Cargo Pants 23: pantscargo_fr1_022_loose_mw_long_full
    {0x232F8A01u, 0x44E21C90u},  // Dress Pants 17: pantsdress_fr1_016_loose_hw_long_full
    {0xE8359B09u, 0x44E21C90u},  // Track Pants 15: pantstrack_fr1_014_loose_mw_long_full
    {0x74D3D8FCu, 0x0CA9532Au},  // Cargo Pants 13: pantscargo_fr1_012_loose_mw_long_full
};

// ---------- Backups from the game's own wardrobe catalogue ----------
// The pieces above belong to pedestrians, and the game may only know them while such a pedestrian's kit is loaded. These
// are always known. The catalogue's long skirts all have a split, so the backup for a skirt is wide trousers.
// Picked by name: how they fall on the body hasn't been seen in the game.
static constexpr uint32_t BASE = 0x44E21C90u;  // the default pack
static const Piece BACKUP_BOTTOMS[] = {
    {0xA86884D4u, BASE},  // Wide Leg Dress Pants, Black Pinstripe
    {0x6E3733F4u, BASE},  // Wide Creased Suit Pants, Black
    {0x83865E92u, BASE},  // Wide Creased Suit Pants, Midnight Blue
    {0x5F1195A9u, BASE},  // Wide Creased Suit Pants, Olive
    {0x03E1DF4Bu, BASE},  // Wide Creased Suit Pants, Taupe
};
static const Piece BACKUP_TOPS[] = {
    {0xFDDA0E89u, BASE},  // Onguard Fleece Sweatshirt, Light Gray
    {0xCAE9BF6Au, BASE},  // Onguard Fleece Sweatshirt, Almond
    {0x1DBA9C94u, BASE},  // Onguard Fleece Sweatshirt, Muted Sage
    {0x9F4B1FB3u, BASE},  // Crew Neck Sweatshirt, Dark Blue
    {0x8D0C7B36u, BASE},  // Crew Neck Sweatshirt, Storm Gray
};
// With a backup top there is no hood, so a scarf covers the head.
static const Piece SCARVES[] = {
    {0x80C75958u, BASE},  // Silk Headscarf, Black & White
    {0xCC4BF060u, BASE},  // Rear Tied Headscarf, Green
    {0x37C2C754u, BASE},  // Silk Headscarf, White & Teal
};
// Men only get clothes when they have none.
static const Piece MEN_TOPS[] = {
    {0x3554529Du, BASE},  // Long Sleeve T-Shirt, Black
    {0xDD0039B9u, BASE},  // Crew Neck Sweatshirt, Faded Navy
    {0x79FED639u, BASE},  // Long Sleeve T-Shirt, White
    {0xE2D6E4B6u, BASE},  // Crew Neck Sweatshirt, Navy
};
static const Piece MEN_BOTTOMS[] = {
    {0x2F4017A8u, BASE},  // Classic Joggers, Dark Brown
    {0xA39C3BEAu, BASE},  // Drawstring Chinos, Black
    {0xBD4DF054u, BASE},  // Classic Joggers, Light Gray
    {0x3F1E7414u, BASE},  // Drawstring Chinos, Blue
};
