# Changelog

## 1.4.1

**Adrenaline in the stores.** You can now buy it next to Zombix. Suggested and tested by [mbilala13](https://github.com/mbilala13) ([issue 5](https://github.com/Solilord/special-weapons-buyable/issues/5)).

**New**

- **Adrenaline in convenience stores, gas stations and liquor stores**, next to Zombix, for $8. That is the price the game itself has for it. You can carry 3, as in the game
- **Off by default.** Nothing changes until you set `enabled=1` in the new section `[adrenaline]` and restart the game. There you can also change the price

An old `.ini` still works. To switch Adrenaline on, add the section `[adrenaline]` to it or take the new file.

## 1.4.0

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

## 1.3.0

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

## 1.2.0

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

## 1.1.1

- Fixed: on runners with a larger game image, such as Tequila, the mod switched itself off and no weapons appeared in the shop. Reported by [cobravenum898](https://github.com/cobravenum898), who also confirmed the fix on Tequila 0.8.2 ([issue 1](https://github.com/Solilord/special-weapons-buyable/issues/1))
- Fixed: the shop could offer the Coil Shocker and the Flare Gun again after you put them away. Found and fixed by [JGtm](https://github.com/JGtm) ([issue 2](https://github.com/Solilord/special-weapons-buyable/issues/2), [pull request 3](https://github.com/Solilord/special-weapons-buyable/pull/3))
- If the mod switches itself off because of another game build, `vise.log` now says what it found

## 1.1.0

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

## 1.0.2

- New: if an old plugin (`coil-shocker.asi` or `flare-gun.asi`) is still in the `plugins` folder, a notice in the game shows the full path of the file to delete. It shows for about a minute. Before, only `vise.log` said why this mod was switched off

## 1.0.1

- The Flare Gun now also appears in the weapon locker
- Fixed: after a full restart of the game, ammo was cut down to the game's own limits (12 and 6 rounds). The higher carry limits are now in place before the save is loaded

Ammo that was already cut down and saved does not come back. Load an older save or buy it again.

## 1.0.0

Never released publicly. Successor of [Coil Shocker Shop](https://github.com/Solilord/coil-shocker-shop) 0.9.0.

- Coil Shocker and Flare Gun in one plugin, with ammo for both
- Each weapon has its own section in the settings and can be switched off
- New file names: `special-weapons-buyable.asi` and `special-weapons-buyable.ini`

## 0.9.0 (beta)

Released as [Coil Shocker Shop](https://github.com/Solilord/coil-shocker-shop/releases/tag/v0.9.0).

- First public version: Coil Shocker and its ammo in the gun shop
