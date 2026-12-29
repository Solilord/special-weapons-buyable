# Changelog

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

- Fixed: on runners with a larger game image, such as Tequila, the mod switched itself off and no weapons appeared in the shop. Confirmed by a user on Tequila 0.8.2
- Fixed: the shop could offer the Coil Shocker and the Flare Gun again after you put them away. Found and fixed by JGtm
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
