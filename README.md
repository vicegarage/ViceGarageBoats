# ViceGarageBoats

A GTA VI **story mode** mod that lets you register boats and keep them, as the game does with cars. It adds four marinas you can
buy, and makes the fuel pumps on the docks work. Part of the [ViceGarage suite](#part-of-the-vicegarage-suite) of plugins.

- **Register a boat:** stop at the dock of a marina. You pay a fee, and the boat is repaired and yours.
- **Marinas in the realty app** on your phone, next to the game's garages. Each one goes on sale as you get further in the story.
- Your boats lie in the berths of your marinas. Go there, get in and sail off.
- **Order a boat** from the game's own car delivery app. It comes to the water near you.
- **Fuel:** boats use it up, and you can fill up at 88 pumps on docks all over the map.

<p align="center"><img src="images/marina.jpg" width="800" alt="Gellhorn Boatyard with eight boats in its berths"></p>

## The marinas

| Marina | Where | Berths | Price | On sale from |
|---|---|---|---|---|
| Gellhorn Boatyard | Port Gellhorn | 10 | $5,000 | your 2nd home |
| Bayside Marina | Bayside | 10 | $65,000 | your 3rd home |
| Ocean Beach Pier | Ocean Beach | 10 | $250,000 | your 4th home |
| Tequesta Dock | Tequesta Retreat | 7 | $500,000 | your 5th home |

A marina stays on sale, and stays yours, after the story moves you to another home. In the app you can set it as your destination or
see it on the map.

## Registering a boat

1. Buy a marina. Any of the four will do: you can register at all the docks once you own one.
2. Take a boat to the dock of a marina and let it come to a stop there.
3. The fee is taken from your account. The boat is repaired, and it is now the vehicle you use.

Boats are kept in marinas only, and cars in garages only. You need a free berth. The vehicle you used before is put away: a boat in a
berth, a car with your cars without a garage.

32 kinds of boats and jet skis can be registered. Those of the police and the coast guard can't, nor can the inflatables.

## Ordering a boat

Your boats are in the car delivery app with your cars. Ordering one costs what it costs for a car. Nothing is ordered or paid when:

- you are not near open water,
- you use a boat now and there is no free berth for it, or
- you use a car now and there is no free space for it.

## Fuel

Stop beside a fuel pump on a dock and stay there. Filling up takes a few seconds and costs $1 a unit; a big boat holds 450. Leave
earlier and you pay for what you got. You are told when the fuel is low.

There is no pump near Gellhorn Boatyard, so fill up before you go there. You can turn fuel for boats off.

## In the pause menu

The **ViceGarage** page in the pause menu, the same one ViceGarage uses, has a part for boats:

- The price of each marina. Select a marina to get it for free, if you don't want to pay.
- The fee for registering, from free to 400%.
- Whether boats need fuel.

## Part of the ViceGarage suite

Each plugin works on its own, and they work together.

- ViceGarageBoats (this one): marinas, your own boats, and fuel for them.
- [ViceGarage](https://github.com/vicegarage/vicegarage): four parking lots to buy for your cars.
- [ViceGaragePics](https://github.com/vicegarage/ViceGaragePics): a picture of each of your cars and boats in the delivery app.

## Requires VISE

**This mod does not run without [VISE](https://github.com/letilav0/VISE), version 0.8.0 or later.** VISE is a separate, free
project that loads mods into the game. Download it from the [VISE releases page](https://github.com/letilav0/VISE/releases)
and install it first.

Offline story mode only. This repo contains no game files.

## Before you install

> **Early work in progress. Back up your saves first. This mod does not copy them for you.**

- **Removing the mod loses your marinas and the boats in them.** Once the game has saved or autosaved without the mod, they are gone
  for good.
- Your marinas and boats are kept in the game's own save. Prices, the fee and the fuel setting are the same for all your saves. They
  are in `ViceGarageBoats.ini`, next to the mod.
- It works together with Parq.
- It only works with game build 1.0.2.1. On any other build it stays off.

## Install

1. **Required:** install [VISE](https://github.com/letilav0/VISE/releases). It goes in the folder of the program that runs
   the game, and makes a `plugins` folder there.
2. Copy `ViceGarageBoats.asi` into that `plugins` folder. You can also build it yourself (below).
3. Start the game and load your story save. The marinas are in the realty app on your phone once you have reached their home.

If nothing happens, look for the lines that start with `ViceGarageBoats:` in `vise.log`, next to `vise_core.dll`.

## Build

You need Visual Studio 2022 or later (Desktop development with C++) and CMake 3.21+. In the folder of this repo:

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target ViceGarageBoats
```

The result is `build\Release\ViceGarageBoats.asi`. It needs nothing else at build time: VISE's plugin header is in `external/vise`.

## Credits

[VISE](https://github.com/letilav0/VISE) (MIT): its plugin header is in `external/vise`, with its licence.
Not affiliated with Rockstar Games or Take-Two Interactive.
