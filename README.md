# ViceGarageBoats

A GTA VI **story mode** mod that lets you register boats and keep them, as the game does with cars. It adds four marinas you can
buy, four Rub 'n' Tug Marine shops, a phone app that brings your boats to you, and fuel pumps on the docks. Part of the
[ViceGarage suite](#part-of-the-vicegarage-suite) of plugins.

<p align="center"><img src="images/1-title.jpg" width="800" alt="Ocean Beach Marina with boats in its berths"></p>

- **Marinas in the realty app** on your phone, next to the game's garages. Each one goes on sale as you get further in the story.
- **Register a boat** at a Rub 'n' Tug Marine shop. Your boat goes up on a trailer in the shop's garage while you choose.
- Your boats lie in the berths of your marinas. Go there, get in and sail off.
- **Order a boat** with the Boat Hoes app on your phone. It is brought to the water near you.
- **Fuel:** boats use it up, and you can fill up at 88 pumps on docks all over the map.

## The marinas

| Marina | Where | Berths | Price | On sale from |
|---|---|---|---|---|
| Visitor Center Dock | Port Gellhorn | 3 small | $5,000 | your 2nd home |
| Bayside Marina | Bayside | 4 small, 1 medium | $65,000 | your 3rd home |
| Ocean Beach Marina | Ocean Beach | 6 small, 2 medium, 1 big | $250,000 | your 4th home |
| Tequesta Dock | Tequesta Retreat | 1 medium, 1 big | $150,000 | your 5th home |

A marina stays on sale, and stays yours, after the story moves you to another home. In the app you can set it as your destination or
see it on the map. Move the cursor over a marina on the map to see the boats you keep there and how many berths are empty. A boat takes a berth of its size or bigger. The biggest yachts don't fit in any berth.

<p align="center"><img src="images/6-realty-app.jpg" width="800" alt="Visitor Center Dock and Bayside Marina in the realty app"></p>

<p align="center"><img src="images/9-map-card.jpg" width="800" alt="The map with Visitor Center Dock: two boats and one empty berth"></p>

## Rub 'n' Tug Marine

Four boat shops, in Southwind, Tequesta, Millport and Port Gellhorn. Each one is on your map once you have uncovered that
part of it, with a filter of their own under Vehicles, next to the Pay 'n' Sprays. Slow down in front of one and its menu opens. Your boat goes up on a
trailer that fits it, in the shop's own garage. Sailing boats and boats too big for a trailer stay in the water.

- **Register:** the fee is what the game asks for a car of the same price, and at least $1,500, $6,000 or $20,000 for a small,
  medium or big boat. The boat gets a berth in your nearest marina with room for it.
- **Repair:** what the game's own pay and spray would ask.

<p align="center"><img src="images/3-in-the-garage.jpg" width="800" alt="A boat in a Rub 'n' Tug Marine garage"></p>
<p align="center"><img src="images/8-on-the-map.jpg" width="800" alt="The Rub 'n' Tug Marine filter on the map"></p>

## Boat Hoes

Your boats are in the Boat Hoes app on your phone, by marina. With
[ViceGaragePics](https://github.com/vicegarage/ViceGaragePics) 0.3.2 or later installed, each has its own picture there. Request one and it is brought to the water near you, for $100. Its
icon follows it on the map and over the boat. One boat is out at a time: when you take another, the one before goes back to its
berth. Nothing is ordered or paid when you are not near open water.

<p align="center"><img src="images/4-boat-hoes.jpg" width="800" alt="The Boat Hoes app: its icon, the list with a picture of the boat, and the boat's page"></p>

## Fuel

Stop beside a fuel pump on a dock and stay there. Filling up takes a few seconds and costs $1 a unit; a big boat holds 450. Leave
earlier and you pay for what you got. You are told when the fuel is low. You can turn fuel for boats off.

## Settings

The **ViceGarage** app on your phone, the same one ViceGarage uses, has a tab for boats:

- The price of each marina. Select a marina to get it for free, if you don't want to pay.
- The registration fee, from free to 400%.
- Whether boats need fuel.

## Requires VISE

**This mod does not run without [VISE](https://github.com/letilav0/VISE), version 0.9.5 or later, installed with its own
installer.** VISE is a separate, free project that loads mods into the game. Download it from the
[VISE releases page](https://github.com/letilav0/VISE/releases) and install it first.

Offline story mode only. This repo contains no game files.

## Part of the ViceGarage suite

Each plugin works on its own, and they work together.

- ViceGarageBoats (this one): marinas, your own boats, boat shops and fuel.
- [ViceGarage](https://github.com/vicegarage/vicegarage): four parking lots to buy for your cars.
- [ViceGaragePics](https://github.com/vicegarage/ViceGaragePics): a picture of each of your cars in the delivery app, and of your boats in
  Boat Hoes.

All three in one zip, always the newest versions: [ViceGarage-Suite.zip](https://github.com/vicegarage/vicegarage/releases/latest/download/ViceGarage-Suite.zip).

## Before you install

> **First release. Back up your saves first.**

- **Removing the mod loses your marinas and the boats in them.** Once the game has saved or autosaved without the mod, they are gone
  for good.
- Your marinas and boats are kept in the game's own save. Prices, the fee and the fuel setting are the same for all your saves.
- It works together with Parq.
- It only works with game build 1.0.2.1. On any other build it stays off.

## Install

1. **Required:** install [VISE](https://github.com/letilav0/VISE/releases), version 0.9.5 or later, with its own installer. It goes
   in the folder of the program that runs the game, and makes a `plugins` folder there.
2. Copy `ViceGarageBoats.asi` into that `plugins` folder. You can also build it yourself (below).
3. Start the game and load your story save. The marinas are in the realty app on your phone once you have reached their home.

If nothing happens, look for the lines that start with `ViceGarageBoats:` in `vise.log`, next to `vise_core.dll`.

## Reporting a bug

Open an issue here: https://github.com/vicegarage/ViceGarageBoats/issues/new/choose

The form asks for a few things. The one that matters most is `vise.log` from your VISE folder: play until the problem shows, close the game, and attach the whole file. Without it most problems cannot be found.

Please also try once with only VISE and this mod installed. If the problem goes away, say which other mod brings it back.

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
