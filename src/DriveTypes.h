#pragma once
#include "EngineTable.h"

// The game has an unused Drive Type slot with one part that fits every car. It has a price but no name, isn't sold anywhere
// and does nothing. Ours are copied from it.
constexpr uint32_t DRIVE_SLOT = 0x473253EA;
constexpr uint32_t GAME_DRIVE_PART = 0x85D084F4;
constexpr uint32_t GAME_DRIVE_ITEM = 0xA374FAA5;
// "Stock Drive Type" needs an item too, copied from "Stock Transmission".
constexpr uint32_t STOCK_DRIVE = HashName("ENGINE_SWAPS_STOCK_DRIVE");
constexpr uint32_t STOCK_TRANSMISSION = 0x14A41567;
// While the engine bay is dirty, the workshop shows the whole Drive Type category as sold out. Ours use the turbo's.
constexpr uint32_t TURBO_ITEM = 0xD543D54B;

struct DriveType {
    const char* name;  // in the .ini
    const char* title; // in the workshop
    float front;       // share of the power that goes to the front wheels
    int price;
};

// The order ends up in saves, so new ones go at the end.
enum { FRONT_WHEEL, REAR_WHEEL, FOUR_BY_FOUR, ALL_WHEEL, DRIVE_TYPE_COUNT };

constexpr DriveType DRIVE_TYPES[DRIVE_TYPE_COUNT] = {
    {"FrontWheelDrive", "Front-Wheel Drive", 1.0f, 3000},
    {"RearWheelDrive", "Rear-Wheel Drive", 0.0f, 6000},
    {"FourByFour", "4x4", 0.5f, 10000},
    {"AllWheelDrive", "All-Wheel Drive", 0.4f, 14000},
};

constexpr uint32_t DrivePart(int type) { return HashName("ENGINE_SWAPS_DRIVE_PART") + type; }
constexpr uint32_t DriveItem(int type) { return HashName("ENGINE_SWAPS_DRIVE_ITEM") + type; }

// Which of these a car already has. The game's AWD cars send 10 to 70% to the front.
constexpr int FactoryDrive(float front) {
    if (front < 0.01f) return REAR_WHEEL;
    if (front > 0.99f) return FRONT_WHEEL;
    return front > 0.44f && front < 0.56f ? FOUR_BY_FOUR : ALL_WHEEL;
}
