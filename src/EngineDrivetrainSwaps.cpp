// Engine n' Drivetrain Swaps, a ViceHook plugin for GTA VI build 1.0.2.1.
//
// Workshops only sell a car the four stages of its own engine, and the stage is all the game reads from those parts. We
// add an Engine Swap page with our own engines, sold at stage 1. The car also gets the power, gears and sound of the car
// the engine comes from, and Full Engine upgrades the new engine from then on.
//
// The Drive Type page below it changes which wheels get the power.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <intrin.h>
#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "main.h"
#include "EngineTable.h"
#include "DriveTypes.h"
#include "minhook/include/MinHook.h"

#define MOD_VERSION "1.0.0"

namespace {

constexpr uint32_t ENGINE_SLOT = 0x1324C9DA;
constexpr uint32_t STAGE_TAG = 0x38BBA913;
constexpr uint32_t ENGINE_TABLE = 0x88D3A1A3;
constexpr uint32_t GEARBOX_TABLE = 0x6FDD2F18;
constexpr uint32_t DRIVE_TABLE = 0xEDF48412;
constexpr int SOUND_GROUPS = 20;
constexpr uint32_t CAR_SOUND_COMMANDS = 0xF0A244EF;

// Workshop pages. A page shows every part in a slot, or only the ones that are also in a group.
constexpr uint32_t FULL_ENGINE_PAGE = 0x4F831ED0;
constexpr uint32_t PAGE_OF_PARTS = 0xF797A3D8;
constexpr uint32_t DOLLARS = 0x7C407083;
// The workshop only lets the player rev the engine on pages it knows. This is one of them, and no menu uses it.
constexpr uint32_t SWAP_PAGE = 0x3FB2FE21;
constexpr uint32_t SWAP_PAGE_TEXT = HashName("ENGINE_SWAPS_PAGE_TEXT");
// The game has a title for this one and its workshop script knows it, but it isn't in any menu.
constexpr uint32_t DRIVE_PAGE = 0x726CF09E;
constexpr uint32_t DRIVE_PAGE_TEXT = HashName("ENGINE_SWAPS_DRIVE_PAGE_TEXT");
constexpr uint32_t DRIVES_GROUP = HashName("ENGINE_SWAPS_DRIVES");
constexpr uint32_t SWAPS_GROUP = HashName("ENGINE_SWAPS_GROUP");
constexpr uint32_t UPGRADES_GROUP = HashName("ENGINE_SWAPS_UPGRADES");

// Offsets into game_scarlett_master.exe.
constexpr uint32_t GAME_BUILD = 1794606036; // PE timestamp of 1.0.2.1
constexpr uintptr_t RVA_ADD_PART = 0xA79280;
constexpr uintptr_t RVA_PARTS_IN_SLOT = 0x3817190;
constexpr uintptr_t RVA_PARTS_IN_SLOT_BY_SHOP = 0x3817A10;
constexpr uintptr_t RVA_PARTS_IN_SLOT_RETURN = 0x4AB067A;
constexpr uintptr_t RVA_PARTS_IN_SLOT_BY_SHOP_RETURN = 0x4AB08DE;
constexpr uintptr_t RVA_PART_TAGS = 0x4AAAB00;
constexpr uintptr_t RVA_PARTS_IN_GROUP = 0x4AAF800;
constexpr uintptr_t RVA_SHOP_PAGES = 0xABB8E50;
constexpr uintptr_t RVA_COST_DATABASE = 0xABB9AA8;
constexpr uintptr_t RVA_ITEM_DATABASE = 0xABB75A0;
constexpr uintptr_t RVA_STOCK_DATABASE = 0xABB81F8;
constexpr uintptr_t RVA_UNLOCK_ITEMS = 0x1DF7560;
constexpr uintptr_t RVA_APPLY_PARTS = 0x3D3B740;
constexpr uintptr_t RVA_CAR_SOUND_UPDATE = 0x3D19DF0;
constexpr uintptr_t RVA_PICK_CAR_SOUND = 0xDEF480;
constexpr uintptr_t RVA_REMOVE_CAR_SOUND = 0x98EC90;
constexpr uintptr_t RVA_ENABLE_SOUND_GROUP = 0x835AA0;
constexpr uintptr_t RVA_OPEN_SOUND_COMMANDS = 0x4E52AA0;
constexpr uintptr_t RVA_CLOSE_SOUND_COMMANDS = 0x4E529A0;
constexpr uintptr_t RVA_FITTED_PARTS = 0x4E68150;
constexpr uintptr_t RVA_MODEL_INDEX = 0x380F180;
constexpr uintptr_t RVA_MODEL_TABLES = 0x5289D30;
constexpr uintptr_t RVA_GAME_ALLOC = 0x4D9C140;
constexpr uintptr_t RVA_GAME_FREE = 0x4D9C130;
constexpr uintptr_t RVA_PART_CATALOGUE = 0xAB83EB8;
constexpr uintptr_t RVA_CATALOGUE_BASE = 0xAB83EC0;

template <typename T>
struct GameArray {
    uint32_t capacity;
    uint32_t count;
    T* items;
};

struct PartDefinition {
    void* methods;
    uint32_t id;
    uint32_t slot;
    uint32_t item;
    uint8_t unknown14[0x34];
};

struct Part {
    uint8_t unknown0[0x1A];
    bool isNew; // its tags still have to be looked up
    uint8_t unknown1B[5];
    uint32_t id;
};

struct PartCatalogue {
    uint8_t unknown[0x14];
    uint32_t count;
    uint32_t* offsets; // sorted by part id
};

struct ItemText {
    uint32_t type;
    uint32_t* labels;
    uint16_t count;
};

struct ShopItem {
    uint32_t id;
    uint8_t unknown4[0xC];
    ItemText* texts;
    uint16_t textCount;
    uint8_t unknown1A[0x16];
};

struct ItemDatabase {
    uint8_t unknown[0x110];
    ShopItem* items; // sorted by id
    uint16_t count;
};

struct Money {
    uint32_t currency;
    int amount;
};

struct Cost {
    uint8_t unknown0[0x10];
    Money* prices;
    uint16_t priceCount;
    uint8_t unknown1A[0x16];
};

struct ItemCosts {
    uint32_t id;
    uint8_t unknown4[0x14];
    Cost* costs;
    uint16_t costCount;
};

struct CostDatabase {
    uint8_t unknown[0x30];
    ItemCosts* items; // sorted by id
    uint16_t count;
};

// Each database has a few tables with one row per item, sorted by the item id each row starts with.
struct ShopTable {
    uintptr_t database;
    size_t offset;
    size_t rowSize;
};
constexpr ShopTable SHOP_TABLES[] = {
    {RVA_ITEM_DATABASE, 0x58, 0x68}, {RVA_ITEM_DATABASE, 0x110, 0x30}, {RVA_COST_DATABASE, 0x18, 0x40},
    {RVA_COST_DATABASE, 0x30, 0x28}, {RVA_COST_DATABASE, 0x90, 0x20},
};
constexpr const ShopTable& KINDS = SHOP_TABLES[0];
constexpr const ShopTable& NAMES = SHOP_TABLES[1];
constexpr const ShopTable& BUNDLES = SHOP_TABLES[2];

struct TableRows {
    uint32_t* data;
    uint16_t count;
    uint16_t capacity;
};

struct ItemKind {
    uint32_t id;
    uint8_t unknown4[4];
    void* category;
    uint32_t sameId;
    uint32_t categoryId;
    uint8_t unknown18[0x50];
};

// What you get when you buy an item.
struct ItemContent {
    uint32_t item;
    uint8_t unknown4[0x2C];
};

struct ItemBundle {
    uint32_t id;
    uint8_t unknown4[0x1C];
    ItemContent* contents;
    uint16_t contentCount;
    uint8_t unknown2A[0x16];
};

struct Stock {
    uint32_t shop;
    uint8_t unknown4[0x2C];
    TableRows items;
    uint8_t unknown40[0x30];
};
constexpr size_t STOCK_ROW_SIZE = 0x18;

struct StockDatabase {
    uint8_t unknown[0x18];
    Stock* stocks;
    uint16_t count;
};

// An entry that isn't a part, like "Stock Engine".
struct ShopPageItem {
    uint32_t item;
    uint32_t unknown4[5];
};

struct ShopPage {
    uint32_t id; // also the label of its title
    uint32_t type;
    uint32_t flags;
    uint32_t text; // the label below the title, or the slot of a page that shows a group
    uint8_t unknown10[8];
    ShopPage** pages;
    uint16_t pageCount;
    uint16_t pageCapacity;
    ShopPageItem* items;
    uint16_t itemCount;
    uint16_t itemCapacity;
};

struct ShopLayout {
    uint32_t id;
    ShopPage** pages;
    uint16_t pageCount;
    uint8_t unknown12[0x16];
};

struct ShopPages {
    uint8_t unknown[0x10];
    ShopLayout* layouts;
    uint16_t count;
};

struct PartGroup {
    const uint32_t* parts;
    uint32_t count;
    uint32_t partSize;
};

struct FittedParts {
    uint8_t unknown[0x304];
    uint32_t count;
    Part** items;
    uint8_t unknown310[0x40];
    uint32_t model;
};

struct GameCar {
    uint8_t unknown[0x9C];
    uint32_t id;
};

// One table of a car's handling: engine, gearbox, brakes and so on.
struct Table {
    virtual void Unknown0() = 0;
    virtual void Unknown1() = 0;
    virtual uint32_t Kind() = 0;
    virtual Table* Clone() = 0;
};

struct EngineTable : Table {
    uint8_t unknown8[0x24];
    float riseRate; // how fast the revs may climb and drop, in rpm per second. 0 is no limit.
    uint8_t unknown30[4];
    float fallRate;
};

struct Differential {
    float values[3];
};

struct DriveTable : Table {
    uint8_t unknown8[0x58];
    float front;     // 0 to 1
    float frontAxle; // twice that
    float rearAxle;  // twice what is left
    uint8_t unknown6C[4];
    Differential frontDifferential;
    uint8_t unknown7C[0xC];
    Differential rearDifferential;
};

struct ModelTables {
    uint8_t unknown0[8];
    uint32_t model;
    uint8_t unknownC[8];
    uint32_t count;
    Table** items;
};

struct CarTables {
    uint8_t unknown0[8];
    uintptr_t car;
    uint8_t unknown10[0x14];
    uint32_t count;
    Table** items;
    uint8_t unknown30[0x28];
    ModelTables* model;
    bool ownCopies;
};

struct CarSound {
    uint8_t unknown0[0xB0];
    uintptr_t car;
    uint8_t unknownB8[0xF8];
    uint8_t groups[0x128];
    uint32_t activeGroups;
    uint8_t unknown2DC[0x350];
    uint32_t forcedName;
};

struct CarSoundSlot {
    uint8_t unknown0[8];
    uintptr_t car;
    uint8_t unknown10[0x18];
    CarSound* sound;
};

using AddPartFn = Part* (*)(PartDefinition* definition);
using UnlockItemsFn = uintptr_t (*)(uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t d);
using PartsInSlotFn = void* (*)(uint32_t car, uint32_t slot, GameArray<uint32_t>* out);
using PartsInSlotByShopFn = void* (*)(uint32_t car, uint32_t slot, void* shops, GameArray<Part*>* out);
using PartsInGroupFn = void* (*)(PartGroup* out, uint32_t group);
using PartTagsFn = bool (*)(uint32_t tag, uint32_t part, void* out);
using ApplyPartsFn = uintptr_t (*)(CarTables* tables, void* effects, uintptr_t c, uintptr_t d);
using CarSoundUpdateFn = uintptr_t (*)(CarSoundSlot* slot, uintptr_t b, uintptr_t c, uintptr_t d);
using PickCarSoundFn = uintptr_t (*)(CarSound* sound, uint32_t defaultName);

HMODULE g_module = nullptr;
uint8_t* g_game = nullptr;
size_t g_gameSize = 0;
bool g_ready = false;
bool g_sold[ENGINE_COUNT];
int g_price[ENGINE_COUNT];
bool g_driveSold[DRIVE_TYPE_COUNT];
int g_drivePrice[DRIVE_TYPE_COUNT];
std::vector<int> g_vhHookIds;
std::vector<void*> g_mhHookTargets;
bool g_mhInitialized = false;
std::atomic<uint32_t> g_callsInFlight{0};
std::once_flag g_startOnce;

struct DetourGuard {
    bool tracked;
    DetourGuard() noexcept : tracked(g_mhInitialized) {
        if (tracked) g_callsInFlight.fetch_add(1, std::memory_order_acq_rel);
    }
    ~DetourGuard() noexcept {
        if (tracked) g_callsInFlight.fetch_sub(1, std::memory_order_acq_rel);
    }
};
AddPartFn g_origAddPart = nullptr;
UnlockItemsFn g_origUnlockItems = nullptr;
PartsInSlotFn g_origPartsInSlot = nullptr;
PartsInSlotByShopFn g_origPartsInSlotByShop = nullptr;
PartsInGroupFn g_origPartsInGroup = nullptr;
PartTagsFn g_origPartTags = nullptr;
ApplyPartsFn g_origApplyParts = nullptr;
CarSoundUpdateFn g_origCarSoundUpdate = nullptr;
PickCarSoundFn g_origPickCarSound = nullptr;

struct PartList {
    uint32_t parts[128];
    uint32_t count;

    void Add(uint32_t part) {
        if (count < 128) parts[count++] = part;
    }
};

// What the two engine pages offer the last car a workshop asked about, and everything it could buy on them.
PartList g_upgrades, g_swaps, g_stock;
bool g_onSwapPage = false;
uint64_t g_listedAt = 0;
std::atomic<int> g_shopFamily{-1};

struct PagePatch {
    ShopPage* performance;
    ShopPage** pages;
    uint16_t pageCount;
    ShopPage* upgrades;
};
std::vector<PagePatch> g_pagePatches;

struct ItemLook {
    uint32_t item;
    uint32_t name;
    int price;
};
std::vector<ItemLook> g_usualLooks;

struct SwappedCar {
    uintptr_t car;
    uint32_t id;
    uint32_t donor; // 0 when the car just got its own kind back
    bool restartSound;
};
std::vector<SwappedCar> g_swapped;
std::atomic<size_t> g_swappedCount{0};
std::atomic<uint32_t> g_pendingRestarts{0};
SRWLOCK g_swappedLock = SRWLOCK_INIT;

std::string PathNextToPlugin(const char* extension) {
    char path[MAX_PATH] = {};
    GetModuleFileNameA(g_module, path, MAX_PATH);
    std::string result(path);
    result.replace(result.find_last_of('.'), std::string::npos, extension);
    return result;
}

void LogLine(const char* mode, const char* fmt, ...) {
    FILE* f = nullptr;
    if (fopen_s(&f, PathNextToPlugin(".log").c_str(), mode) != 0 || !f) return;
    va_list args;
    va_start(args, fmt);
    vfprintf(f, fmt, args);
    va_end(args);
    fputc('\n', f);
    fclose(f);
}

template <typename T>
T GameFunction(uintptr_t rva) {
    return reinterpret_cast<T>(g_game + rva);
}

// The game keeps flags in the low bits of its car pointers.
uintptr_t CarAddress(uintptr_t pointer) { return pointer & ~(uintptr_t)15; }

// ---- What engine a car has ----

const std::unordered_map<uint32_t, int>& ModelFamilyMap() {
    static const auto map = [] {
        std::unordered_map<uint32_t, int> m;
        m.reserve(sizeof(CARS) / sizeof(CARS[0]) * 2);
        for (const Car& car : CARS) m[car.model] = car.family;
        return m;
    }();
    return map;
}

struct PartInfo {
    int engine;
    int family;
};

const std::unordered_map<uint32_t, PartInfo>& PartInfoMap() {
    static const auto map = [] {
        std::unordered_map<uint32_t, PartInfo> m;
        m.reserve(256);
        for (int family = 0; family < FAMILY_COUNT; family++) {
            for (uint32_t stage : FAMILIES[family].stages) m[stage] = {-1, family};
        }
        for (int engine = 0; engine < ENGINE_COUNT; engine++) {
            for (int stage = 0; stage < 4; stage++) m[OwnPart(engine, stage)] = {engine, -1};
        }
        return m;
    }();
    return map;
}

int FamilyOfPart(uint32_t part) {
    const auto& map = PartInfoMap();
    auto it = map.find(part);
    return it == map.end() ? -1 : it->second.family;
}

int FamilyOfModel(uint32_t model) {
    const auto& map = ModelFamilyMap();
    auto it = map.find(model);
    return it == map.end() ? -1 : it->second;
}

int OwnEngine(uint32_t part) {
    const auto& map = PartInfoMap();
    auto it = map.find(part);
    return it == map.end() ? -1 : it->second.engine;
}

int EngineFrom(uint32_t donor) {
    for (int engine = 0; engine < ENGINE_COUNT; engine++) {
        if (ENGINES[engine].donor == donor) return engine;
    }
    return -1;
}

// Which of our engines a part stands for in a car of this family, or -1 when it's a stage of the car's own engine.
int EngineOfPart(uint32_t part, int family) {
    int engine = OwnEngine(part);
    if (engine >= 0) return engine;
    // My first builds used a stage of another family as the swap. My save still has those.
    int other = FamilyOfPart(part);
    return other < 0 || other == family ? -1 : EngineFrom(FAMILIES[other].donor);
}

uint32_t PartOfStage(uint32_t part, int stage) {
    int engine = OwnEngine(part);
    return engine >= 0 ? OwnPart(engine, stage) : FAMILIES[FamilyOfPart(part)].stages[stage];
}

const FittedParts* PartsOf(uint32_t car) { return GameFunction<const FittedParts* (*)(uint32_t)>(RVA_FITTED_PARTS)(car); }

// The engine part a car has, or 0 when it runs as it left the factory.
uint32_t FittedEngine(const FittedParts* parts) {
    if (!parts || !parts->items) return 0;
    const auto& map = PartInfoMap();
    for (uint32_t i = 0; i < parts->count; i++) {
        uint32_t id = parts->items[i] ? parts->items[i]->id : 0;
        if (id && map.find(id) != map.end()) return id;
    }
    return 0;
}

// The car whose engine this one should run on, or 0 when it has its own.
uint32_t FindDonor(uint32_t car, uint32_t model) {
    int family = FamilyOfModel(model);
    int engine = family < 0 ? -1 : EngineOfPart(FittedEngine(PartsOf(car)), family);
    return engine < 0 ? 0 : ENGINES[engine].donor;
}

// ---- Which wheels drive a car ----

int DriveOfPart(uint32_t part) {
    uint32_t type = part - DrivePart(0);
    return type < DRIVE_TYPE_COUNT ? (int)type : -1;
}

// The drive type a car was given in a workshop, or -1.
int FittedDrive(const FittedParts* parts) {
    if (!parts || !parts->items) return -1;
    for (uint32_t i = 0; i < parts->count; i++) {
        int type = parts->items[i] ? DriveOfPart(parts->items[i]->id) : -1;
        if (type >= 0) return type;
    }
    return -1;
}

// ---- Our parts ----

void AddCopy(const PartDefinition& original, uint32_t part, uint32_t item) {
    // Never freed, the game keeps using it even after the plugin is reloaded.
    auto* own = new PartDefinition(original);
    own->id = part;
    own->item = item;
    if (Part* added = g_origAddPart(own)) added->isNew = true;
}

// The game adds its parts one by one while it loads, before it creates the cars in a save. Ours go in right after the part
// they're copied from. Saves only keep part ids, and the game skips the ones it doesn't know.
Part* AddPartHook(PartDefinition* definition) {
    DetourGuard guard;
    Part* part = g_origAddPart(definition);
    if (definition->id == GAME_DRIVE_PART) {
        for (int type = 0; type < DRIVE_TYPE_COUNT; type++) AddCopy(*definition, DrivePart(type), DriveItem(type));
    }
    int family = FamilyOfPart(definition->id);
    if (family < 0) return part;
    const uint32_t* stages = FAMILIES[family].stages;
    int stage = (int)(std::find(stages, stages + 4, definition->id) - stages);
    for (int engine = 0; engine < ENGINE_COUNT; engine++) {
        if (ENGINES[engine].family != family) continue;
        AddCopy(*definition, OwnPart(engine, stage), OwnItem(engine, stage));
    }
    return part;
}

// ---- Power and gears ----

void CopyTable(CarTables* to, const ModelTables* from, uint32_t kind) {
    for (uint32_t i = 0; i < to->count; i++) {
        if (!to->items[i] || to->items[i]->Kind() != kind) continue;
        for (uint32_t j = 0; j < from->count; j++) {
            if (!from->items[j] || from->items[j]->Kind() != kind) continue;
            if (Table* copy = from->items[j]->Clone()) {
                to->items[i] = copy;
                to->ownCopies = true;
            }
            return;
        }
    }
}

const ModelTables* TablesOf(uint32_t model) {
    int index = GameFunction<int (*)(uint32_t)>(RVA_MODEL_INDEX)(model);
    return index > 0 ? GameFunction<const ModelTables* (*)(int)>(RVA_MODEL_TABLES)(index) : nullptr;
}

Table* FindTable(Table* const* items, uint32_t count, uint32_t kind) {
    for (uint32_t i = 0; i < count; i++) {
        if (items[i] && items[i]->Kind() == kind) return items[i];
    }
    return nullptr;
}

EngineTable* FindEngineTable(Table* const* items, uint32_t count) { return (EngineTable*)FindTable(items, count, ENGINE_TABLE); }

// Upgrades add a few percent of the car's original value. If the new engine has no limit (0), that turns into a tiny one
// and it takes forever to rev.
void KeepRevsFree(const ModelTables* from, CarTables* to) {
    const EngineTable* original = FindEngineTable(from->items, from->count);
    EngineTable* engine = FindEngineTable(to->items, to->count);
    if (!original || !engine || engine == FindEngineTable(to->model->items, to->model->count)) return; // shared by every car of its model
    if (original->riseRate == 0) engine->riseRate = 0;
    if (original->fallRate == 0) engine->fallRate = 0;
}

// The caller holds the lock.
void ForgetSwap(size_t i) {
    if (g_swapped[i].restartSound) g_pendingRestarts.fetch_sub(1, std::memory_order_acq_rel);
    g_swapped.erase(g_swapped.begin() + i);
    g_swappedCount = g_swapped.size();
}

void RememberSwap(uintptr_t car, uint32_t id, uint32_t donor) {
    AcquireSRWLockExclusive(&g_swappedLock);
    size_t i = 0;
    while (i < g_swapped.size() && g_swapped[i].car != car) i++;
    // The game reuses the memory of cars that are gone.
    if (i < g_swapped.size() && g_swapped[i].id != id) {
        ForgetSwap(i);
        i = g_swapped.size();
    }
    if (i == g_swapped.size()) {
        if (donor) {
            g_swapped.push_back({car, id, donor, true});
            g_pendingRestarts.fetch_add(1, std::memory_order_release);
        }
    } else if (g_swapped[i].donor != donor) {
        if (!g_swapped[i].restartSound) g_pendingRestarts.fetch_add(1, std::memory_order_release);
        g_swapped[i] = {car, id, donor, true};
    }
    g_swappedCount = g_swapped.size();
    ReleaseSRWLockExclusive(&g_swappedLock);
}

void ForgetGoneCars() {
    AcquireSRWLockShared(&g_swappedLock);
    std::vector<SwappedCar> swapped = g_swapped;
    ReleaseSRWLockShared(&g_swappedLock);
    // Don't hold the lock while asking the game. Its other threads may be waiting for it in our hooks.
    for (const SwappedCar& gone : swapped) {
        if (PartsOf(gone.id)) continue;
        AcquireSRWLockExclusive(&g_swappedLock);
        for (size_t i = 0; i < g_swapped.size(); i++) {
            if (g_swapped[i].car != gone.car || g_swapped[i].id != gone.id) continue;
            ForgetSwap(i);
            break;
        }
        ReleaseSRWLockExclusive(&g_swappedLock);
    }
}

// Taken from the game's own cars. An axle without power is all zeros.
constexpr Differential NO_POWER = {0.0f, 0.0f, 0.0f};
constexpr Differential FRONT_ONLY = {0.75f, 0.75f, 1.0f};
constexpr Differential REAR_ONLY = {0.36f, 0.36f, 1.0f};
constexpr Differential BOTH_AXLES = {0.7f, 0.7f, 1.0f};

void ChangeDrive(CarTables* tables, int type) {
    float front = DRIVE_TYPES[type].front;
    for (uint32_t i = 0; i < tables->count; i++) {
        if (!tables->items[i] || tables->items[i]->Kind() != DRIVE_TABLE) continue;
        auto* drive = (DriveTable*)tables->items[i]->Clone();
        if (!drive) return;
        drive->front = front;
        drive->frontAxle = 2 * front;
        drive->rearAxle = 2 * (1 - front);
        drive->frontDifferential = front == 0 ? NO_POWER : front == 1 ? FRONT_ONLY : BOTH_AXLES;
        drive->rearDifferential = front == 1 ? NO_POWER : front == 0 ? REAR_ONLY : BOTH_AXLES;
        tables->items[i] = drive;
        tables->ownCopies = true;
        return;
    }
}

// Runs when a car spawns and after every part change, right before the game applies the parts to the car's tables.
uintptr_t ApplyPartsHook(CarTables* tables, void* effects, uintptr_t c, uintptr_t d) {
    DetourGuard guard;
    uintptr_t car = CarAddress(tables->car);
    const ModelTables* model = nullptr;
    if (car && tables->model) {
        uint32_t id = ((GameCar*)car)->id;
        uint32_t donor = FindDonor(id, tables->model->model);
        model = donor ? TablesOf(donor) : nullptr;
        if (model) {
            CopyTable(tables, model, ENGINE_TABLE);
            CopyTable(tables, model, GEARBOX_TABLE);
        }
        RememberSwap(car, id, donor);
        int drive = FittedDrive(PartsOf(id));
        if (drive >= 0) ChangeDrive(tables, drive);
    }
    uintptr_t result = g_origApplyParts(tables, effects, c, d);
    if (model) KeepRevsFree(model, tables);
    return result;
}

// ---- Sound ----

uint32_t SoundOf(uintptr_t car) {
    uint32_t donor = 0;
    AcquireSRWLockShared(&g_swappedLock);
    for (const SwappedCar& swapped : g_swapped) {
        if (swapped.car == car) donor = swapped.donor;
    }
    ReleaseSRWLockShared(&g_swappedLock);
    return donor;
}

bool TakeSoundRestart(uintptr_t car) {
    bool restart = false;
    AcquireSRWLockExclusive(&g_swappedLock);
    for (size_t i = 0; i < g_swapped.size(); i++) {
        if (g_swapped[i].car != car) continue;
        restart = g_swapped[i].restartSound;
        if (restart) g_pendingRestarts.fetch_sub(1, std::memory_order_acq_rel);
        g_swapped[i].restartSound = false;
        if (!g_swapped[i].donor) g_swapped.erase(g_swapped.begin() + i);
        break;
    }
    g_swappedCount = g_swapped.size();
    ReleaseSRWLockExclusive(&g_swappedLock);
    return restart;
}

uintptr_t PickCarSoundHook(CarSound* sound, uint32_t defaultName) {
    DetourGuard guard;
    if (g_swappedCount) {
        if (uint32_t donor = SoundOf(sound->car)) sound->forcedName = donor;
    }
    return g_origPickCarSound(sound, defaultName);
}

// Sound commands are lost unless one of these is open, and the game only opens its own inside the update below. There are
// 16 engine sound slots. Lose the command that stops one and it's never freed, until every car in the game goes silent.
struct SoundCommands {
    alignas(16) uint8_t state[0x30];
    alignas(16) uint8_t commands[0x1000];
    SoundCommands() {
        GameFunction<void (*)(void*, uint32_t, void*, uint32_t)>(RVA_OPEN_SOUND_COMMANDS)(state, CAR_SOUND_COMMANDS, commands, sizeof(commands));
    }
    ~SoundCommands() { GameFunction<void (*)(void*)>(RVA_CLOSE_SOUND_COMMANDS)(state); }
};

// The game only picks a car's sound once. After a swap we remove the old one, and this update creates it again.
uintptr_t CarSoundUpdateHook(CarSoundSlot* slot, uintptr_t b, uintptr_t c, uintptr_t d) {
    DetourGuard guard;
    uint32_t groups = 0;
    if (g_pendingRestarts.load(std::memory_order_acquire) && TakeSoundRestart(CarAddress(slot->car)) && slot->sound) {
        groups = slot->sound->activeGroups;
        SoundCommands open;
        GameFunction<void (*)(CarSoundSlot*)>(RVA_REMOVE_CAR_SOUND)(slot);
    }
    uintptr_t result = g_origCarSoundUpdate(slot, b, c, d);
    // The game turns these on when a car gets close enough to hear. This one already was, so it would stay silent.
    if (groups && slot->sound) {
        SoundCommands open;
        for (int group = 0; group < SOUND_GROUPS; group++) {
            if (!(groups >> group & 1)) continue;
            GameFunction<void (*)(void*, int, bool)>(RVA_ENABLE_SOUND_GROUP)(slot->sound->groups, group, true);
        }
    }
    return result;
}

// ---- Workshop ----

Part* FindPart(uint32_t id) {
    auto* catalogue = *(PartCatalogue**)(g_game + RVA_PART_CATALOGUE);
    auto* base = *(uint8_t**)(g_game + RVA_CATALOGUE_BASE);
    if (!catalogue || !base) return nullptr;
    uint32_t low = 0, high = catalogue->count;
    while (low < high) {
        uint32_t middle = low + (high - low) / 2;
        uint32_t offset = catalogue->offsets[middle];
        if (!offset) return nullptr;
        Part* part = (Part*)(base + offset);
        if (part->id == id) return part;
        if (part->id < id) low = middle + 1;
        else high = middle;
    }
    return nullptr;
}

uint32_t PartId(uint32_t id) { return id; }
uint32_t PartId(const Part* part) { return part->id; }

template <typename T>
bool Contains(const GameArray<T>& parts, uint32_t id) {
    for (uint32_t i = 0; i < parts.count; i++) {
        if (PartId(parts.items[i]) == id) return true;
    }
    return false;
}

template <typename T>
void Push(GameArray<T>* parts, T part) {
    if (parts->count == parts->capacity) {
        // The caller frees this list, so a bigger one has to come from the game's allocator. If the items sit right after
        // the header, the list is on the caller's stack and must not be freed.
        uint32_t capacity = parts->count + ENGINE_COUNT * 4;
        auto* items = (T*)GameFunction<void* (*)(size_t, size_t)>(RVA_GAME_ALLOC)(alignof(T), capacity * sizeof(T));
        if (!items) return;
        std::copy(parts->items, parts->items + parts->count, items);
        if ((void*)parts->items != parts + 1) GameFunction<void (*)(void*)>(RVA_GAME_FREE)(parts->items);
        parts->items = items;
        parts->capacity = capacity;
    }
    parts->items[parts->count++] = part;
}

void Append(GameArray<uint32_t>* parts, uint32_t id) { Push(parts, id); }

void Append(GameArray<Part*>* parts, uint32_t id) {
    if (Part* part = FindPart(id)) Push(parts, part);
}

uint32_t NameLabel(int engine) { return HashName("ENGINE_SWAPS") + engine; }
uint32_t DriveLabel(int type) { return HashName("ENGINE_SWAPS_DRIVE") + type; }

template <typename Row, typename Database>
Row* FindRow(uintptr_t rva, uint32_t id) {
    auto* database = *(Database**)(g_game + rva);
    if (!database || !database->items) return nullptr;
    Row* end = database->items + database->count;
    Row* row = std::lower_bound(database->items, end, id, [](const Row& a, uint32_t b) { return a.id < b; });
    return row != end && row->id == id ? row : nullptr;
}

TableRows* RowsOf(const ShopTable& table) {
    auto* database = *(uint8_t**)(g_game + table.database);
    auto* rows = database ? (TableRows*)(database + table.offset) : nullptr;
    return rows && rows->data ? rows : nullptr;
}

uint32_t* FindIn(const TableRows& rows, size_t rowSize, uint32_t id) {
    size_t length = rowSize / sizeof(uint32_t);
    size_t low = 0, high = rows.count;
    while (low < high) {
        size_t middle = (low + high) / 2;
        uint32_t* row = rows.data + middle * length;
        if (*row == id) return row;
        if (*row < id) low = middle + 1;
        else high = middle;
    }
    return nullptr;
}

// One of our items and the game item it's copied from.
struct OwnShopItem {
    uint32_t item, part;
    uint32_t originalItem, originalPart;
};

std::vector<OwnShopItem> OwnShopItems() {
    std::vector<OwnShopItem> all;
    for (int engine = 0; engine < ENGINE_COUNT; engine++) {
        const Family& family = FAMILIES[ENGINES[engine].family];
        for (int stage = 0; stage < 4; stage++) all.push_back({OwnItem(engine, stage), OwnPart(engine, stage), family.items[stage], family.stages[stage]});
    }
    for (int type = 0; type < DRIVE_TYPE_COUNT; type++) all.push_back({DriveItem(type), DrivePart(type), GAME_DRIVE_ITEM, GAME_DRIVE_PART});
    all.push_back({STOCK_DRIVE, 0, STOCK_TRANSMISSION, 0});
    return all;
}

// Gives each of our items a copy of the row its original has.
void AddRows(TableRows* rows, size_t rowSize, bool nameless = false) {
    if (!rows->data || FindIn(*rows, rowSize, OwnItem(0, 0))) return;
    size_t length = rowSize / sizeof(uint32_t);
    std::map<uint32_t, std::vector<uint32_t>> added;
    for (OwnShopItem own : OwnShopItems()) {
        uint32_t* original = FindIn(*rows, rowSize, own.originalItem);
        if (!original && own.originalItem == GAME_DRIVE_ITEM && nameless) {
            // This one has no name in the game, so there's no row to copy. Use an engine's.
            own.originalItem = FAMILIES[0].items[0];
            original = FindIn(*rows, rowSize, own.originalItem);
        }
        if (!original) continue;
        std::vector<uint32_t> row(original, original + length);
        std::replace(row.begin(), row.end(), own.originalItem, own.item);
        std::replace(row.begin(), row.end(), own.originalPart, own.part);
        added[row[0]] = row;
    }
    if (added.empty()) return;

    size_t count = rows->count + added.size();
    auto* data = new uint32_t[count * length];
    uint32_t* end = data;
    auto next = added.begin();
    for (size_t i = 0; i <= rows->count; i++) {
        const uint32_t* row = rows->data + i * length;
        for (; next != added.end() && (i == rows->count || next->first < *row); next++) end = std::copy(next->second.begin(), next->second.end(), end);
        if (i < rows->count) end = std::copy(row, row + length, end);
    }
    rows->data = data;
    rows->count = rows->capacity = (uint16_t)count;
}

template <typename T>
T* CopyArray(const T* items, size_t count) {
    return std::copy(items, items + count, new T[count]) - count;
}

// Changes what an item is called and costs, and returns what it was.
ItemLook DressItem(const ItemLook& look) {
    ItemLook usual = look;
    if (auto* item = FindRow<ShopItem, ItemDatabase>(RVA_ITEM_DATABASE, look.item)) {
        for (uint16_t i = 0; i < item->textCount; i++) {
            if (!item->texts[i].count) continue;
            usual.name = item->texts[i].labels[0];
            item->texts[i].labels[0] = look.name;
        }
    }
    if (auto* item = FindRow<ItemCosts, CostDatabase>(RVA_COST_DATABASE, look.item)) {
        for (uint16_t i = 0; i < item->costCount; i++) {
            Cost& cost = item->costs[i];
            if (!cost.priceCount || cost.prices[0].currency != DOLLARS) continue;
            usual.price = cost.prices[0].amount;
            cost.prices[0].amount = look.price;
        }
    }
    return usual;
}

// The shop needs an item for each of our parts. They start as copies of the game's, then get their own name and price.
void AddItems() {
    if (FindRow<ShopItem, ItemDatabase>(RVA_ITEM_DATABASE, OwnItem(0, 0))) return;
    for (const ShopTable& table : SHOP_TABLES) {
        if (TableRows* rows = RowsOf(table)) AddRows(rows, table.rowSize, &table == &NAMES);
    }
    if (auto* database = *(StockDatabase**)(g_game + RVA_STOCK_DATABASE)) {
        for (uint16_t i = 0; i < database->count; i++) AddRows(&database->stocks[i].items, STOCK_ROW_SIZE);
    }
    const TableRows* bundles = RowsOf(BUNDLES);
    for (const OwnShopItem& own : OwnShopItems()) {
        if (auto* item = FindRow<ShopItem, ItemDatabase>(RVA_ITEM_DATABASE, own.item)) {
            item->texts = CopyArray(item->texts, item->textCount);
            for (uint16_t i = 0; i < item->textCount; i++) item->texts[i].labels = CopyArray(item->texts[i].labels, item->texts[i].count);
        }
        if (auto* item = FindRow<ItemCosts, CostDatabase>(RVA_COST_DATABASE, own.item)) {
            item->costs = CopyArray(item->costs, item->costCount);
            for (uint16_t i = 0; i < item->costCount; i++) item->costs[i].prices = CopyArray(item->costs[i].prices, item->costs[i].priceCount);
        }
        if (auto* bundle = bundles ? (ItemBundle*)FindIn(*bundles, BUNDLES.rowSize, own.item) : nullptr) {
            bundle->contents = CopyArray(bundle->contents, bundle->contentCount);
            for (uint16_t i = 0; i < bundle->contentCount; i++) {
                if (bundle->contents[i].item == own.originalItem) bundle->contents[i].item = own.item;
            }
        }
    }
    const TableRows* kinds = RowsOf(KINDS);
    auto* turbo = kinds ? (ItemKind*)FindIn(*kinds, KINDS.rowSize, TURBO_ITEM) : nullptr;
    for (int type = 0; type < DRIVE_TYPE_COUNT; type++) {
        auto* kind = kinds ? (ItemKind*)FindIn(*kinds, KINDS.rowSize, DriveItem(type)) : nullptr;
        if (kind && turbo) {
            kind->category = turbo->category;
            kind->categoryId = turbo->categoryId;
        }
        // These are only on one page, so the name and price never change.
        DressItem({DriveItem(type), DriveLabel(type), g_drivePrice[type]});
    }
    DressItem({STOCK_DRIVE, STOCK_DRIVE, 0});
}

// The game unlocks its shop items once, while loading. Anything added later is never sold.
uintptr_t UnlockItemsHook(uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t d) {
    DetourGuard guard;
    AddItems();
    return g_origUnlockItems(a, b, c, d);
}

uint32_t ItemOfPart(uint32_t part) {
    int engine = OwnEngine(part);
    if (engine >= 0) return OwnItem(engine, part - OwnPart(engine, 0));
    const Family& family = FAMILIES[FamilyOfPart(part)];
    return family.items[std::find(family.stages, family.stages + 4, part) - family.stages];
}

// Both pages sell the same parts. One calls them "Engine Upgrade Stage 1", the other "'60s V8 Engine 5.7L".
void DressItems(bool forSwapPage) {
    for (const ItemLook& usual : g_usualLooks) DressItem(usual);
    g_usualLooks.clear();
    if (!forSwapPage) return;
    for (uint32_t i = 0; i < g_swaps.count; i++) {
        uint32_t part = g_swaps.parts[i];
        int engine = EngineOfPart(part, g_shopFamily);
        if (engine >= 0) g_usualLooks.push_back(DressItem({ItemOfPart(part), NameLabel(engine), g_price[engine]}));
    }
}

template <typename T>
void AddEngines(uint32_t car, GameArray<T>* parts) {
    int family = -1;
    g_upgrades.count = g_swaps.count = g_stock.count = 0;
    for (uint32_t i = 0; i < parts->count; i++) {
        uint32_t part = PartId(parts->items[i]);
        if (family < 0) family = FamilyOfPart(part);
        g_upgrades.Add(part);
        g_stock.Add(part);
    }
    if (family < 0) return; // motorcycles, and cars without engine upgrades
    g_shopFamily = family;

    const FittedParts* carParts = PartsOf(car);
    uint32_t fitted = FittedEngine(carParts);
    int swap = fitted ? EngineOfPart(fitted, family) : -1;
    if (fitted && swap < 0) g_swaps.Add(fitted);
    for (int engine = 0; engine < ENGINE_COUNT; engine++) {
        bool sold = g_sold[engine] && FindPart(OwnPart(engine, 0)) && (!carParts || carParts->model != ENGINES[engine].donor);
        if (engine == swap) g_swaps.Add(fitted);
        else if (sold) g_swaps.Add(OwnPart(engine, 0));
        if (sold) {
            for (int stage = 0; stage < 4; stage++) g_stock.Add(OwnPart(engine, stage));
        }
    }
    if (swap >= 0) {
        g_upgrades.count = 0;
        for (int stage = 0; stage < 4; stage++) {
            g_upgrades.Add(PartOfStage(fitted, stage));
            g_stock.Add(PartOfStage(fitted, stage));
        }
    }
    // A page only shows parts that are in both its group and this list. Same for the stock.
    for (uint32_t i = 0; i < g_stock.count; i++) {
        if (!Contains(*parts, g_stock.parts[i])) Append(parts, g_stock.parts[i]);
    }
}

template <typename T>
void AddDriveTypes(uint32_t car, GameArray<T>* parts) {
    // The game's own part does nothing and has no name.
    T* end = std::remove_if(parts->items, parts->items + parts->count, [](T part) { return PartId(part) == GAME_DRIVE_PART; });
    parts->count = (uint32_t)(end - parts->items);

    const FittedParts* carParts = PartsOf(car);
    if (!carParts || FamilyOfModel(carParts->model) < 0) return;
    const ModelTables* model = TablesOf(carParts->model);
    auto* factory = model ? (DriveTable*)FindTable(model->items, model->count, DRIVE_TABLE) : nullptr;
    if (!factory) return;
    int fitted = FittedDrive(carParts);
    for (int type = 0; type < DRIVE_TYPE_COUNT; type++) {
        bool sold = g_driveSold[type] && type != FactoryDrive(factory->front);
        if ((sold || type == fitted) && !Contains(*parts, DrivePart(type))) Append(parts, DrivePart(type));
    }
}

// Other game code uses these functions too, so we only change the answer when a script is asking. There may be another
// plugin's hook in between, so check a few callers up.
bool CalledFrom(uintptr_t rva, void* retAddr) {
    if (retAddr == g_game + rva) return true;
    if (g_gameSize && retAddr >= g_game && retAddr < g_game + g_gameSize) return false;
    void* callers[6] = {};
    int count = RtlCaptureStackBackTrace(1, 6, callers, nullptr);
    for (int i = 0; i < count; i++) {
        if (callers[i] == g_game + rva) return true;
    }
    return false;
}

template <typename T>
void OnWorkshopList(uint32_t car, uint32_t slot, GameArray<T>* parts) {
    g_onSwapPage = false;
    if (slot == ENGINE_SLOT) AddEngines(car, parts);
    if (slot == DRIVE_SLOT) AddDriveTypes(car, parts);
}

void* PartsInSlotHook(uint32_t car, uint32_t slot, GameArray<uint32_t>* out) {
    DetourGuard guard;
    void* result = g_origPartsInSlot(car, slot, out);
    if (CalledFrom(RVA_PARTS_IN_SLOT_RETURN, _ReturnAddress())) {
        OnWorkshopList(car, slot, out);
        g_listedAt = slot == ENGINE_SLOT ? GetTickCount64() : 0;
    }
    return result;
}

void* PartsInSlotByShopHook(uint32_t car, uint32_t slot, void* shops, GameArray<Part*>* out) {
    DetourGuard guard;
    void* result = g_origPartsInSlotByShop(car, slot, shops, out);
    if (CalledFrom(RVA_PARTS_IN_SLOT_BY_SHOP_RETURN, _ReturnAddress())) OnWorkshopList(car, slot, out);
    return result;
}

// To show a page, the workshop asks for the parts in its slot and then for its group. When a car comes in it also asks for
// just the groups, once, and anything missing there can't be bought until the next visit. So that time we return every
// stage of every engine, or you couldn't upgrade a new engine right after the swap.
void* PartsInGroupHook(PartGroup* out, uint32_t group) {
    DetourGuard guard;
    if (group == DRIVES_GROUP) {
        static const uint32_t parts[] = {DrivePart(FRONT_WHEEL), DrivePart(REAR_WHEEL), DrivePart(FOUR_BY_FOUR), DrivePart(ALL_WHEEL)};
        *out = {parts, DRIVE_TYPE_COUNT, sizeof(uint32_t)};
        return out;
    }
    if (group != SWAPS_GROUP && group != UPGRADES_GROUP) return g_origPartsInGroup(out, group);
    bool showing = g_listedAt && GetTickCount64() - g_listedAt < 1000;
    g_listedAt = 0;
    g_onSwapPage = showing && group == SWAPS_GROUP;
    DressItems(g_onSwapPage);
    const PartList& page = group == SWAPS_GROUP ? g_swaps : g_upgrades;
    const PartList& list = showing || !page.count ? page : g_stock;
    *out = {list.parts, list.count, sizeof(uint32_t)};
    return out;
}

// The workshop treats two parts with the same stage as the same part, which would mark every engine as applied.
bool PartTagsHook(uint32_t tag, uint32_t part, void* out) {
    DetourGuard guard;
    if (tag == STAGE_TAG && DriveOfPart(part) >= 0) return false;
    if (tag == STAGE_TAG && g_onSwapPage && PartInfoMap().find(part) != PartInfoMap().end()) return false;
    return g_origPartTags(tag, part, out);
}

void AddPages(ShopPage* performance, uint16_t enginePage) {
    ShopPage* engines = performance->pages[enginePage];
    ShopPage* upgrades = engines->pages[0];

    auto* swaps = new ShopPage{};
    swaps->id = SWAPS_GROUP;
    swaps->type = PAGE_OF_PARTS;
    swaps->text = ENGINE_SLOT;

    // Copied from Full Engine to keep its flags and the "Stock Engine" entry.
    auto* page = new ShopPage(*engines);
    page->id = SWAP_PAGE;
    page->text = SWAP_PAGE_TEXT;
    page->pages = new ShopPage* {swaps};

    auto* driveTypes = new ShopPage{};
    driveTypes->id = DRIVES_GROUP;
    driveTypes->type = PAGE_OF_PARTS;
    driveTypes->text = DRIVE_SLOT;

    auto* drivePage = new ShopPage(*engines);
    drivePage->id = DRIVE_PAGE;
    drivePage->text = DRIVE_PAGE_TEXT;
    drivePage->pages = new ShopPage* {driveTypes};
    drivePage->items = CopyArray(engines->items, engines->itemCount);
    if (drivePage->itemCount) drivePage->items[0].item = STOCK_DRIVE;

    uint16_t count = performance->pageCount;
    auto** pages = new ShopPage*[count + 2];
    std::copy(performance->pages, performance->pages + enginePage + 1, pages);
    pages[enginePage + 1] = page;
    pages[enginePage + 2] = drivePage;
    std::copy(performance->pages + enginePage + 1, performance->pages + count, pages + enginePage + 3);

    g_pagePatches.push_back({performance, performance->pages, count, upgrades});
    upgrades->id = UPGRADES_GROUP;
    upgrades->text = ENGINE_SLOT;
    performance->pages = pages;
    performance->pageCount = performance->pageCapacity = count + 2;
}

void FindEnginePages(ShopPage* parent, int depth) {
    for (uint16_t i = 0; i < parent->pageCount; i++) {
        ShopPage* page = parent->pages[i];
        if (page->id == FULL_ENGINE_PAGE && page->pageCount == 1 && page->pages[0]->id == ENGINE_SLOT) {
            AddPages(parent, i);
            return;
        }
        if (depth) FindEnginePages(page, depth - 1);
    }
}

void AddSwapPages(ShopPages* shops) {
    for (uint16_t i = 0; i < shops->count; i++) {
        for (uint16_t j = 0; j < shops->layouts[i].pageCount; j++) FindEnginePages(shops->layouts[i].pages[j], 2);
    }
}

void RemoveSwapPages() {
    for (const PagePatch& patch : g_pagePatches) {
        patch.performance->pages = patch.pages;
        patch.performance->pageCount = patch.performance->pageCapacity = patch.pageCount;
        patch.upgrades->id = ENGINE_SLOT;
        patch.upgrades->text = 0;
    }
    g_pagePatches.clear();
}

// ---- Setup ----

bool IsJump(const uint8_t* code) { return code[0] == 0xE9 || (code[0] == 0xFF && code[1] == 0x25); }

uint8_t* FollowJumps(uint8_t* code) {
    for (int i = 0; i < 4 && IsJump(code); i++) {
        if (code[0] == 0xE9) code += 5 + *(int32_t*)(code + 1);
        else code = *(uint8_t**)(code + 6 + *(int32_t*)(code + 2));
    }
    return code;
}

void RemoveHooks() {
    for (int id : g_vhHookIds) hookRemove(id);
    g_vhHookIds.clear();

    if (!g_mhHookTargets.empty() || g_mhInitialized) {
        for (void* target : g_mhHookTargets) {
            MH_DisableHook(target);
            MH_RemoveHook(target);
        }
        g_mhHookTargets.clear();

        for (int i = 0; i < 2000; i++) {
            if (g_callsInFlight.load(std::memory_order_acquire) == 0) break;
            Sleep(1);
        }
        if (g_callsInFlight.load(std::memory_order_acquire) != 0) {
            HMODULE pinned = nullptr;
            GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                               reinterpret_cast<LPCWSTR>(&RemoveHooks), &pinned);
            LogLine("a", "A hook detour is still running during unload; keeping module pinned in memory.");
        } else if (g_mhInitialized) {
            MH_Uninitialize();
            g_mhInitialized = false;
        }
    }
}

void RestoreAll() {
    RemoveSwapPages();
    DressItems(false);
    RemoveHooks();
}

template <typename T>
bool Hook(const char* name, uintptr_t rva, const uint8_t (&expected)[7], T detour, T* original, bool useViceHook = true) {
    uint8_t* target = g_game + rva;
    if (memcmp(target, expected, sizeof(expected)) != 0 && !IsJump(target)) {
        LogLine("a", "The %s function isn't the one we know.", name);
        return false;
    }
    if (useViceHook) {
        int id = hookInstall(g_module, target, (void*)detour, (void**)original, nullptr, 0);
        if (id > 0) {
            g_vhHookIds.push_back(id);
            return true;
        }
        // ViceHook only allows one plugin per function. If another one got there first, hook that plugin's function.
        uint8_t* next = FollowJumps(target);
        if (next != target) {
            id = hookInstall(g_module, next, (void*)detour, (void**)original, nullptr, 0);
            if (id > 0) {
                g_vhHookIds.push_back(id);
                return true;
            }
        }
        LogLine("a", "Couldn't hook the %s function. Another mod may be using it.", name);
        return false;
    }
    if (!g_mhInitialized) {
        MH_STATUS initStatus = MH_Initialize();
        if (initStatus != MH_OK && initStatus != MH_ERROR_ALREADY_INITIALIZED) {
            LogLine("a", "Couldn't initialize MinHook (status %d).", (int)initStatus);
            return false;
        }
        g_mhInitialized = true;
    }
    MH_STATUS st = MH_CreateHook(target, (void*)detour, (void**)original);
    if (st == MH_OK) {
        st = MH_EnableHook(target);
        if (st != MH_OK) MH_RemoveHook(target);
    }
    if (st == MH_OK) {
        g_mhHookTargets.push_back(target);
        return true;
    }
    LogLine("a", "Couldn't hook the %s function with MinHook (status %d).", name, (int)st);
    return false;
}

bool InstallHooks() {
    char hookBuild[128] = {};
    getHookBuild(hookBuild, sizeof(hookBuild));
    bool useViceHook = getHookFeature("hookInstall") > 0;
    bool allowFallback = !useViceHook && (getHookFeature("memRead") > 0 || strstr(hookBuild, "(VISE)") != nullptr);
    if (!useViceHook && !allowFallback) {
        LogLine("a", "ViceHook hookInstall is unavailable (build: %s).", hookBuild[0] ? hookBuild : "unknown");
        return false;
    }
    if (!useViceHook) {
        LogLine("a", "Using built-in MinHook fallback (ViceHook.dll hookInstall unavailable).");
    }

    // The workshop goes last, so nothing is sold if the engines can't work.
    bool ok = Hook("part catalogue", RVA_ADD_PART, {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53}, AddPartHook, &g_origAddPart, useViceHook) &&
              Hook("item unlocks", RVA_UNLOCK_ITEMS, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41}, UnlockItemsHook, &g_origUnlockItems, useViceHook) &&
              Hook("car parts", RVA_APPLY_PARTS, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41}, ApplyPartsHook, &g_origApplyParts, useViceHook) &&
              Hook("car sound", RVA_PICK_CAR_SOUND, {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30}, PickCarSoundHook, &g_origPickCarSound, useViceHook) &&
              Hook("car sound update", RVA_CAR_SOUND_UPDATE, {0x56, 0x57, 0x53, 0xB8, 0x80, 0x10, 0x00}, CarSoundUpdateHook, &g_origCarSoundUpdate, useViceHook) &&
              Hook("part groups", RVA_PARTS_IN_GROUP, {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x4C}, PartsInGroupHook, &g_origPartsInGroup, useViceHook) &&
              Hook("part tags", RVA_PART_TAGS, {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56}, PartTagsHook, &g_origPartTags, useViceHook) &&
              Hook("parts list", RVA_PARTS_IN_SLOT, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41}, PartsInSlotHook, &g_origPartsInSlot, useViceHook) &&
              Hook("shop parts list", RVA_PARTS_IN_SLOT_BY_SHOP, {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83}, PartsInSlotByShopHook, &g_origPartsInSlotByShop, useViceHook);
    if (!ok) RemoveHooks();
    return ok;
}

void WriteDefaultSettings(const std::string& path) {
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "w") != 0 || !f) {
        LogLine("a", "Couldn't create the .ini, using the defaults.");
        return;
    }
    fputs("; What the Engine Swap and Drive Type pages sell. 1 is on, 0 is off. Restart the game after a change.\n[Shop]\n", f);
    for (const Engine& engine : ENGINES) fprintf(f, "%-15s = 1 ; %s\n", engine.name, engine.title);
    fputc('\n', f);
    for (const DriveType& drive : DRIVE_TYPES) fprintf(f, "%-15s = 1 ; %s, %.0f%% front\n", drive.name, drive.title, drive.front * 100);
    fputs("\n; Prices in dollars. Engines come at stage 1, and upgrades keep the game's prices.\n[Prices]\n", f);
    for (const Engine& engine : ENGINES) fprintf(f, "%-15s = %d\n", engine.name, engine.price);
    fputc('\n', f);
    for (const DriveType& drive : DRIVE_TYPES) fprintf(f, "%-15s = %d\n", drive.name, drive.price);
    fclose(f);
}

void LoadSettings() {
    std::string ini = PathNextToPlugin(".ini");
    if (GetFileAttributesA(ini.c_str()) == INVALID_FILE_ATTRIBUTES) WriteDefaultSettings(ini);
    for (int engine = 0; engine < ENGINE_COUNT; engine++) {
        g_sold[engine] = GetPrivateProfileIntA("Shop", ENGINES[engine].name, 1, ini.c_str()) != 0;
        g_price[engine] = GetPrivateProfileIntA("Prices", ENGINES[engine].name, ENGINES[engine].price, ini.c_str());
    }
    for (int type = 0; type < DRIVE_TYPE_COUNT; type++) {
        g_driveSold[type] = GetPrivateProfileIntA("Shop", DRIVE_TYPES[type].name, 1, ini.c_str()) != 0;
        g_drivePrice[type] = GetPrivateProfileIntA("Prices", DRIVE_TYPES[type].name, DRIVE_TYPES[type].price, ini.c_str());
    }
}

// Not called from DllMain. Installing hooks pauses other threads, which can deadlock there.
void Start() {
    LogLine("w", "Engine n' Drivetrain Swaps " MOD_VERSION);
    g_game = (uint8_t*)getGameImage(&g_gameSize);
    if (!g_game || getGameVersion() != GAME_BUILD) {
        LogLine("a", "This game build isn't supported. The mod is off.");
        return;
    }
    LoadSettings();
    g_ready = InstallHooks();
    LogLine("a", g_ready ? "Ready." : "The mod is off.");
}

void EnsureStarted() { std::call_once(g_startOnce, Start); }

DWORD WINAPI InitThread(LPVOID) {
    EnsureStarted();
    return 0;
}

void ScriptMain() {
    EnsureStarted();
    if (!g_ready) return;
    textLabelSet(SWAP_PAGE, "Engine Swap");
    textLabelSet(SWAP_PAGE_TEXT, "Fit another car's engine, with its power, gears and sound. Upgrade it under Full Engine.");
    for (int engine = 0; engine < ENGINE_COUNT; engine++) textLabelSet(NameLabel(engine), ENGINES[engine].title);
    textLabelSet(DRIVE_PAGE_TEXT, "Choose which wheels get the power. Front, rear or all four.");
    textLabelSet(STOCK_DRIVE, "Stock Drive Type");
    for (int type = 0; type < DRIVE_TYPE_COUNT; type++) textLabelSet(DriveLabel(type), DRIVE_TYPES[type].title);
    if (!FindPart(OwnPart(0, 0))) LogLine("a", "Restart the game to get the engines. It only takes new parts while loading.");
    ShopPages* shops = nullptr;
    while (true) {
        auto* loaded = *(ShopPages**)(g_game + RVA_SHOP_PAGES);
        if (loaded && loaded != shops) {
            g_pagePatches.clear();
            AddSwapPages(loaded);
            LogLine("a", "Engine Swap and Drive Type pages added to %d workshop menus.", (int)g_pagePatches.size());
        }
        shops = loaded;
        ForgetGoneCars();
        scriptWait(5000);
    }
}

} // namespace

extern "C" __declspec(dllexport) void ViceHookOnLoad() { EnsureStarted(); }

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID exiting) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        DisableThreadLibraryCalls(module);
        HANDLE init = CreateThread(nullptr, 0, InitThread, nullptr, 0, nullptr);
        if (init) CloseHandle(init);
        scriptRegister(module, ScriptMain);
        unloadHandlerRegister(module, RestoreAll);
    } else if (reason == DLL_PROCESS_DETACH) {
        scriptUnregister(module);
        if (!exiting && g_ready) RestoreAll();
    }
    return TRUE;
}
