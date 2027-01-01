<img src="docs/icons/logo.svg" alt="" width="80">

# Special Weapons Buyable

**Buy GTA VI's special weapons natively in the game's own gun shop menu, like any other weapon.** No trainer and no extra mod menu.

These weapons are already in the game, but the shops do not offer them. This mod adds them to the original shop menu in offline story mode, **together with four kinds of [non-lethal ammo](#non-lethal-ammo)**. If you want, it also lets you [carry more ammo](#carry-more-ammo-new) for the game's own weapons and [buy Adrenaline in the stores](#adrenaline-in-the-stores-new). The game itself handles the purchase, the money and the inventory.

<p align="center"><img src="docs/images/thumbnail.jpg" alt="Special weapons buyable in the gun shop, for example the Coil Shocker for $450 and the Flare Gun for $375" width="440"></p>

> **⚠️ Requires [VISE](https://github.com/letilav0/VISE) (VI Script Extender).** Install VISE first. Without it this mod does nothing.

> **Successor of [Coil Shocker Shop](https://github.com/Solilord/coil-shocker-shop).** If you use it, remove it first, see [Why a new name?](#why-a-new-name)

> Unofficial fan project, not affiliated with or endorsed by Rockstar Games or Take-Two. Contains no original game files. Back up your saves first.

## Weapons

| Weapon | Price | Ammo in the shop | You can carry |
|---|---|---|---|
| Coil Shocker (stun gun) | $450 | 4 rounds for $20 | 36 (the game allows only 12) |
| Flare Gun (Arras) | $375 | 1 flare for $50 | 18 (the game allows only 6) |
| Homing Launcher | $22,000 | 1 homing rocket for $400 | 5 |
| Speargun (Arras) | $150 | 1 spear for $3 | 10 |
| Molotov | $75 each | | 5 |
| Flash Grenade | $30 each | | 5 |
| Baseball Bat | $50 | | |
| Aluminum Bat | $25 | | |
| Machete | $50 | | |
| Pool Cue | $50 | | |
| Golf Driver, Iron, Wedge and Putter | $150 each | | |
| Mini Golf Putter | $50 | | |
| Tennis Racket | $15 | | |
| Gas Can | $25 | a third of a can for $5 | one full can |
| Wheee Disc | $25 | | |
| Basketball | $20 | | |
| Football | $15 | | |
| Mini Football | $25 | | |
| Volleyball | $15 | | |

Carry limits include the magazine. All prices and limits can be changed, see [Settings](#-settings).

## Non-lethal ammo

**Take enemies down without killing them.** The game contains non-lethal ammo, but its shops do not sell it. This mod does, and you switch with the game's own function in the weapon wheel.

| Ammo | Works only in | Price | You can carry |
|---|---|---|---|
| **Rubber Pistol Ammo** | Scorpio Nipper .38, Girardi ES9, Girardi ES18, Klose K17, Klose K17 MCD | 50 rounds for $36 | 100 |
| **Rubber Assault Rifle Ammo** | Duke 556 | 30 rounds for $32 | 300 |
| **Non-Lethal Shotgun Ammo** | Fortune & Son Moreland 850, Fortune & Son Gorse 425 | 10 shells for $22 | 100 |
| **Sniper Rifle Non-Lethal Ammo** | Fortune & Son Laird 350 | 20 rounds for $45 | 80 |

### How to switch

1. Buy the ammo on the ammo page of the gun shop. You need one of the weapons listed for it.
2. Open the weapon wheel and select that weapon.
3. **Hold X (PlayStation), A (Xbox) or Shift (keyboard)** to open the modify menu of the weapon.
4. **Press the same button** to switch between non-lethal and lethal ammo.

### Good to know

- **Blue ammo counter = non-lethal, white = lethal.** This applies to the weapon wheel and the counter at the top right. In the weapon wheel at the trunk of a car the counter stays white
- Enemies are knocked out instead of killed
- When the non-lethal ammo runs out, the weapon goes back to normal ammo on its own
- Other weapons cannot load this ammo and do not offer the switch. The weapon names above come from the game's data; not every single one was tried
- The switch is the game's own, the mod adds no button of its own. It works with a controller and with the keyboard, both tested

## Carry more ammo (new)

**Choose how much ammo you can carry for the game's own weapons**, from pistol rounds to rockets and grenades, up to 9999 each. Buying and picking up ammo follow your values.

> **⚠️ Off by default.** For weapons that this mod does not sell, nothing changes until you switch it on yourself.

### How to switch it on

1. Open `special-weapons-buyable.ini` and go to the section `[max_ammo]` at the end. If your file is older and has no such section, take the new file.
2. Set `enabled=1`.
3. Raise the values you want and restart the game.

| Setting | Ammo | The game's own limit |
|---|---|---|
| `pistol` | Pistols | 100 |
| `revolver` | Revolvers | 100 |
| `smg` | SMGs | 300 |
| `shotgun` | Shotguns | 100 |
| `rifle` | Assault rifles | 300 |
| `marksman_rifle` | Marksman rifles | 120 |
| `sniper_rifle` | Sniper rifles | 80 |
| `machine_gun` | Machine guns | 200 |
| `small_game_rifle` | Small game rifles | 200 |
| `grenade_launcher` | Grenade launcher | 12 |
| `rpg` | RPG | 5 |
| `grenade` | Grenades | 5 |
| `sticky_bomb` | Sticky bombs | 5 |

### Good to know

- The values in the file are the game's own, so switching it on changes nothing until you raise one
- Values only go up. One below the game's own limit is ignored, and `vise.log` says so
- **The weapons this mod sells are not affected by the switch.** They have their own `ammo_max`, see [Settings](#-settings)
- **Switch it off or remove the mod, and the game cuts your ammo to its own limits** when a save is loaded
- **Do not use it together with [vi-ammo-capacity](https://github.com/Nereziel/vi-ammo-capacity).** That mod by Nereziel sets ammo limits too. Use only one of the two. This mod writes a warning to `vise.log` when it finds the other one

## Adrenaline in the stores (new)

**Buy Adrenaline in convenience stores, gas stations and liquor stores**, right next to Zombix, for $8. You can carry 3, as in the game.

> **⚠️ Off by default.** To switch it on, set `enabled=1` in the section `[adrenaline]` of `special-weapons-buyable.ini` and restart the game.

If your file is older and has no such section, add this at the end:

```ini
[adrenaline]
enabled=1
price=8
```

## <img src="docs/icons/features.svg" alt="" width="22"> Features

- **Native purchase:** uses the game's own shop menu, with weapon picture, stats and price
- Every weapon on the shop page where it belongs: pistols, launchers, grenades, melee or gear
- **Non-lethal ammo** for pistols, assault rifle, shotgun and sniper rifle, switched in the weapon wheel, see [above](#non-lethal-ammo)
- Names that come from this mod follow the language of the game
- Ammo in the shop. A new Coil Shocker or Flare Gun comes with some ammo
- Higher carry limits for the Coil Shocker and the Flare Gun that survive a full restart of the game
- **More ammo for the game's own weapons**, off by default, see [above](#carry-more-ammo-new)
- **Adrenaline in the stores**, off by default, see [above](#adrenaline-in-the-stores-new)
- All weapons in the weapon locker, except the gas can, the disc and the balls: the locker has no page for those
- **Gas Can:** comes full, is refilled at the can itself in the shop and shows how much fuel is left
- **Melee weapons you can keep:** the game drops bats, machete, pool cue, golf clubs and tennis racket when you put them away. With this mod they stay with you. The same goes for the gas can, the disc and the balls
- **Several melee weapons at once:** switch between them in the weapon wheel, and equip or unequip each one in the weapon locker. The game allows only one. They are still there after a full restart of the game
- Each weapon can be switched off on its own
- One plugin file, one settings file

## Why a new name?

This mod started as **Coil Shocker Shop** and sold exactly one weapon. Then the Flare Gun joined, and more weapons are planned, so the old name no longer fits.

- **One mod instead of one per weapon.** All weapons need the same places in the game, and VISE allows only one mod at each of them. A single plugin avoids that conflict.
- **New repository, new file names.** The plugin and its settings are now called `special-weapons-buyable`, and the settings have one section per weapon. A fresh repository keeps that apart from the old mod.
- **The old mod is replaced.** New versions appear only here.

### Switching from Coil Shocker Shop

1. Close the game.
2. Delete `coil-shocker.asi` and `coil-shocker.ini` from the `plugins` folder.
3. Install this mod as described [below](#-install).
4. If you changed the old settings, enter them again under `[coil_shocker]`. The old file is not read.

If the old plugin is still in the folder, this mod switches itself off. A notice in the game then shows the full path of the file to delete.

## <img src="docs/icons/screenshots.svg" alt="" width="22"> Screenshots

| Golf clubs in the gun shop | Putters and Tennis Racket in the gun shop |
|---|---|
| ![Golf Driver, Golf Iron and Golf Wedge on the melee page of the gun shop, the wedge for $150](docs/images/golf-clubs-shop.png) | ![Golf Putter, Mini Golf Putter and Tennis Racket on the melee page of the gun shop](docs/images/tennis-racket-shop.png) |

| Gas Can, Wheee Disc and Basketball in the gun shop | Football, Mini Football and Volleyball in the gun shop |
|---|---|
| ![Gas Can, Wheee Disc and Basketball on the gear page of the gun shop, the basketball for $20](docs/images/gas-can-basketball-shop.png) | ![Football, Mini Football and Volleyball on the gear page of the gun shop, the mini football for $25](docs/images/footballs-shop.png) |

| Baseball Bat and Aluminum Bat in the gun shop | Machete and Pool Cue in the gun shop |
|---|---|
| ![Baton, Baseball Bat and Aluminum Bat on the melee page of the gun shop](docs/images/bats-shop.png) | ![Aluminum Bat, Machete and Pool Cue on the melee page of the gun shop](docs/images/machete-shop.png) |

| Flare Gun in the gun shop | Flare Gun stats |
|---|---|
| ![Flare Gun in the gun shop for $375](docs/images/flare-gun-shop.png) | ![Damage, accuracy, handling and range of the Flare Gun](docs/images/flare-gun-stats.png) |

| Flare Gun ammo, 18 of 18 owned | Coil Shocker in the weapon wheel, 12 + 24 rounds |
|---|---|
| ![Flare Gun ammo in the shop for $50](docs/images/flare-gun-ammo.png) | ![Coil Shocker in the weapon wheel with 12 rounds loaded and 24 in reserve](docs/images/coil-shocker-wheel.webp) |

| Coil Shocker in the gun shop | Coil Shocker stats |
|---|---|
| ![Coil Shocker in the gun shop for $450](docs/images/coil-shocker-shop.png) | ![Damage, accuracy, handling and range of the Coil Shocker](docs/images/coil-shocker-stats.png) |

The screenshots show the German version of the game. Those of the Coil Shocker were taken with the predecessor.

## <img src="docs/icons/requirements.svg" alt="" width="22"> Requirements

- GTA VI **1.0.2.1** on PC, offline. On any other game build the plugin switches itself off.
- **[VISE](https://github.com/letilav0/VISE) on Windows, required.** It loads the mod and has to work before you install it. Some runners already include it. Tested with VISE **0.9.10** on Anachronic 1.0.3. A user confirmed it with VISE 1.2.1 on Tequila 0.8.2. 1.4.0 was tested on Suspect 3.2.1, and a user tested its pre-release with VISE 1.2.0 on VODKA 0.9.2 beside Leonida Outfitters. Other versions and runners are untested.

## <img src="docs/icons/install.svg" alt="" width="22"> Install

1. Install [VISE](https://github.com/letilav0/VISE) if your runner does not include it. Start the game once: a `vise.log` next to your runner's `.exe` shows that it works.
2. Close the game. Remove Coil Shocker Shop if you have it.
3. Download the ZIP from [Releases](https://github.com/Solilord/special-weapons-buyable/releases) and copy `special-weapons-buyable.asi` and `special-weapons-buyable.ini` into VISE's **`plugins`** folder.
4. Start the game and visit a gun shop.

**`plugins`, not `mods`.** The right folder sits next to your runner's `.exe` and already contains files such as `vise-menu.asi`. With Larp More Better and Anachronic it is `bin\plugins`:

```
bin\
  larp.exe
  vise.ini
  plugins\
    vise-menu.asi
    special-weapons-buyable.asi   <- here
    special-weapons-buyable.ini   <- here
```

To check it, open `vise.log` next to the `.exe` after the game has started. It should say `loaded plugin 'special-weapons-buyable.asi'`.

## <img src="docs/icons/settings.svg" alt="" width="22"> Settings

Open `special-weapons-buyable.ini` with a text editor and restart the game after a change. Each weapon has its own section.

| Setting | Used by | Meaning |
|---|---|---|
| `enabled` | all weapons | 1 = sold in the gun shop, 0 = off |
| `price` | all weapons | price of the weapon, for Molotov and Flash Grenade the price per piece |
| `ammo_pack` | Coil Shocker, Flare Gun, Homing Launcher, Speargun, Gas Can, non-lethal ammo | rounds per pack, from 1 up to the game's own carry limit |
| `ammo_price` | the same | price per pack. For the Gas Can 1000 is a full can |
| `ammo_max` | Coil Shocker, Flare Gun, Homing Launcher, Speargun, Molotov, Flash Grenade, non-lethal ammo | most you can carry, from the game's own limit up to 9999 |
| `ammo_name` | all with ammo | name in the shop, used only if the game has none. Empty = own name in the language of the game |
| `stowable` | melee weapons, golf clubs, Tennis Racket, Gas Can, Wheee Disc, balls | 1 = put away like a knife, 0 = dropped as the game does it |
| `name` | golf clubs | name in the shop, the game calls them all the same. Empty = own name in the language of the game |
| `carry` | section `[melee]` | how many melee weapons you can carry, 1 to 10. 1 = as in the game, also in the weapon locker |

The section `[max_ammo]` is for the game's own weapons and off by default, see [Carry more ammo](#carry-more-ammo-new). The section `[adrenaline]` has `enabled` and `price` and is off by default too, see [Adrenaline in the stores](#adrenaline-in-the-stores-new).

The other sections are `[coil_shocker]`, `[flare_gun]`, `[molotov]`, `[flash_grenade]`, `[homing_launcher]`, `[speargun]`, `[melee]`, `[baseball_bat]`, `[aluminum_bat]`, `[machete]`, `[pool_cue]`, `[driver]`, `[iron]`, `[wedge]`, `[putter]`, `[mini_putter]`, `[tennis_racket]`, `[gas_can]`, `[wheee_disc]`, `[basketball]`, `[football]`, `[mini_football]`, `[volleyball]`, `[rubber_pistol_ammo]`, `[rubber_rifle_ammo]`, `[soft_shotgun_ammo]` and `[soft_sniper_ammo]`. The defaults are in the file.

**Updating from an older version:** your old `.ini` still works, missing sections use the defaults. To change the new ammo, take the new file and enter your own values again.

## <img src="docs/icons/limits.svg" alt="" width="22"> Known limits

- The weapons of this mod cannot be customized in the shop.
- **Homing Launcher:** the game has no name of its own for it, so the shop may show it with the name of the normal RPG. You can tell it by the price. Refill it at the launcher itself, homing rockets are not on the ammo page. On foot it picks its targets on its own and you cannot switch between them; that is how the game does it.
- **Speargun:** the game treats it as diving gear and can take it away, for example when you get into a vehicle in the diving suit.
- **Golf clubs:** you can place and hit a ball only once. The cause is not known.
- **3D model in the shop:** the shop shows only the picture of the Coil Shocker, because the weapon is missing from the game's list of shop models. The Speargun, Machete, Pool Cue, golf clubs and Tennis Racket are missing there too, so expect the same.
- Some ammo borrows the box of another kind, so the print on the box may not match.
- Most gun shops of the game do not sell RPG, grenade launchers, machine guns and their ammo. That is not caused by this mod.
- Not every gun shop has been tested.
- A short stutter can occur while the game loads.
- At the trunk of a car, the weapon wheel cannot put a melee weapon into the car. Use the weapon locker for that.
- With `carry=5`, the weapon locker took six melee weapons in a test. The weapon wheel has room for six.
- **[vi-ammo-capacity](https://github.com/Nereziel/vi-ammo-capacity)** sets ammo limits as well. Use only one of the two mods.
- Without the mod, the game's own carry limits apply again. Ammo above them is then lost when a save is loaded, and you may lose melee weapons beyond the first and the gas can.

## <img src="docs/icons/uninstall.svg" alt="" width="22"> Uninstall

Close the game and delete `special-weapons-buyable.asi` and `special-weapons-buyable.ini` from the `plugins` folder. The mod does not edit save files itself. The game does save the weapons and ammo you bought, and that these items are unlocked; how a save with them behaves without the mod is otherwise untested.

## <img src="docs/icons/problems.svg" alt="" width="22"> Problems

First look into `vise.log` next to your runner's `.exe`. Lines with `[SpecialWeapons]` come from this mod and say why something does not work:

| In the log | Meaning | What to do |
|---|---|---|
| no line with `[SpecialWeapons]` | VISE did not load the mod | check the [folder](#-install) and that VISE works |
| `inactive: ... update VISE` | your VISE is too old or cannot set hooks | update VISE |
| `inactive: delete ...` | a predecessor is still installed | delete the files it names |
| `stopped: other game build` | not GTA VI 1.0.2.1 | the mod does not support this version |
| `stopped: hook refused (already_registered)` | another mod uses the same place in the game | remove other mods one by one to find it |
| `stopped: ...` with another reason | something in the game looks different, often because of another mod | try it without other mods |
| `hook at image+0x58a5df0 refused` and `using the second` | another mod uses the first place for the ammo limits, this mod takes its second one | nothing, the limits still work |
| `still waiting for ...` | the game's data did not arrive after about two minutes | try it without other mods |
| `vi-ammo-capacity.asi is installed too` | both mods set ammo limits | keep only one of them |
| `carry limit left alone` or `taken back` | the limit of this ammo stays as it is, probably because of another mod | remove the other ammo mod |
| `... ignored, allowed is ...` | a value in the `.ini` is out of range | correct it |

If that does not help, please use the [problem report form](https://github.com/Solilord/special-weapons-buyable/issues/new?template=problem.yml). It asks for your runner, the versions and the whole `vise.log`. Check the log for personal paths before you post it.

## <img src="docs/icons/build.svg" alt="" width="22"> Build

Run `build.cmd` with Visual Studio 2022 (C++ x64 tools). The result is in `build\`. `build.cmd test` also builds and runs the offline tests against a simulated game memory; they do not need the game.

## Changelog

### 1.4.1

**Adrenaline in the stores.** You can now buy it next to Zombix. Suggested and tested by [mbilala13](https://github.com/mbilala13) ([issue 5](https://github.com/Solilord/special-weapons-buyable/issues/5)).

**New**

- **Adrenaline in convenience stores, gas stations and liquor stores**, next to Zombix, for $8. That is the price the game itself has for it. You can carry 3, as in the game
- **Off by default.** Nothing changes until you set `enabled=1` in the new section `[adrenaline]` and restart the game. There you can also change the price

An old `.ini` still works. To switch Adrenaline on, add the section `[adrenaline]` to it or take the new file.

### 1.4.0

**Carry more ammo.** You can now raise the ammo limits of the game's own weapons, up to 9999 each. Suggested and tested by [mbilala13](https://github.com/mbilala13) ([issue 4](https://github.com/Solilord/special-weapons-buyable/issues/4)).

**New**

- New section `[max_ammo]` in the settings: most ammo you can carry for pistols, revolvers, SMGs, shotguns, assault, marksman, sniper and small game rifles, machine guns, grenade launcher, RPG, grenades and sticky bombs
- **Off by default.** For weapons that this mod does not sell, nothing changes until you set `enabled=1`. The values in the file are the game's own
- Do not use it together with [vi-ammo-capacity](https://github.com/Nereziel/vi-ammo-capacity). Both mods set ammo limits, use only one of them

**Fixed**

- **Melee weapons no longer vanish from the weapon wheel at a car.** With several melee weapons, closing the wheel next to a car put all but one into the trunk. They now stay with you. To put one away, use the weapon locker
- **Ammo is no longer cut down to the game's own limits when a save is loaded beside some other mods**, for example Leonida Outfitters or Parq. Ammo that was already cut down and saved does not come back: load an older save or buy it again
- **Much shorter stutter when the mod sets itself up**, about 0.2 instead of 1.5 seconds in a test. The game takes about that much longer to start instead

**Also**

- `ammo_max` of this mod's weapons now goes up to 9999 instead of 999
- Rubber Pistol Ammo also works in the **Girardi ES18**. It always did, but the list of weapons did not say so. Found by mbilala13
- `vise.log` now says more clearly why the mod is off or something is missing, and what to do: VISE too old, another mod at the same place in the game, `vi-ammo-capacity` installed too, `.ini` missing or a value out of range

An old `.ini` still works. To raise the limits of the game's own weapons, take the new file and enter your own values again.

### 1.3.0

**Non-lethal ammo.** Take enemies down without killing them, with ammo from the gun shop and the game's own switch in the weapon wheel.

**New in the gun shop: four kinds of non-lethal ammo**

| Ammo | Works only in | Price | You can carry |
|---|---|---|---|
| **Rubber Pistol Ammo** | Scorpio Nipper .38, Girardi ES9, Klose K17, Klose K17 MCD | 50 rounds for $36 | 100 |
| **Rubber Assault Rifle Ammo** | Duke 556 | 30 rounds for $32 | 300 |
| **Non-Lethal Shotgun Ammo** | Fortune & Son Moreland 850, Fortune & Son Gorse 425 | 10 shells for $22 | 100 |
| **Sniper Rifle Non-Lethal Ammo** | Fortune & Son Laird 350 | 20 rounds for $45 | 80 |

**How to switch**

1. Buy the ammo on the ammo page of the gun shop. You need one of the weapons listed for it.
2. Open the weapon wheel and select that weapon.
3. **Hold X (PlayStation), A (Xbox) or Shift (keyboard)** to open the modify menu of the weapon.
4. **Press the same button** to switch between non-lethal and lethal ammo.

**Good to know**

- **Blue ammo counter = non-lethal, white = lethal.** This applies to the weapon wheel and the counter at the top right. In the weapon wheel at the trunk of a car the counter stays white
- Enemies are knocked out instead of killed
- When the non-lethal ammo runs out, the weapon goes back to normal ammo on its own
- Other weapons cannot load this ammo and do not offer the switch. The weapon names above come from the game's data; not every single one was tried
- The switch is the game's own, the mod adds no button of its own. It works with a controller and with the keyboard, both tested

**Also**

- Names that come from this mod now follow the language of the game, for example those of the golf clubs. A name you set yourself in the `.ini` still wins
- Coil Shocker and Flare Gun ammo now show a 3D model in the shop. They borrow it from pistol and shotgun ammo
- Each kind of ammo has its own section in the settings and can be switched off. An old `.ini` still works, missing sections use the defaults

### 1.2.0

Twelve more weapons, and a fix for melee weapons lost after a restart.

**New in the gun shop**

- On the melee page: **Golf Driver**, **Golf Iron**, **Golf Wedge** and **Golf Putter** for $150 each, **Mini Golf Putter** $50 and **Tennis Racket** $15
- On the gear page: **Gas Can** $25, **Wheee Disc** $25, **Basketball** $20, **Football** $15, **Mini Football** $25 and **Volleyball** $15
- The Gas Can comes full, is refilled at the can itself in the shop and shows how much fuel is left
- All of them can be put away; the game itself drops them (`stowable`)
- The game calls every golf club the same, so each has its own name (`name`)

**Fixed**

- Bats, machete and pool cue could be gone after a full restart of the game. They now stay. Weapons that were already lost do not come back

**Also**

- Golf clubs and Tennis Racket are in the weapon locker too. The locker has no page for the gear
- Each new weapon has its own section in the settings and can be switched off. An old `.ini` still works, missing sections use the defaults

### 1.1.1

- Fixed: on runners with a larger game image, such as Tequila, the mod switched itself off and no weapons appeared in the shop. Reported by [cobravenum898](https://github.com/cobravenum898), who also confirmed the fix on Tequila 0.8.2 ([issue 1](https://github.com/Solilord/special-weapons-buyable/issues/1))
- Fixed: the shop could offer the Coil Shocker and the Flare Gun again after you put them away. Found and fixed by [JGtm](https://github.com/JGtm) ([issue 2](https://github.com/Solilord/special-weapons-buyable/issues/2), [pull request 3](https://github.com/Solilord/special-weapons-buyable/pull/3))
- If the mod switches itself off because of another game build, `vise.log` now says what it found

### 1.1.0

Eight more weapons, and melee weapons you can really keep.

**New in the gun shop**

- **Homing Launcher**, $22,000. It fires homing rockets only, $400 each
- **Speargun**, $150, with spears for $3 each
- **Molotov**, $75 each, and **Flash Grenade**, $30 each, on the page with the grenades
- **Baseball Bat** $50, **Aluminum Bat** $25, **Machete** $50 and **Pool Cue** $50

**Melee weapons**

- Bats, machete and pool cue can be put away like a knife. The game itself drops them (`stowable`)
- Carry several melee weapons at once and switch between them in the weapon wheel. The game itself allows one (`carry` in `[melee]`). This also applies to knives and the other melee weapons of the game
- The weapon locker lets you equip and unequip melee weapons one by one. Before, choosing one put down all others

**Also**

- Speargun, Homing Launcher, Machete and Pool Cue are added to the weapon locker. The other new weapons are there already
- Each new weapon has its own section in the settings and can be switched off. An old `.ini` still works, missing sections use the defaults
- Homing rockets are sold one by one for $400 instead of five for $25, the game's placeholder price

### 1.0.2

- New: if an old plugin (`coil-shocker.asi` or `flare-gun.asi`) is still in the `plugins` folder, a notice in the game shows the full path of the file to delete. It shows for about a minute. Before, only `vise.log` said why this mod was switched off

### 1.0.1

- The Flare Gun now also appears in the weapon locker
- Fixed: after a full restart of the game, ammo was cut down to the game's own limits (12 and 6 rounds). The higher carry limits are now in place before the save is loaded

Ammo that was already cut down and saved does not come back. Load an older save or buy it again.

### 1.0.0

Never released publicly. Successor of [Coil Shocker Shop](https://github.com/Solilord/coil-shocker-shop) 0.9.0.

- Coil Shocker and Flare Gun in one plugin, with ammo for both
- Each weapon has its own section in the settings and can be switched off
- New file names: `special-weapons-buyable.asi` and `special-weapons-buyable.ini`

### 0.9.0 (beta)

Released as [Coil Shocker Shop](https://github.com/Solilord/coil-shocker-shop/releases/tag/v0.9.0).

- First public version: Coil Shocker and its ammo in the gun shop

## <img src="docs/icons/support.svg" alt="" width="22"> Support

The mod is free. If you like it, you can buy me a coffee:

[![Support me on Ko-fi](docs/icons/ko-fi.svg)](https://ko-fi.com/solilord)

## License

[MIT](LICENSE). `sdk/vise.h` comes from [VISE](https://github.com/letilav0/VISE) by letilav0, also [MIT](sdk/LICENSE-VISE.txt).
