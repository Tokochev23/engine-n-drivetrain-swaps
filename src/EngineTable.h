#pragma once
#include <cstdint>

constexpr uint32_t HashName(const char* text) {
    uint32_t hash = 0;
    for (; *text; text++) {
        hash += (uint8_t)*text;
        hash += hash << 10;
        hash ^= hash >> 6;
    }
    hash += hash << 3;
    hash ^= hash >> 11;
    return hash + (hash << 15);
}

// The game has nine engine families. Every car comes with one of them, and workshops sell its four stages.
struct Family {
    uint32_t donor;     // the car we name the family after
    uint32_t stages[4]; // part ids, stage 1 to 4
    uint32_t items[4];  // shop item of each stage
};

enum EngineFamily : uint8_t { BANSHEE, TEMPESTA, STALLION, DEVANITY, SULTAN, TRANSGRESSOR, GRANGER, BLISTA, NEON, FAMILY_COUNT };

constexpr Family FAMILIES[FAMILY_COUNT] = {
    {HashName("banshee"),
     {0x1E8930A1, 0x1046941C, 0x04BF7D0E, 0xEE815092},
     {0x1EE11BE3, 0x2BF7360F, 0x3969D0F4, 0x4724EC6A}},
    {HashName("tempesta"),
     {0xAD4B8624, 0x202B6BE6, 0x11EDCF6B, 0x05F7B77F},
     {0xF54BF37D, 0x91DE2C9F, 0xD8FA3ADA, 0xE76C57BE}},
    {HashName("stallion"),
     {0xC0B22743, 0xB2780ACF, 0x194A586E, 0xAF0083DC},
     {0x204617E2, 0xDACD8CE6, 0x4926E9A3, 0xF73945BD}},
    {HashName("devanity"),
     {0x71F2D7BB, 0x84E1FD99, 0x55231E1C, 0x2894C4FC},
     {0x28924DA9, 0x5674296C, 0x48AF8DE3, 0x76796976}},
    {HashName("sultan"),
     {0x1D07C02C, 0xA06346E5, 0x93CC2DB7, 0x83FD8E1A},
     {0x78CBC50B, 0x9298F8A5, 0x9A3307E1, 0xB38A3A8F}},
    {HashName("transgressor"),
     {0xA6445F6C, 0xA80762F2, 0xC2FB98DA, 0xD4AA3C37},
     {0x7F150243, 0x496016DA, 0x5A863926, 0x6BA5DB65}},
    {HashName("granger3600lx"),
     {0xE138DC3E, 0xEFEB79A3, 0x2711E7F7, 0xB46A82A2},
     {0x40EA4741, 0xFB44BBF7, 0xEC0F1D8C, 0x165D7228}},
    {HashName("blista2"),
     {0x77B196AF, 0x86EB3522, 0xA4136F72, 0x2D588206},
     {0xB045325D, 0xA2599686, 0xCBB6E940, 0xBDF64DBF}},
    {HashName("neon"),
     {0xB5A62D4F, 0x8824D259, 0xBA45B69A, 0x659A0D44},
     {0x4EBFBAE6, 0x408A1E7B, 0x6B197399, 0x5CFED764}},
};

// The engines we sell. Power, gears and sound come from the donor. The decade is the donor's too, or the real car's when the
// game doesn't give a year. Sizes are from the real cars.
struct Engine {
    const char* name;  // in the .ini
    const char* title; // in the workshop
    uint32_t donor;
    EngineFamily family; // of the donor, our stages are copied from it
    int price;           // default, the .ini can change it
};

constexpr Engine ENGINES[] = {
    {"Vitello", "2010s V12 Engine 6.5L", HashName("vitello"), TEMPESTA, 22000},
    {"Jubilee", "2010s V12 Engine 6.75L", HashName("jubilee"), TEMPESTA, 17000},
    {"Cheetah", "'90s Flat-12 Engine 4.9L", HashName("cheetah2"), BLISTA, 12500},
    {"Tempesta", "2010s V10 Engine 5.2L", HashName("tempesta"), TEMPESTA, 18000},
    {"Banshee", "'90s V10 Engine 8.0L", HashName("banshee"), BANSHEE, 12000},
    {"Buffalo", "2010s V8 Engine 6.2L", HashName("buffalo6"), BANSHEE, 13500},
    {"Dominator", "2010s V8 Engine 5.0L", HashName("dominator9"), BANSHEE, 14000},
    {"Jugular", "2010s Supercharged V8 5.0L", HashName("jugular"), BANSHEE, 15000},
    {"Granger", "2010s V8 Engine 5.3L", HashName("granger3600lx"), GRANGER, 8000},
    {"Sandking", "2010s V8 Diesel 6.7L", HashName("sandking_4dr"), GRANGER, 11500},
    {"Vamos", "'70s V8 Engine 5.7L", HashName("vamos"), STALLION, 5500},
    {"Stallion", "'60s V8 Engine 5.7L", HashName("stallion"), STALLION, 9000},
    {"Transgressor", "'60s V8 Engine 4.7L", HashName("transgressor"), TRANSGRESSOR, 6000},
    {"Devanity", "'50s V8 Engine 6.4L", HashName("devanity"), DEVANITY, 7500},
    {"Comet", "2020s Flat-6 Engine 3.0L", HashName("comet7"), BANSHEE, 19000},
    {"CometRetro", "'80s Flat-6 Engine 3.3L", HashName("cometretro"), BLISTA, 11000},
    {"Elegy", "'90s I6 Engine 2.6L", HashName("elegy"), SULTAN, 10500},
    {"FR36", "2000s V6 Engine 3.5L", HashName("fr36"), SULTAN, 9500},
    {"Grouse", "'90s I5 Engine 2.5L", HashName("grouse"), TRANSGRESSOR, 4500},
    {"Sultan", "'90s I4 Engine 2.0L", HashName("sultan"), SULTAN, 10000},
    {"Futo", "'80s I4 Engine 1.6L", HashName("futo"), BLISTA, 3500},
    {"Blista", "'80s I4 Engine 1.5L", HashName("blista2"), BLISTA, 4000},
    {"Neon", "2020s Dual Motor Electric", HashName("neon"), NEON, 20000},
};
constexpr int ENGINE_COUNT = sizeof(ENGINES) / sizeof(ENGINES[0]);

// Ids of our parts and their shop items. The part ids end up in saves, so never change these.
constexpr uint32_t OwnPart(int engine, int stage) { return ENGINES[engine].donor + HashName("ENGINE_SWAPS_PART") + stage; }
constexpr uint32_t OwnItem(int engine, int stage) { return ENGINES[engine].donor + HashName("ENGINE_SWAPS_ITEM") + stage; }

// The family each car comes with.
struct Car {
    uint32_t model;
    EngineFamily family;
};

constexpr Car CARS[] = {
    {HashName("akane"), SULTAN},
    {HashName("aleutian"), TEMPESTA},
    {HashName("allander"), GRANGER},
    {HashName("animus"), SULTAN},
    {HashName("arcturus"), TRANSGRESSOR},
    {HashName("asterope2"), TRANSGRESSOR},
    {HashName("astron"), BANSHEE},
    {HashName("baller2"), SULTAN},
    {HashName("baller8"), TEMPESTA},
    {HashName("bandito"), GRANGER},
    {HashName("banshee"), BANSHEE},
    {HashName("bfinjection4"), GRANGER},
    {HashName("bison"), GRANGER},
    {HashName("bison1800"), GRANGER},
    {HashName("bison3800"), GRANGER},
    {HashName("bison4"), BLISTA},
    {HashName("bison900"), BLISTA},
    {HashName("blista2"), BLISTA},
    {HashName("bobcatxl"), BLISTA},
    {HashName("bogan"), SULTAN},
    {HashName("buccaneer"), STALLION},
    {HashName("buffalo"), BANSHEE},
    {HashName("buffalo6"), BANSHEE},
    {HashName("burrito"), STALLION},
    {HashName("caracara4x4"), GRANGER},
    {HashName("carbonizzare"), TEMPESTA},
    {HashName("cavalcade3"), TEMPESTA},
    {HashName("chavosxs"), TRANSGRESSOR},
    {HashName("cheetah2"), BLISTA},
    {HashName("chino"), DEVANITY},
    {HashName("comet7"), BANSHEE},
    {HashName("cometretro"), BLISTA},
    {HashName("contender"), GRANGER},
    {HashName("coquette"), BANSHEE},
    {HashName("coquette2"), STALLION},
    {HashName("coquette4"), TEMPESTA},
    {HashName("crawler"), BLISTA},
    {HashName("cypher"), BANSHEE},
    {HashName("declasse500"), STALLION},
    {HashName("devanity"), DEVANITY},
    {HashName("deviant"), STALLION},
    {HashName("dominator"), BANSHEE},
    {HashName("dominator7"), BANSHEE},
    {HashName("dominator9"), BANSHEE},
    {HashName("dominatorbuggy"), STALLION},
    {HashName("dominatorclassic"), STALLION},
    {HashName("dorado"), GRANGER},
    {HashName("drafter"), SULTAN},
    {HashName("dubsta"), GRANGER},
    {HashName("elegy"), SULTAN},
    {HashName("emerus"), TEMPESTA},
    {HashName("emperor"), DEVANITY},
    {HashName("feroci"), SULTAN},
    {HashName("fr36"), SULTAN},
    {HashName("furia"), TEMPESTA},
    {HashName("futo"), BLISTA},
    {HashName("ganado"), BLISTA},
    {HashName("gauntlet4"), BANSHEE},
    {HashName("gauntlet5"), STALLION},
    {HashName("granger"), GRANGER},
    {HashName("granger3600lx"), GRANGER},
    {HashName("gresleyxt"), STALLION},
    {HashName("greta"), SULTAN},
    {HashName("grouse"), TRANSGRESSOR},
    {HashName("growler"), BANSHEE},
    {HashName("hellion"), BLISTA},
    {HashName("hermes"), STALLION},
    {HashName("hustler"), STALLION},
    {HashName("impaler5"), STALLION},
    {HashName("impaler6"), DEVANITY},
    {HashName("infernus2"), BLISTA},
    {HashName("intruder"), SULTAN},
    {HashName("italirsx"), TEMPESTA},
    {HashName("jubilee"), TEMPESTA},
    {HashName("jugular"), BANSHEE},
    {HashName("kamacho"), GRANGER},
    {HashName("landstalker2"), GRANGER},
    {HashName("lasso"), BLISTA},
    {HashName("lowline"), SULTAN},
    {HashName("mambagt"), BLISTA},
    {HashName("manana"), DEVANITY},
    {HashName("marshall"), GRANGER},
    {HashName("meritlx"), TRANSGRESSOR},
    {HashName("mesa"), GRANGER},
    {HashName("minivan"), DEVANITY},
    {HashName("montagne"), GRANGER},
    {HashName("montagnepu"), GRANGER},
    {HashName("montagnexl"), GRANGER},
    {HashName("neon"), NEON},
    {HashName("outlaw"), GRANGER},
    {HashName("paragon"), TEMPESTA},
    {HashName("parkland"), STALLION},
    {HashName("penumbra"), SULTAN},
    {HashName("penumbraff"), SULTAN},
    {HashName("phoenix"), STALLION},
    {HashName("picador"), STALLION},
    {HashName("pmp700"), TRANSGRESSOR},
    {HashName("primo"), BLISTA},
    {HashName("raiden"), NEON},
    {HashName("rancher"), BLISTA},
    {HashName("rebel"), BLISTA},
    {HashName("reblagts"), SULTAN},
    {HashName("reclaimer"), GRANGER},
    {HashName("reclaimerclassic"), BLISTA},
    {HashName("riata"), GRANGER},
    {HashName("riataclassic"), BLISTA},
    {HashName("ruiner"), STALLION},
    {HashName("rumpo"), DEVANITY},
    {HashName("sandking_4dr"), GRANGER},
    {HashName("sandkingxt"), GRANGER},
    {HashName("schafter3"), BANSHEE},
    {HashName("schafters"), BANSHEE},
    {HashName("schutzen"), TEMPESTA},
    {HashName("sentinelclassic2"), BLISTA},
    {HashName("shifter"), DEVANITY},
    {HashName("shuttle"), DEVANITY},
    {HashName("slamvan"), STALLION},
    {HashName("speedo"), DEVANITY},
    {HashName("stallion"), STALLION},
    {HashName("stanier"), DEVANITY},
    {HashName("stanier55"), DEVANITY},
    {HashName("stanierg2"), STALLION},
    {HashName("sugoi"), SULTAN},
    {HashName("sultan"), SULTAN},
    {HashName("sungrazer"), DEVANITY},
    {HashName("tailgater2"), SULTAN},
    {HashName("tempesta"), TEMPESTA},
    {HashName("thrax"), TEMPESTA},
    {HashName("toros"), TEMPESTA},
    {HashName("transgressor"), TRANSGRESSOR},
    {HashName("tulip"), STALLION},
    {HashName("tulip2"), STALLION},
    {HashName("vamos"), STALLION},
    {HashName("vectre"), SULTAN},
    {HashName("vigero3"), BANSHEE},
    {HashName("vitello"), TEMPESTA},
    {HashName("vivanite"), DEVANITY},
    {HashName("vstr"), SULTAN},
    {HashName("walton"), BLISTA},
    {HashName("willard"), STALLION},
    {HashName("windsor2"), TEMPESTA},
    {HashName("woodland"), BLISTA},
    {HashName("wymankitcar"), STALLION},
    {HashName("xls"), GRANGER},
    {HashName("yosemite"), STALLION},
    {HashName("yosemite1500"), GRANGER},
    {HashName("youga2"), STALLION},
    {HashName("yougaxl"), STALLION},
    {HashName("zion2"), BANSHEE},
    {HashName("zorrusso"), TEMPESTA},
};
