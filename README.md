# Engine n' Drivetrain Swaps

![Engine n' Drivetrain Swaps](cover.jpg)

Adds engine and drivetrain swaps to the workshop under two new Performance tab pages: **Engine Swap** and **Drive Type**.

There are 23 engines, ranging from a Blista's 1.5L four-cylinder to a Vitello's V12, and each swap carries over the donor car's power, gears, and sound (my Granger went from 600 to 699 hp with a Banshee V10, both at stage 4).

Engines start at stage 1 and upgrade under Full Engine like any other. Swaps persist when you save, and going back to stock is free.

Works on 150 cars, trucks, and vans (stolen ones too), but not motorcycles. The engine doesn't visually change when you open the hood because it's part of the car's 3D model.

## Before you remove the mod

Put your cars back on "Stock Engine" and "Stock Drive Type", then save. If you forget, a car with a swapped engine still loads and just goes back to its factory one. I haven't tried that with drive types.

## Installing

Back up your save first.

Requires game build 1.0.2.1 and [ViceHook](https://github.com/0x000NULL/vicehook/releases) 0.31.0+. Grab whichever file matches your setup from the [latest release](https://github.com/Tokochev23/engine-n-drivetrain-swaps/releases/latest):

- `EngineDrivetrainSwaps.asi` for manual installs or launchers. Put it in the same folder as `ViceHook.dll`. That's the mods folder of your runner (VODKA, LarpCity...), not the game folder.
- `EngineDrivetrainSwaps-1.0.0-vicehook.zip` for ViceHook's installer. Drop it on `install.bat`.
- `EngineDrivetrainSwaps-1.0.0-overshee.zip` for Overshee. Check your Overshee settings and make sure the runner's mods folder is the one containing `ViceHook.dll`.

Restart the game after installing, since reloading plugins isn't enough and engines are only added while the game loads.

## Drive types

| Drive type | Power to the front | Price | Name in the .ini |
|---|---|---|---|
| Front-Wheel Drive | 100% | $3,000 | `FrontWheelDrive` |
| Rear-Wheel Drive | 0% | $6,000 | `RearWheelDrive` |
| 4x4 | 50% | $10,000 | `FourByFour` |
| All-Wheel Drive | 40% | $14,000 | `AllWheelDrive` |

Your car's factory drive type isn't on the list. With front-wheel drive, my Sultan took 4.5 seconds to reach 50 km/h on grass instead of 2.7.

## All 23 engines

The game doesn't say how big its engines are, so the sizes come from the real cars. The Grouse's is my best guess.

<details>
<summary>Full list</summary>

| Engine | Comes from | Price | Name in the .ini |
|---|---|---|---|
| 2010s V12 6.5L | Pegassi Vitello | $22,000 | `Vitello` |
| 2010s V12 6.75L | Buckingham Jubilee | $17,000 | `Jubilee` |
| '90s Flat-12 4.9L | '95 Grotti Cheetah | $12,500 | `Cheetah` |
| 2010s V10 5.2L | Pegassi Tempesta | $18,000 | `Tempesta` |
| '90s V10 8.0L | Bravado Banshee | $12,000 | `Banshee` |
| 2010s V8 6.2L | '19 Bravado Buffalo | $13,500 | `Buffalo` |
| 2010s V8 5.0L | Vapid Dominator GT | $14,000 | `Dominator` |
| 2010s Supercharged V8 5.0L | Ocelot Jugular | $15,000 | `Jugular` |
| 2010s V8 5.3L | Declasse Granger 3600LX | $8,000 | `Granger` |
| 2010s V8 Diesel 6.7L | Vapid Sandking XL | $11,500 | `Sandking` |
| '70s V8 5.7L | '74 Declasse Vamos | $5,500 | `Vamos` |
| '60s V8 5.7L | '68 Classique Stallion | $9,000 | `Stallion` |
| '60s V8 4.7L | '67 Sirius Transgressor | $6,000 | `Transgressor` |
| '50s V8 6.4L | '59 Albany Devanity | $7,500 | `Devanity` |
| 2020s Flat-6 3.0L | Pfister Comet S2 | $19,000 | `Comet` |
| '80s Flat-6 3.3L | '88 Pfister Comet | $11,000 | `CometRetro` |
| '90s I6 2.6L | '90 Annis Elegy | $10,500 | `Elegy` |
| 2000s V6 3.5L | Fathom FR36 | $9,500 | `FR36` |
| '90s I5 2.5L | '92 Willard Grouse | $4,500 | `Grouse` |
| '90s I4 2.0L | Emperor Sultan | $10,000 | `Sultan` |
| '80s I4 1.6L | '85 Karin Futo | $3,500 | `Futo` |
| '80s I4 1.5L | '85 Dinka Blista | $4,000 | `Blista` |
| 2020s Dual Motor Electric | Pfister Neon | $20,000 | `Neon` |

</details>

## Changing prices

Run the game once and it generates `EngineDrivetrainSwaps.ini` next to the `.asi`. Change a price or set something to 0 under `[Shop]` to stop selling it, then restart the game:

```ini
[Shop]
Neon            = 0 ; 2020s Dual Motor Electric

[Prices]
Vitello         = 30000
```

Delete the `.ini` to reset back to the defaults. If you use Overshee, keep a copy of your `.ini` before updating because the zip includes its own.

If the engine bay is dirty, the game adds an extra $50 on top by itself.

## If something breaks

Open an issue with the vehicle name and what you put in it, and attach `EngineDrivetrainSwaps.log` and `ViceHook.log`.

## Building

Requires Visual Studio with C++ and the `SDK` folder from the ViceHook release.

```bat
set VICEHOOK_SDK=C:\path\to\vicehook\SDK
build.bat
```

## License

[MIT](LICENSE). Bundles [MinHook](src/minhook/LICENSE.txt) (BSD-2-Clause). Not affiliated with Rockstar Games or Take-Two Interactive.
