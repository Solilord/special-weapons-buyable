// Special Weapons Buyable - sells special weapons in GTA VI's own gun shop (1.0.2.1).
//
// Successor of the Coil Shocker Shop; one plugin, one set of hooks, one table of weapons (see `weapons`).
// These weapons exist in the game, but the shops do not offer them. For each one:
//
// - root:   the shop asks for a new weapon's root component and checks that. These weapons have none (0),
//           which reads as "sold out". While one is not owned the answer is the weapon's own hash.
// - owned:  the shop finds an owned weapon by its root component inside it. For an owned one of ours that
//           search gets an entry, so the check mark shows. Nothing is written to the inventory.
// - weapon: unlock flags, price, source list and pistol page.
// - ammo:   prices like revolver ammo's (free cost for the gift with a new weapon, shop cost for refills),
//           a higher carry limit, and a place on the ammo page. The limit is raised while the game puts its item
//           database in place: a save loaded at game start is cut down to the limit, before any tick runs.
// - locker: a line in the weapon locker's own menu, where the game lists the Coil Shocker but not the Flare Gun.
// - thrown: the shop sells grenades as single pieces of ammo on a page of their own and buys the weapon itself
//           for the first one. Both need the unlock flags and the same price, the ammo a line there; the locker has them.
// - launchers: these have a root component of their own, so no answers are changed for them. The shop reads price and
//           lock from the root, so it gets the same price and unlock flags as the weapon. They have their own pages.
//           The homing launcher is an RPG that takes both rockets, and only the homing ones steer. The shop hears that they are
//           its ammo, and nothing else is loaded; the game starts it that way too where it hands the weapon out.
// - melee: like the launchers, without ammo. The locker keeps them on a page of its own. The game treats bats and the like
//           as things only held in the hand and drops them; they get the baton's carry slot instead. One melee weapon
//           is the most the player's inventory takes; that number is raised too. Choosing one in the locker puts
//           down all others first, if the script hears that it is a melee weapon; right there it hears no. The weapon wheel at a car does so too, see carDetour().
// - sports things and tools: no root component. The basketball names one that its own purchase does not contain, so it
//           is handled like the others. All but the binoculars get the baton's carry slot: with the binoculars' slot, new
//           ones stay unequipped beside binoculars. The gas can has fuel, which is ammo without a price in the game, and
//           a new weapon comes with some. The game calls every golf club the same, so they get names. The gas can, the
//           disc and the balls are on the shop's gear page; the locker has no page for those.
// - adrenaline: no weapon and off unless the .ini switches it on. Convenience stores have a menu of their own, and the game has
//           a price for adrenaline, just no line for it there. It gets one right behind Zombix, and none of the hooks.
// Only game memory is changed, never a save or a game file. The game itself saves what the player owns and which items
// are unlocked, so an unlock stays in a save made afterwards.
//
// The hooks sit on the inner functions behind four native handlers; only those handlers call them.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <intrin.h>
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "vise.h"

namespace {
// Releases have a number only. Test builds keep the last release's number and count up: "1.1.0 build 1".
constexpr const char* kVersion = "1.4.1";

constexpr uint32_t kPistol = 0xA0F6D6A7, kPistolRoot = 0xB4728725, kW10 = 0x241C85A2, kW10Root = 0xD01BFE8C;
constexpr uint32_t kTemplate = 0x64356159 /* ammo_revolver */, kCostFree = 0x3B79583B, kCostShop = 0xC96FEC6B, kCash = 0x7C407083;
constexpr uint32_t kGunSet = 0x15812A9B, kLockerSet = 0xE7D23526, kAmmoNode = 0x2F9051DA, kPistolNode = 0xF9E83DE3, kThrownNode = 0x57A3A0FA, kLauncherNode = 0xCDF8ECAA, kLauncherAmmoNode = 0x2BA14635, kMeleeNode = 0x44A9EE34, kLockerMeleeNode = 0x127D5DA2, kGearNode = 0x2C411649, kItemTag = 0xD3B360C4;
constexpr uint32_t kStoreSet = 0x926C187C, kPocketNode = 0x324D1FFB, kZombix = 0x2D06662E;  // convenience stores: consumable_pocket_pills_001 and its page
constexpr uint32_t kPistolAmmo = 0x743D4F54, kRifleAmmo = 0x0D05319F, kShotgunAmmo = 0x90083D3B, kSniperAmmo = 0x4C98087B;
constexpr int kLoadTries = 8;
constexpr uint32_t kGrenade = 0x2144350E;  // ammo_thrown_grenade, on the thrown page from the start
constexpr uint32_t kRpg = 0x1FEF3CBD, kRpgAmmo = 0x96A68870;  // the same for the launcher pages
constexpr uint32_t kSlotName = 0x621B30ED, kSlotHand = 0xE2E6A20D, kSlotMelee = 0x3B8F078A;  // an attribute of weapon types
constexpr uint32_t kBaton = 0x304358ED;                          // and the melee pages
constexpr uint32_t kAmmoBag = 0xBFD0C5C4;                        // consumable_pocket_ammo_bag_001, and the gear page
constexpr uint32_t kBinoculars = 0xA120AF7B;
constexpr uint32_t kAmmoSlot = 0xB0117842, kNoSlot = 0xA1212100;
constexpr uint8_t kUnlockMask = 0x0E;
constexpr uint64_t kEntryGuid[2] = {0x5350454357504E00ull, 0x4B434F484F4F5453ull};  // + weapon number

constexpr uint64_t kImageSize = 184995840;
constexpr uint32_t kImageStamp = 0x6AF783D4;
constexpr uintptr_t kCostDb = 0x0ABB9AA8, kMenuDb = 0x0ABB8E50, kUnlockDb = 0x0A922F90, kItemDb = 0x0ABB75A0, kAlloc = 0x04D9C140;
constexpr uint64_t kRootRva = 0x04AB3470, kCountRva = 0x03EA83F0, kEntryRva = 0x03EA8280,
                   kInUseRva = 0x03EA7A50, kGetRva = 0x03EA7E90, kMountRva = 0x058A5DF0, kSettleRva = 0x058A5EB0 /* called by the mount function only, at its end */, kAmmoOfRva = 0x04AB2EC0,
                   kSpecRva = 0x00081790 /* called by the root function, see kRootHead */, kInventoryRva = 0x00B44D50, kIsMeleeRva = 0x04A8B250, kSelectionRva = 0x04A8B730, kIsToolRva = 0x04A8AF50, kGroupRva = 0x04A87C60, kCarriedInRva = 0x04A87CC0, kFitsRva = 0x01614B50, kCarRva = 0x044C2650;
constexpr uintptr_t kInventories = 0x0A922BD8;  // all inventories, by number
// The game asks at these places whether a weapon that is already the player's may stay: when one is added, when the ones
// from a save are given, when a stored one is taken along. "No" there means it is gone. Returns of the calls to kFitsRva.
constexpr uintptr_t kKeepSites[] = {0x00FD0FE3, 0x02EE4B14, 0x02EC7E74};
constexpr uint32_t kGunSlot = 0x7A78C04D, kWeaponHolder = 0x7A2BBA25;  // where the shop puts what it sells, and in whose inventory entry
constexpr uintptr_t kItemLoader = 0x0ABB6950;  // its database pointer, at +0xC50, is kItemDb

constexpr uint64_t N_ROOT = 0x2E5B68EBD9A750A6ull, N_VALID = 0x77CCC02E92A2AE4Eull, N_AMMO_OF = 0x70CEED7D1368EFE5ull,
    N_INFO = 0x4023EC4D016F5443ull, N_COSTS = 0x6D2FBEBBFE02252Cull, N_VISIBLE = 0x8A50F6947A775EB4ull,
    N_UNLOCKED = 0x49FBF18A3B499F38ull, N_FORSALE = 0xF79734D90E203BC7ull, N_LISTED = 0xD790C2F4B1F419C5ull,
    N_LABEL = 0x8BA6C1B45C849525ull, N_TEXT_SET = 0x5649534554585354ull, N_PED = 0x6471F11FF69D8A77ull,
    N_HAS = 0x770BD74372134FD0ull, N_AMMO = 0xAA86B93EC62DDFCEull, N_SLOT_MAX = 0x1D895AB517F1AF41ull, N_MAY_HOLD = 0xA88BD51A7A9006D3ull,
    N_INVENTORY = 0x5C09919CEC2DCB5Dull, N_FIND = 0xAAD84E6D43647EEBull, N_LOADED = 0xA9A929595062E985ull, N_LOAD = 0xADC7CC1D3363BC6Cull,
    N_CLIP = 0x15769D055C723003ull, N_COST_SET = 0x5649534549435354ull /* VISE */,
    N_LANGUAGE = 0x397CA033246E825Aull, N_MODEL = 0xF848F103C6D37271ull;

struct Header { uintptr_t ptr; uint16_t count, cap; uint32_t rest; };
struct Cost { uint32_t key, pad; uint64_t a, b; Header variants; };
struct Variant { uint32_t id, pack, kind, pad; Header currencies, unlocks; };
struct Currency { uint32_t id, amount; };
struct SourceRow { uint32_t key, node; };
struct MenuRow { uint32_t key, tag, flags, presentation, other, group; };
struct SlotLimit { int64_t max; uint32_t slot, pad; };
struct UnlockRow { uint32_t key, pad; uintptr_t value; };
struct UnlockTable { uint32_t slots, count; uintptr_t rows; };
struct ItemData { uint64_t guid[2]; uint32_t item; uint8_t parent[16]; uint32_t slot, equipped, pad; uint64_t f30; uint32_t quantity, f3C; };
static_assert(sizeof(Header) == 16 && sizeof(Cost) == 0x28 && sizeof(Variant) == 0x30 && sizeof(MenuRow) == 24 && sizeof(SlotLimit) == 16);
static_assert(sizeof(ItemData) == 64 && offsetof(ItemData, item) == 0x10 && offsetof(ItemData, slot) == 0x24 && offsetof(ItemData, quantity) == 0x38);

// One line per weapon. stock* is what the game itself has; anything else there switches that weapon off.
// A stock price of 0 means the game has no price record and one is made.
struct Weapon {
    const char *name, *section;
    uint32_t key, ammo /* 0: none */, stockPrice, stockAmmoPrice, stockMax;
    uint32_t price, pack, ammoPrice, maxAmmo;  // defaults, the .ini overrides them
    char label[64];                            // ammo name, used only when the game has none; without ammo the name of the weapon
    bool thrown = false;                       // sold as single pieces of its ammo; price follows ammoPrice, pack is not used
    uint32_t root = 0;                         // the weapon's own root component, 0 when the game has none
    uint32_t gunNode = kPistolNode, ammoNode = kAmmoNode /* 0: no line of its own */, stockPack = 1;
    uint32_t fires = 0;                        // what the game loads it with instead of `ammo`; that item stays as it is
    uint32_t lockerNode = gunNode;
    bool stow = lockerNode == kLockerMeleeNode;  // put away like the baton; false: as the game does it
    bool bareRoot = false;                       // `root` is never part of the item itself, so the answers are needed
    uint32_t category = 0;                       // set when this category of the game lacks the slot the shop puts weapons in
    uint32_t normal = 0;                         // set for ammo without a weapon of its own (`key` is the ammo): what those weapons load otherwise
    bool stockFree = false;                      // the game has a free cost for the ammo already, of one pack
    uintptr_t modelDb = 0;
    bool named = false, ownText = false;         // a name from the .ini; this mod has set the text
    bool stowable = stow, stowLogged = false;
    bool on = true, limitOff = false, textDone = false, ammoOk = false;
    uintptr_t weaponCostDb = 0, rootCostDb = 0, ammoCostDb = 0, limitDb = 0, slotDb = 0;
    int owned = -1, lastAmmo = -1, loadTries = 0, limitTries = 0;
    bool loadLogged = false, refusedLogged = false, awayLogged = false;
    std::atomic<bool> sell{false};
    uintptr_t limitAt = 0;  // where the raised limit is; written before earlyDb when the game's loader did it
    std::atomic<uintptr_t> earlyDb{0};
};
Weapon weapons[] = {
    // weaponspec_special_stungun_default, ammo_special_stun
    {"Coil Shocker", "coil_shocker", 0xF591E1D5, 0x7EE6CAA1, 0, 0, 12, 450, 4, 20, 36, "Coil Shocker Cartridges"},
    // weaponspec_special_flaregun_default, ammo_special_flare
    {"Flare Gun", "flare_gun", 0xCECD88AB, 0x171F0CF9, 375, 50, 6, 375, 1, 50, 18, "Flares"},
    // weaponspec_thrown_molotov_default, ammo_molotov
    {"Molotov", "molotov", 0x517AB3F0, 0x5633F9D5, 75, 75, 5, 75, 1, 75, 5, "Molotovs", true, 0, kPistolNode, kThrownNode},
    // weaponspec_thrown_flashbang_default, ammo_thrown_flashbang
    {"Flash Grenade", "flash_grenade", 0x82ACE2D4, 0x9AAA64AC, 150, 30, 5, 30, 1, 30, 5, "Flash Grenades", true, 0, kPistolNode, kThrownNode},
    // weaponspec_launched_rpg_homing: the game loads ammo_launched_rpg by default. ammo_launched_homing is in the shop from the start, five for $25
    {"Homing Launcher", "homing_launcher", 0x5DDF8E20, 0x67E45803, 25, 25, 5, 22000, 1, 400, 5, "Homing Rockets", false, 0x9021A6C9, kLauncherNode, kLauncherAmmoNode, 5, kRpgAmmo},
    // weaponspec_launched_speargun_default, ammo_launched_spear
    {"Speargun", "speargun", 0x9C7767FE, 0x785B097B, 150, 15, 10, 150, 1, 3, 10, "Spears", false, 0x96642AD7, kLauncherNode, kLauncherAmmoNode, 5},
    // weaponspec_melee_bat_default, _bat_metal, machete, pool cue: stock price, price
    {"Baseball Bat", "baseball_bat", 0x29E48687, 0, 50, 0, 0, 50, 0, 0, 0, "", false, 0x9AFD79FB, kMeleeNode, 0, 0, 0, kLockerMeleeNode},
    {"Aluminum Bat", "aluminum_bat", 0xA856495A, 0, 25, 0, 0, 25, 0, 0, 0, "", false, 0x35403F5D, kMeleeNode, 0, 0, 0, kLockerMeleeNode},
    {"Machete", "machete", 0xED6E6008, 0, 50, 0, 0, 50, 0, 0, 0, "", false, 0x9C7E66A5, kMeleeNode, 0, 0, 0, kLockerMeleeNode},
    {"Pool Cue", "pool_cue", 0x25DCBACC, 0, 50, 0, 0, 50, 0, 0, 0, "", false, 0x45684902, kMeleeNode, 0, 0, 0, kLockerMeleeNode},
    // weaponspec_sports_*: the clubs share one weapon type, so one that can be put away takes the slot along for all
    {"Golf Driver", "driver", 0x0208AC5F, 0, 150, 0, 0, 150, 0, 0, 0, "Golf Driver", false, 0, kMeleeNode, 0, 0, 0, kLockerMeleeNode},
    {"Golf Iron", "iron", 0x2B14D923, 0, 150, 0, 0, 150, 0, 0, 0, "Golf Iron", false, 0, kMeleeNode, 0, 0, 0, kLockerMeleeNode},
    {"Golf Wedge", "wedge", 0x6D3C24F6, 0, 150, 0, 0, 150, 0, 0, 0, "Golf Wedge", false, 0, kMeleeNode, 0, 0, 0, kLockerMeleeNode},
    {"Putter", "putter", 0x1D1EABBB, 0, 150, 0, 0, 150, 0, 0, 0, "Golf Putter", false, 0, kMeleeNode, 0, 0, 0, kLockerMeleeNode},
    {"Mini Putter", "mini_putter", 0x74FBF8D2, 0, 50, 0, 0, 50, 0, 0, 0, "Mini Golf Putter", false, 0, kMeleeNode, 0, 0, 0, kLockerMeleeNode},
    {"Tennis Racket", "tennis_racket", 0x7B806ACE, 0, 15, 0, 0, 15, 0, 0, 0, "", false, 0, kMeleeNode, 0, 0, 0, kLockerMeleeNode},
    // Gear page. The can's fuel has no price in the game either; three packs of it come with a new can. The mini football has no price in the game.
    {"Gas Can", "gas_can", 0xA2FB1CAE, 0x7E2CAA45, 25, 0, 1000, 25, 333, 5, 1000, "Gasoline", false, 0, kGearNode, 0 /* refilled at the can itself */, 1, 0, 0, true, false, 0x26CEFF83},
    {"Wheee Disc", "wheee_disc", 0x48281305, 0, 25, 0, 0, 25, 0, 0, 0, "", false, 0, kGearNode, 0, 0, 0, 0, true},
    {"Basketball", "basketball", 0x665A20B5, 0, 20, 0, 0, 20, 0, 0, 0, "", false, 0x17B61137, kGearNode, 0, 0, 0, 0, true, true},
    {"Football", "football", 0x300AEA9F, 0, 15, 0, 0, 15, 0, 0, 0, "", false, 0, kGearNode, 0, 0, 0, 0, true},
    {"Mini Football", "mini_football", 0x9BFBEA47, 0, 0, 0, 0, 25, 0, 0, 0, "", false, 0, kGearNode, 0, 0, 0, 0, true},
    {"Volleyball", "volleyball", 0xC35C9BF1, 0, 15, 0, 0, 15, 0, 0, 0, "", false, 0, kGearNode, 0, 0, 0, 0, true},
    // Non-lethal ammo of the civilian, military and polymer pistols; no shop of the game lists it. The game itself does the
    // rest: the player switches in the modify menu of the weapon wheel, and normal ammo comes back when it runs out.
    {"Rubber Pistol Ammo", "rubber_pistol_ammo", 0xC2A7045A, 0xC2A7045A, 0, 36, 100, 0, 50, 36, 100, "Rubber Pistol Ammo", false, 0, kPistolNode, kAmmoNode, 50, 0, 0, false, false, 0, kPistolAmmo},
    // The same for one weapon each: carbine, pump-action shotgun and country sniper rifle.
    {"Rubber Rifle Ammo", "rubber_rifle_ammo", 0x30240037, 0x30240037, 0, 32, 300, 0, 30, 32, 300, "Rubber Assault Rifle Ammo", false, 0, kPistolNode, kAmmoNode, 30, 0, 0, false, false, 0, kRifleAmmo},
    {"Non-Lethal Shotgun Ammo", "soft_shotgun_ammo", 0x3DF292D0, 0x3DF292D0, 0, 22, 100, 0, 10, 22, 100, "Non-Lethal Shotgun Ammo", false, 0, kPistolNode, kAmmoNode, 10, 0, 0, false, false, 0, kShotgunAmmo},
    {"Non-Lethal Sniper Ammo", "soft_sniper_ammo", 0x8328416B, 0x8328416B, 0, 45, 80, 0, 20, 45, 80, "Non-Lethal Sniper Ammo", false, 0, kPistolNode, kAmmoNode, 20, 0, 0, false, false, 0, kSniperAmmo, true},
};
// Ammo of the game's own weapons: only the carry limit, nothing is sold. stockMax is what the game has.
struct AmmoLimit {
    const char *name, *key;
    uint32_t ammo, stockMax, maxAmmo = stockMax;
    bool limitOff = false;
    int limitTries = 0;
    uintptr_t limitDb = 0, limitAt = 0;
    std::atomic<uintptr_t> earlyDb{0};
};
AmmoLimit ammoLimits[] = {
    {"Pistol Ammo", "pistol", 0x743D4F54, 100},           {"Revolver Ammo", "revolver", 0x64356159, 100},
    {"SMG Ammo", "smg", 0x6C7D23B8, 300},                 {"Shotgun Ammo", "shotgun", 0x90083D3B, 100},
    {"Rifle Ammo", "rifle", 0x0D05319F, 300},             {"Marksman Rifle Ammo", "marksman_rifle", 0x7BCB8955, 120},
    {"Sniper Rifle Ammo", "sniper_rifle", 0x4C98087B, 80}, {"Machine Gun Ammo", "machine_gun", 0x6AA1343F, 200},
    {"Small Game Rifle Ammo", "small_game_rifle", 0x0FBFDA6F, 200}, {"Launcher Grenades", "grenade_launcher", 0x57BD498F, 12},
    {"RPG Rockets", "rpg", 0x96A68870, 5},                {"Grenades", "grenade", 0x2144350E, 5},
    {"Sticky Bombs", "sticky_bomb", 0xF84B15C2, 5},
};
// Not in weapons[]: it is no weapon and belongs to another shop. The game's own price is $8, the most to carry stays at 3.
Weapon adrenaline{.name = "Adrenaline", .section = "adrenaline", .key = 0x11B52F05, .stockPrice = 8, .price = 8, .on = false};
constexpr uint32_t kMostAmmo = 9999;
constexpr uint32_t kWeapons = sizeof(weapons) / sizeof(weapons[0]);
// For the hooks; thrown weapons and those with a root of their own need none.
Weapon* find(uint32_t key) {
    for (Weapon& w : weapons) if (w.key == key) return w.on && !w.thrown && !w.normal && (!w.root || w.bareRoot) ? &w : nullptr;
    return nullptr;
}

const vise_host_api_v1* api = nullptr;
vise_handle_t tickHandle{};
uintptr_t base = 0;
bool stopped = false, hooksReady = false, waitLogged = false, askedLogged = false, entryLogged = false;
uintptr_t menuDone = 0, lockerDone = 0, storeDone = 0;
double ownWait = 0, workWait = 0;
uint32_t meleeMax = 5;  // melee weapons to carry, 1 as in the game
bool meleeLogged = false, keptLogged = false, stayedLogged = false;
int meleeMisses = 0;
uint64_t lastPed[2]{};

bool rdraw(uintptr_t p, void* o, size_t n) {
    SIZE_T g = 0;
    return p >= 0x10000 && p < 0x7FFFFFFFFFFFull && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(p), o, n, &g) && g == n;
}
bool wrraw(uintptr_t p, const void* v, size_t n) {
    SIZE_T g = 0;
    return p >= 0x10000 && WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(p), v, n, &g) && g == n;
}
template <class T> bool rd(uintptr_t p, T& o) { return rdraw(p, &o, sizeof(T)); }
template <class T> bool wr(uintptr_t p, const T& v) { return wrraw(p, &v, sizeof(T)); }

vise_str_view_t sv(const char* s) { return {s, static_cast<uint32_t>(std::strlen(s))}; }
template <class... A> void log(vise_log_level_t lv, const char* f, A... a) {
    char m[300];
    const int n = std::snprintf(m, sizeof(m), "[SpecialWeapons] ");
    std::snprintf(m + n, sizeof(m) - static_cast<size_t>(n), f, a...);
    api->log(api->ctx, lv, sv(m));
}

bool call(uint64_t h, const uint64_t* a, uint32_t n, uint64_t* r, uint32_t want) {
    vise_native_ctx_v1 c{};
    c.size = sizeof(c);
    c.arg_count = n;
    for (uint32_t i = 0; i < n; i++) c.args[i] = a[i];
    if (api->invoke_native(api->ctx, h, &c) != VISE_OK || c.return_count < want) return false;
    for (uint32_t i = 0; i < want; i++) r[i] = c.returns[i];
    return true;
}
bool ask(uint64_t h, uint32_t key, uint64_t& r) {
    const uint64_t a[2] = {key, 0};
    return call(h, a, 2, &r, 1);
}
bool yes(uint64_t h, uint32_t key) {
    uint64_t r = 0;
    return ask(h, key, r) && (r & 0xff);
}
bool root(uint32_t weapon, uint32_t& out) {
    const uint64_t a[1] = {weapon};
    uint64_t r = 0;
    if (!call(N_ROOT, a, 1, &r, 1)) return false;
    out = static_cast<uint32_t>(r);
    return true;
}

// ---- hooks -------------------------------------------------------------------------------------------
using RootFn = uint32_t (*)(uint32_t);
using CountFn = int32_t (*)(uint32_t, const uint64_t*, uint32_t);
using EntryFn = bool (*)(uint32_t, const uint64_t*, uint32_t, uint32_t, void*);
using InUseFn = bool (*)(uint32_t, const uint64_t*);
using GetFn = bool (*)(uint32_t, const uint64_t*, void*);

RootFn rootOriginal = nullptr;
CountFn countOriginal = nullptr;
EntryFn entryOriginal = nullptr;
InUseFn inUseOriginal = nullptr;
GetFn getItem = nullptr;
std::atomic<bool> showOwned{false};
std::atomic<bool> live{false};  // the hooks are in from the start, but change nothing before install() is through
std::atomic<uint32_t> asked{0}, entries{0};

uint32_t rootDetour(uint32_t key) {
    const uint32_t r = rootOriginal(key);
    const Weapon* w = find(key);
    if (!w || r != w->root) return r;
    // A real root would send the shop to a slot that is empty, so an owned one says "none", like the other weapons here.
    if (!w->sell.load(std::memory_order_relaxed)) return showOwned.load(std::memory_order_relaxed) ? 0 : r;
    asked.fetch_add(1, std::memory_order_relaxed);
    return key;
}
// The weapon of ours behind an inventory entry, or nullptr.
Weapon* ours(uint32_t inventory, const uint64_t* guid) {
    if (!guid) return nullptr;
    alignas(16) uint8_t out[128]{};
    uint32_t item = 0;
    if (!getItem(inventory, guid, out)) return nullptr;
    std::memcpy(&item, out + offsetof(ItemData, item), sizeof(item));
    return find(item);
}
bool inUseDetour(uint32_t inventory, const uint64_t* guid) {
    if (guid && guid[1] == kEntryGuid[1] && guid[0] - kEntryGuid[0] < kWeapons) return true;
    return inUseOriginal(inventory, guid);
}
int32_t countDetour(uint32_t inventory, const uint64_t* guid, uint32_t slot) {
    const int32_t n = countOriginal(inventory, guid, slot);
    if (n || slot != kNoSlot || !showOwned.load(std::memory_order_relaxed) || !ours(inventory, guid)) return n;
    entries.fetch_add(1, std::memory_order_relaxed);
    return 1;
}
bool entryDetour(uint32_t inventory, const uint64_t* guid, uint32_t slot, uint32_t index, void* out) {
    if (entryOriginal(inventory, guid, slot, index, out)) return true;
    if (slot != kNoSlot || index || !out || !showOwned.load(std::memory_order_relaxed)) return false;
    const Weapon* w = ours(inventory, guid);
    if (!w) return false;
    ItemData d{};
    d.guid[0] = kEntryGuid[0] + static_cast<uint64_t>(w - weapons);
    d.guid[1] = kEntryGuid[1];
    d.item = w->sell.load(std::memory_order_relaxed) ? w->key : 0;  // what the shop compares with: its own root answer
    d.slot = kNoSlot;
    d.quantity = 1;
    std::memcpy(out, &d, sizeof(d));
    return true;
}

void raiseEarly(uintptr_t db);
using MountFn = bool (*)(void*, const uintptr_t*);
MountFn mountOriginal = nullptr;
// The game puts a loaded database in place, on its own thread. Before: nobody has read the new one yet.
// After: in case the game swapped it for another copy on the way.
bool mountDetour(void* loader, const uintptr_t* loaded) {
    const bool items = reinterpret_cast<uintptr_t>(loader) == base + kItemLoader;
    uintptr_t db = 0;
    if (items && rd(reinterpret_cast<uintptr_t>(loaded), db) && db) raiseEarly(db);
    const bool r = mountOriginal(loader, loaded);
    if (items && rd(base + kItemDb, db) && db) raiseEarly(db);
    return r;
}
// The same moment, seen from the last function the one above calls: the new database is in place, the save is not loaded yet.
// Beside the hook above as a second look; alone where another mod (Leonida Outfitters) has that function already.
using SettleFn = void (*)(void*, const uintptr_t*, uintptr_t);
SettleFn settleOriginal = nullptr;
void settleDetour(void* loader, const uintptr_t* loaded, uintptr_t old) {
    uintptr_t db = 0;
    if (reinterpret_cast<uintptr_t>(loader) == base + kItemLoader && rd(base + kItemDb, db) && db) raiseEarly(db);
    settleOriginal(loader, loaded, old);
}

using AmmoOfFn = uint32_t (*)(uint32_t);
AmmoOfFn ammoOfOriginal = nullptr;
uint32_t ammoOfDetour(uint32_t key) {
    if (live.load(std::memory_order_relaxed)) for (const Weapon& w : weapons) if (w.fires && w.key == key && w.on) return w.ammo;
    return ammoOfOriginal(key);
}

// Two native handlers. Of all scripts only the locker's equip function asks whether weapon selection is disabled, and its next
// question is whether the chosen weapon is a melee weapon.
struct NativeFrame { const uint64_t* args; uint64_t* ret; int32_t count; };
using NativeFn = void (*)(NativeFrame*);
NativeFn isMeleeOriginal = nullptr, selectionOriginal = nullptr;
std::atomic<bool> manyMelee{false};
thread_local uint64_t lockerAsked = 0;
void selectionDetour(NativeFrame* f) {
    selectionOriginal(f);
    lockerAsked = manyMelee.load(std::memory_order_relaxed) && !(f->ret[0] & 0xff) ? GetTickCount64() : 0;
}
void isMeleeDetour(NativeFrame* f) {
    isMeleeOriginal(f);
    if (!lockerAsked) return;
    if (GetTickCount64() - lockerAsked <= 32) f->ret[0] = 0;
    lockerAsked = 0;
}

// Next to a car the weapon wheel also shows what lies in it. When it closes, it hands the game a list of changes. The wheel has
// one place for melee weapons and only leafs through them there; every other one the player carries is on the list as "put
// away". Those entries are blanked for the call, everything else on the list goes on.
NativeFn carOriginal = nullptr;
std::atomic<uint32_t> stayed{0};
bool staysAtCar(uint32_t inventory, const uint64_t* guid) {
    alignas(16) uint8_t out[128]{};
    uint32_t key = 0;
    if (!getItem || !getItem(inventory, guid, out)) return false;
    std::memcpy(&key, out + offsetof(ItemData, item), sizeof(key));
    if (const Weapon* w = find(key); w && w->on && w->stow) return true;
    uint64_t a[1] = {key}, r[4]{};
    NativeFrame q{a, r, 1};
    isMeleeOriginal(&q);
    return r[0] & 0xff;
}
void carDetour(NativeFrame* f) {
    constexpr uint32_t kMost = 64, kPutAway = 1, kNothing = 0;
    uintptr_t blanked[kMost];
    uint32_t n = 0, count = 0, stride = 0;
    const uintptr_t list = static_cast<uintptr_t>(f->args[4]);
    if (manyMelee.load(std::memory_order_relaxed) && list && rd(list + 8, count) && rd(list + 0x10, stride) && stride == 8 && count <= kMost)
        for (uint32_t i = 0; i < count; i++) {
            uintptr_t e = 0;
            uint32_t inventory = 0, what = 0;
            uint64_t guid[2]{};
            if (!rd(list + 0x28 + static_cast<uintptr_t>(i) * 8, e) || !e || !rd(e + 0x1C, what) || what != kPutAway || !rd(e + 8, inventory) || !rd(e + 0xC, guid) || !staysAtCar(inventory, guid)) continue;
            if (wr(e + 0x1C, kNothing)) blanked[n++] = e + 0x1C;
        }
    carOriginal(f);
    for (uint32_t i = 0; i < n; i++) wr(blanked[i], kPutAway);
    if (n) stayed.store(n, std::memory_order_relaxed);
}

// Scripts ask whether a weapon is a tool, like the binoculars. The shop never puts a tool away, so the can is none for them.
NativeFn isToolOriginal = nullptr;
void isToolDetour(NativeFrame* f) {
    const uint32_t key = static_cast<uint32_t>(f->args[0]);
    isToolOriginal(f);
    if (live.load(std::memory_order_relaxed)) for (const Weapon& w : weapons) if (w.key == key && w.on && w.category) f->ret[0] = 0;
}

// The ammo display shows nothing for a weapon carried in the melee slot, where makeStowable() puts the can. It asks for the
// weapon's group and right after that for the slot: that one question gets the slot the game itself has for the can.
NativeFn groupOriginal = nullptr, carriedInOriginal = nullptr;
thread_local uint64_t displayAsked = 0;
void groupDetour(NativeFrame* f) {
    const uint32_t key = static_cast<uint32_t>(f->args[0]);
    groupOriginal(f);
    displayAsked = 0;
    if (live.load(std::memory_order_relaxed)) for (const Weapon& w : weapons) if (w.key == key && w.on && w.category) displayAsked = GetTickCount64();
}
void carriedInDetour(NativeFrame* f) {
    carriedInOriginal(f);
    if (!displayAsked) return;
    if (GetTickCount64() - displayAsked <= 32 && static_cast<uint32_t>(f->ret[0]) == kSlotMelee) f->ret[0] = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(kSlotHand)));
    displayAsked = 0;
}

// The game's check whether the player may carry a weapon. A save is loaded before the first tick, with the limit still at 1:
// all melee weapons but one were thrown out. The limit is raised for the question only; watchPlayer() raises it for good.
using FitsFn = uint8_t (*)(uint8_t*, const uint8_t*, void*, uint8_t);
FitsFn fitsOriginal = nullptr;
constexpr uint32_t kRoom = 64;
std::atomic<uint32_t> keptKey{0}, refusedKey{0}, refusedAt{0};
uint8_t fitsDetour(uint8_t* carrier, const uint8_t* spec, void* guid, uint8_t flag) {
    const uintptr_t caller = reinterpret_cast<uintptr_t>(_ReturnAddress()) - base;
    uintptr_t type = 0, data = 0;
    uint32_t kind = 0, key = 0, v[4]{};
    const uintptr_t limits = reinterpret_cast<uintptr_t>(carrier) + 0x23C, s = reinterpret_cast<uintptr_t>(spec);
    if (!s || !rd(s + 0x20, key) || !rd(s + 0x28, type) || !rd(type + 0x10, data) || !rd(data + 0x30, kind)) return fitsOriginal(carrier, spec, guid, flag);
    if (kind != 1 || meleeMax <= 1 || !rd(limits, v) || v[0] != 2 || v[1] != 2 || v[3] != 1 || (v[2] != 1 && v[2] != meleeMax && v[2] != kRoom)) {
        const uint8_t r = fitsOriginal(carrier, spec, guid, flag);
        if (!r) for (const Weapon& w : weapons) if (w.key == key) { refusedAt.store(static_cast<uint32_t>(caller), std::memory_order_relaxed); refusedKey.store(key, std::memory_order_release); }
        return r;
    }
    const uint32_t old = v[2] == kRoom ? meleeMax : v[2];
    wr(limits + 8, meleeMax);
    uint8_t r = fitsOriginal(carrier, spec, guid, flag);
    if (!r) for (const uintptr_t site : kKeepSites) if (site == caller) {
        wr(limits + 8, kRoom);
        r = fitsOriginal(carrier, spec, guid, flag);
        if (r) keptKey.store(key, std::memory_order_relaxed);
    }
    wr(limits + 8, old);
    return r;
}

struct Hook { uint64_t rva; const uint8_t* head; uint32_t len; void* detour; void** original; vise_handle_t handle; bool on; };
constexpr uint8_t kRootHead[] = {0x48, 0x83, 0xEC, 0x28, 0xE8, 0x17, 0xE3, 0x5C, 0xFB, 0x48, 0x85, 0xC0, 0x74, 0x08, 0x8B, 0x40, 0x70};
constexpr uint8_t kCountHead[] = {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x38, 0x49, 0x89, 0xD6};
constexpr uint8_t kEntryHead[] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x38, 0x48, 0x89, 0xD6};
constexpr uint8_t kInUseHead[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x38, 0x48, 0x89, 0xD7};
constexpr uint8_t kGetHead[] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x89, 0xD7};
constexpr uint8_t kMountHead[] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x02, 0x48, 0x85, 0xC0};
constexpr uint8_t kAmmoOfHead[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x48};
#define HOOK(rva, head, detour, original) {rva, head, sizeof(head), reinterpret_cast<void*>(&detour), reinterpret_cast<void**>(&original), {}, false}
Hook rootHook = HOOK(kRootRva, kRootHead, rootDetour, rootOriginal);
constexpr uint8_t kSettleHead[] = {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x8D, 0x71, 0x30, 0x48, 0x89, 0xCF};
Hook settleHook = HOOK(kSettleRva, kSettleHead, settleDetour, settleOriginal);
Hook mountHook = HOOK(kMountRva, kMountHead, mountDetour, mountOriginal);
Hook ammoOfHook = HOOK(kAmmoOfRva, kAmmoOfHead, ammoOfDetour, ammoOfOriginal);
bool ammoOfTried = false;
constexpr uint8_t kFitsHead[] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0xF8, 0x01, 0x00, 0x00};
Hook fitsHook = HOOK(kFitsRva, kFitsHead, fitsDetour, fitsOriginal);
constexpr uint8_t kIsMeleeHead[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, 0x31};
constexpr uint8_t kSelectionHead[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x38, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, 0x3F};
// The answer first, then the question that asks for it.
Hook lockerHooks[] = {HOOK(kIsMeleeRva, kIsMeleeHead, isMeleeDetour, isMeleeOriginal), HOOK(kSelectionRva, kSelectionHead, selectionDetour, selectionOriginal)};
bool lockerTried = false;
constexpr uint8_t kCarHead[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x48, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, 0x4E};
Hook carHook = HOOK(kCarRva, kCarHead, carDetour, carOriginal);  // needs the original melee question
bool carTried = false;
Hook toolHook = HOOK(kIsToolRva, kIsMeleeHead, isToolDetour, isToolOriginal);  // starts like the melee question
bool toolTried = false;
constexpr uint8_t kGroupHead[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, 0x30};
Hook displayHooks[] = {HOOK(kCarriedInRva, kSelectionHead, carriedInDetour, carriedInOriginal), HOOK(kGroupRva, kGroupHead, groupDetour, groupOriginal)};
bool displayTried = false;
// Count last: once it says 1, the entry and its "in use" answer must be there.
Hook ownedHooks[] = {HOOK(kInUseRva, kInUseHead, inUseDetour, inUseOriginal), HOOK(kEntryRva, kEntryHead, entryDetour, entryOriginal),
                     HOOK(kCountRva, kCountHead, countDetour, countOriginal)};

void unhook(Hook& h) {
    if (h.on && api->unregister_hook(api->ctx, h.handle) == VISE_OK) h.on = false;
}
// What a refused hook means for the user.
const char* hookHint(vise_status_t s) {
    return s == VISE_ERR_ALREADY_REGISTERED ? "another mod already uses this place in the game, remove mods one by one to find it"
         : s == VISE_ERR_NOT_FOUND ? "the game's code looks different there: another mod changed it or it is another game version"
         : "VISE could not set the hook, update VISE or try it without other mods";
}
constexpr const char* kStopHint = "another mod or another game version may be the cause";
void refuse(const char* why, const char* hint = kStopHint) {
    for (Weapon& w : weapons) w.sell = false;
    showOwned = false;
    live = false;
    unhook(ownedHooks[2]);
    unhook(ownedHooks[1]);
    unhook(ownedHooks[0]);
    unhook(rootHook);
    unhook(settleHook);
    unhook(mountHook);
    unhook(ammoOfHook);
    unhook(fitsHook);
    unhook(toolHook);
    unhook(displayHooks[1]);
    unhook(displayHooks[0]);
    manyMelee = false;
    unhook(carHook);
    unhook(lockerHooks[1]);
    unhook(lockerHooks[0]);
    log(VISE_LOG_WARN, "stopped: %s", why);
    log(VISE_LOG_WARN, "this mod sells nothing until the next start: %s. See Problems in the README", hint);
    stopped = true;
}
void refuseHook(vise_status_t s) {
    char why[64];
    std::snprintf(why, sizeof(why), "hook refused (%s)", vise_status_name(s));
    refuse(why, hookHint(s));
}
// Only this weapon is dropped, the others go on.
void leaveOut(Weapon& w, const char* why) {
    w.sell = false;
    w.on = false;
    log(VISE_LOG_WARN, "%s left out: %s", w.name, why);
}
vise_status_t place(Hook& h) {
    if (h.on) return VISE_OK;
    vise_hook_desc_v1 d{};
    d.size = sizeof(d);
    d.target_rva = h.rva;
    d.detour = h.detour;
    d.original = h.original;
    d.expected = h.head;
    d.expected_len = h.len;
    const vise_status_t s = api->register_hook(api->ctx, &d, &h.handle);
    h.on = s == VISE_OK;
    return s;
}
// true when the hooks are in place; false means later or refused
double msSince(LARGE_INTEGER t) {
    LARGE_INTEGER now{}, f{};
    QueryPerformanceCounter(&now);
    QueryPerformanceFrequency(&f);
    return static_cast<double>(now.QuadPart - t.QuadPart) * 1000.0 / static_cast<double>(f.QuadPart);
}
bool selfTested = false;
bool install() {
    uint32_t p = 0, t = 0, f = 0;
    if (!root(kPistol, p) || !root(kW10, t) || !p) return false;  // weapon data not there yet
    if (p != kPistolRoot || t != kW10Root) { refuse("root native answers differently for the reference weapons"); return false; }
    if (!selfTested) {
        const vise_status_t s = place(rootHook);
        if (s == VISE_ERR_UNAVAILABLE) return false;
        if (s != VISE_OK) { refuseHook(s); return false; }
        // Self test through the game's own native: only the weapon under test may change, and it must change back.
        for (Weapon& w : weapons) {
            if (!w.on || w.thrown || w.normal) continue;
            if (!root(w.key, f)) { refuse("self test failed"); return false; }
            if (w.root && f != w.root) leaveOut(w, "its root component is not what this mod knows");
            if (!w.on || (w.root && !w.bareRoot)) continue;
            if (f != w.root) { log(VISE_LOG_INFO, "%s has root component %08X of its own", w.name, f); continue; }
            w.sell = true;
            bool ok = root(w.key, f) && f == w.key && root(kPistol, p) && p == kPistolRoot && root(kW10, t) && t == kW10Root;
            for (const Weapon& o : weapons) if (&o != &w && o.on && !o.thrown && !o.normal && (!o.root || o.bareRoot)) ok = ok && root(o.key, f) && f != o.key;
            w.sell = false;
            if (!ok || !root(w.key, f) || f != w.root) { refuse("self test failed"); return false; }
        }
        asked = 0;
        selfTested = true;
    }
    if (!ammoOfTried) {  // without it the homing launcher is sold with RPG rockets
        const vise_status_t s = place(ammoOfHook);
        if (s == VISE_ERR_UNAVAILABLE) return false;
        ammoOfTried = true;
        if (s != VISE_OK) log(VISE_LOG_WARN, "the shop will refill the homing launcher with RPG rockets (%s)", vise_status_name(s));
    }
    if (!toolTried) for (const Weapon& w : weapons) if (w.on && w.category) {
        const vise_status_t s = place(toolHook);
        if (s == VISE_ERR_UNAVAILABLE) return false;
        toolTried = true;
        if (s != VISE_OK) log(VISE_LOG_WARN, "%s: the shop cannot put it away (%s)", w.name, vise_status_name(s));
    }
    if (!displayTried) for (const Weapon& w : weapons) if (w.on && w.category) {
        for (Hook& h : displayHooks) {
            const vise_status_t s = place(h);
            if (s == VISE_ERR_UNAVAILABLE) return false;
            if (s == VISE_OK) continue;
            log(VISE_LOG_WARN, "%s: no fuel display (%s)", w.name, vise_status_name(s));
            break;
        }
        displayTried = true;
    }
    if (!lockerTried && meleeMax > 1) {
        for (Hook& h : lockerHooks) {
            const vise_status_t s = place(h);
            if (s == VISE_ERR_UNAVAILABLE) return false;
            if (s == VISE_OK) continue;
            log(VISE_LOG_WARN, "the weapon locker takes one melee weapon at a time (%s)", vise_status_name(s));
            break;
        }
        lockerTried = true;
        manyMelee = lockerHooks[0].on && lockerHooks[1].on;
    }
    uint8_t head[sizeof(kGetHead)]{};
    if (!rd(base + kGetRva, head) || std::memcmp(head, kGetHead, sizeof(head))) { refuse("item function looks different"); return false; }
    getItem = reinterpret_cast<GetFn>(base + kGetRva);
    if (!carTried && manyMelee) {
        const vise_status_t s = place(carHook);
        if (s == VISE_ERR_UNAVAILABLE) return false;
        if (s != VISE_OK) log(VISE_LOG_WARN, "the weapon wheel puts melee weapons away at a car (%s)", vise_status_name(s));
        carTried = true;
    }
    for (Hook& h : ownedHooks) {
        const vise_status_t s = place(h);
        if (s == VISE_ERR_UNAVAILABLE) return false;
        if (s != VISE_OK) { refuseHook(s); return false; }
    }
    showOwned = true;
    live = true;
    log(VISE_LOG_INFO, "%s", "hooks ready, self test passed");
    return true;
}

// ---- game data ---------------------------------------------------------------------------------------
uintptr_t gameAlloc(size_t bytes) {
    static const uint8_t want[10] = {0x48, 0x89, 0xC8, 0x48, 0x89, 0xD1, 0x48, 0x89, 0xC2, 0xE9};
    uint8_t got[10]{};
    if (!rd(base + kAlloc, got) || std::memcmp(got, want, sizeof(got))) return 0;
    using Fn = void* (*)(uint64_t, uint64_t);
    return reinterpret_cast<uintptr_t>(reinterpret_cast<Fn>(base + kAlloc)(16, bytes));
}
// Pointer first, then count: a reader in between sees the old array or the new one with the old count.
// New arrays are never shorter than the old one, so both are valid.
bool swapList(uintptr_t field, const Header& old, uintptr_t fresh, uint16_t n) {
    Header h{};
    if (!rd(field, h) || std::memcmp(&h, &old, sizeof(h))) return false;
    const uint16_t counts[2] = {n, n};
    return wr(field, fresh) && wr(field + 8, counts);
}
bool publish(uintptr_t slot, uintptr_t db, uintptr_t field, const Header& old, uintptr_t fresh, uint16_t n) {
    uintptr_t now = 0;
    return rd(slot, now) && now == db && swapList(field, old, fresh, n);
}
template <class Row> bool findRow(const Header& h, uint32_t key, Row& row, uint32_t& at) {
    uint32_t lo = 0, hi = h.count;
    while (lo < hi) {
        const uint32_t mid = (lo + hi) / 2;
        if (!rd(h.ptr + mid * sizeof(Row), row)) return false;
        if (row.key < key) lo = mid + 1; else hi = mid;
    }
    at = lo;
    return lo < h.count && rd(h.ptr + lo * sizeof(Row), row) && row.key == key;
}

// Copy of a sorted game array with one row put in at `at`.
template <class Row> uintptr_t withRow(const Header& h, uint32_t at, const Row& row) {
    const uintptr_t p = gameAlloc((h.count + size_t{1}) * sizeof(Row));
    if (!p) return 0;
    uint8_t buf[4096];
    const size_t cut = at * sizeof(Row), total = h.count * sizeof(Row);
    for (size_t o = 0; o < total;) {
        size_t n = total - o < sizeof(buf) ? total - o : sizeof(buf);
        if (o < cut && o + n > cut) n = cut - o;
        if (!rdraw(h.ptr + o, buf, n) || !wrraw(p + o + (o >= cut ? sizeof(Row) : 0), buf, n)) return 0;
        o += n;
    }
    return wr(p + cut, row) ? p : 0;
}

// Writes the item's price record: the shop cost with new numbers, for ammo with the free cost in front.
// The free cost counts in single rounds: the shop gives 3 * (shop pack) of them with a new weapon.
// 1 done, 0 later, -1 weapon left out
int setCosts(Weapon& w, uint32_t item, uintptr_t& doneDb) {
    const bool forAmmo = item == w.ammo;
    const uint32_t stock = forAmmo ? w.stockAmmoPrice : w.stockPrice;
    const uint32_t newPack = forAmmo ? w.pack : 1, newPrice = forAmmo ? w.ammoPrice : w.price;
    uintptr_t db = 0;
    Header h{};
    if (!rd(base + kCostDb, db) || !db || !rd(db + 0x30, h) || !h.count) return 0;
    if (db == doneDb) return 1;
    if (!forAmmo && stock == newPrice) { doneDb = db; return 1; }
    if (!forAmmo && !stock) {  // no record: VISE adds one
        const uint64_t a[3] = {item, newPrice, item};
        uint64_t ok = 0;
        if (!call(N_COST_SET, a, 3, &ok, 1) || static_cast<int32_t>(ok) != 1) return 0;
        doneDb = db;
        return 1;
    }
    Cost mine{}, ref{};
    Variant shop{}, model[2]{};
    Currency cur{};
    uint32_t at = 0, refAt = 0;
    if (!findRow(h, kTemplate, ref, refAt)) return 0;
    if (ref.variants.count != 2 || !rd(ref.variants.ptr, model) || model[0].id != kCostFree || model[0].currencies.count ||
        model[0].unlocks.count || model[1].id != kCostShop || model[1].currencies.count != 1 || model[1].unlocks.count ||
        !rd(model[1].currencies.ptr, cur) || cur.id != kCash) {
        refuse("revolver ammo's price does not look as expected");
        return -1;
    }
    const bool found = findRow(h, item, mine, at);
    bool expected = found == (stock != 0);
    const bool free = forAmmo && w.stockFree;
    Variant gift{};
    if (expected && free)
        expected = found && rd(mine.variants.ptr, gift) && gift.id == kCostFree && gift.pack == w.stockPack && !gift.currencies.count && !gift.unlocks.count;
    if (expected && found)
        expected = mine.variants.count == (free ? 2 : 1) && rd(mine.variants.ptr + (free ? sizeof(Variant) : 0), shop) && shop.id == kCostShop && shop.pack == (forAmmo ? w.stockPack : 1) && shop.currencies.count == 1 &&
                   !shop.unlocks.count && rd(shop.currencies.ptr, cur) && cur.id == kCash && cur.amount == stock;
    if (!expected) { leaveOut(w, forAmmo ? "the game's ammo price looks different" : "the game's price looks different"); return -1; }
    if (!found) {
        shop = model[1];
        mine = ref;
        mine.key = item;
        mine.a = mine.b = 0;
    }
    const uint16_t n = forAmmo ? 2 : 1;
    const Header old = mine.variants;
    Variant v[2]{model[0], shop};
    v[0].pack = 1;
    v[1].pack = newPack;
    cur.amount = newPrice;
    const uintptr_t pv = gameAlloc(n * sizeof(Variant)), pc = gameAlloc(sizeof(cur));
    if (!pv || !pc) { refuse("game allocator not available"); return -1; }
    v[1].currencies.ptr = pc;
    v[1].currencies.count = v[1].currencies.cap = 1;
    if (!wr(pc, cur) || !wrraw(pv, forAmmo ? v : v + 1, n * sizeof(Variant))) return 0;
    const uint16_t more = static_cast<uint16_t>(h.count + 1);
    uintptr_t fresh = 0;
    const uintptr_t field = h.ptr + at * sizeof(Cost) + offsetof(Cost, variants);
    if (found) {
        if (!publish(base + kCostDb, db, field, old, pv, n)) return 0;
    } else {
        mine.variants.ptr = pv;
        mine.variants.count = mine.variants.cap = n;
        fresh = h.count < 0xFFFF ? withRow(h, at, mine) : 0;
        if (!fresh || !publish(base + kCostDb, db, db + 0x30, h, fresh, more)) return 0;
    }
    uint64_t got = 0;
    if (!ask(N_COSTS, item, got) || static_cast<uint32_t>(got) != n) {
        if (found) publish(base + kCostDb, db, field, Header{pv, n, n, old.rest}, old.ptr, old.count);
        else publish(base + kCostDb, db, db + 0x30, Header{fresh, more, more, h.rest}, h.ptr, h.count);
        leaveOut(w, "the game does not read the new price; taken back");
        return -1;
    }
    doneDb = db;
    return 1;
}

// Thrown ammo has the free cost and the shop cost already; only the number changes, in a copy of its own.
// 1 done, 0 later, -1 weapon left out
int setThrownCost(Weapon& w) {
    uintptr_t db = 0;
    Header h{};
    if (!rd(base + kCostDb, db) || !db || !rd(db + 0x30, h) || !h.count) return 0;
    if (db == w.ammoCostDb) return 1;
    Cost mine{};
    Variant v[2]{};
    Currency cur{};
    uint32_t at = 0;
    if (!findRow(h, kTemplate, mine, at)) return 0;  // not loaded yet
    if (!findRow(h, w.ammo, mine, at) || mine.variants.count != 2 || !rd(mine.variants.ptr, v) || v[0].id != kCostFree || v[0].currencies.count ||
        v[1].id != kCostShop || v[1].pack != 1 || v[1].currencies.count != 1 || v[1].unlocks.count || !rd(v[1].currencies.ptr, cur) ||
        cur.id != kCash || cur.amount != w.stockAmmoPrice) {
        leaveOut(w, "the game's price looks different");
        return -1;
    }
    if (w.ammoPrice != w.stockAmmoPrice) {
        cur.amount = w.ammoPrice;
        const uintptr_t pv = gameAlloc(sizeof(v)), pc = gameAlloc(sizeof(cur));
        if (!pv || !pc) { refuse("game allocator not available"); return -1; }
        v[1].currencies.ptr = pc;
        if (!wr(pc, cur) || !wr(pv, v) || !publish(base + kCostDb, db, h.ptr + at * sizeof(Cost) + offsetof(Cost, variants), mine.variants, pv, 2)) return 0;
    }
    w.ammoCostDb = db;
    return 1;
}

// true when the ammo is the item this mod knows
bool checkAmmo(Weapon& w) {
    if (w.ammoOk || !w.ammo) return true;
    uint64_t r = 0, t = 0;
    uint32_t mine[32]{}, ref[32]{};
    const uint64_t a[1] = {w.key}, b[3] = {w.ammo, reinterpret_cast<uintptr_t>(mine), 0};
    uint64_t c[3] = {kTemplate, reinterpret_cast<uintptr_t>(ref), 0};
    if (w.normal) c[0] = w.normal;
    if (w.thrown || w.normal) t = w.ammo;  // thrown: the shop's script has these pairs built in
    else if (!call(N_AMMO_OF, a, 1, &t, 1)) return false;
    if (!call(N_INFO, c, 3, &r, 1) || !(r & 0xff)) return false;  // not loaded yet
    if ((static_cast<uint32_t>(t) != w.ammo && (!w.fires || static_cast<uint32_t>(t) != w.fires)) || !call(N_INFO, b, 3, &r, 1) || !(r & 0xff) || mine[1] != ref[1] || mine[2] != ref[2]) {
        log(VISE_LOG_WARN, "ammo %08X, kind %08X %08X, revolver ammo %08X %08X", static_cast<uint32_t>(t), mine[1], mine[2], ref[1], ref[2]);
        leaveOut(w, "its ammo is not what this mod knows");
        return false;
    }
    return w.ammoOk = true;
}

uintptr_t itemDef(uintptr_t db, uint32_t item) {
    Header items{};
    if (!rd(db + 0x58, items) || !items.count) return 0;
    uint32_t lo = 0, hi = items.count, key = 0;
    while (lo < hi) {
        const uint32_t mid = (lo + hi) / 2;
        if (!rd(items.ptr + mid * uintptr_t{0x68}, key)) return 0;
        if (key < item) lo = mid + 1; else hi = mid;
    }
    const uintptr_t row = items.ptr + lo * uintptr_t{0x68};
    return lo < items.count && rd(row, key) && key == item ? row + 8 : 0;
}
// The shop puts every weapon it sells into one slot. Where the weapon's category does not allow that slot, it is added
// to a copy of the category's sorted list. 1 allowed, 0 not there yet, -1 not as expected
int openSlot(uintptr_t db, const Weapon& w) {
    const uintptr_t def = itemDef(db, w.key);
    uintptr_t cat = 0;
    uint32_t id = 0, list[16]{};
    Header h{};
    if (!def || !rd(def, cat) || !cat) return 0;
    if (!rd(cat, id) || id != w.category || !rd(cat + 0x28, h) || !h.count || h.count > 15 || !rdraw(h.ptr, list, h.count * sizeof(uint32_t))) return -1;
    for (int i = 0; i < h.count; i++) {
        if (list[i] == kGunSlot) return 1;
        if (i && list[i] <= list[i - 1]) return -1;
    }
    int at = h.count;
    for (; at && list[at - 1] > kGunSlot; at--) list[at] = list[at - 1];
    list[at] = kGunSlot;
    const size_t bytes = (h.count + size_t{1}) * sizeof(uint32_t);
    const uintptr_t fresh = gameAlloc(bytes);
    return fresh && wrraw(fresh, list, bytes) && swapList(cat + 0x28, h, fresh, static_cast<uint16_t>(h.count + 1)) ? 1 : 0;
}
// true when nothing is left to do; false means later or left out
bool checkSlot(Weapon& w) {
    uintptr_t db = 0;
    if (!w.category) return true;
    if (!rd(base + kItemDb, db) || !db) return false;
    if (db == w.slotDb) return true;
    const int done = openSlot(db, w);
    if (!done) return false;
    uint64_t r = 0;
    uint32_t holder[32]{};
    const uint64_t a[3] = {kWeaponHolder, reinterpret_cast<uintptr_t>(holder), 0};
    if (done > 0 && (!call(N_INFO, a, 3, &r, 1) || !(r & 0xff))) return false;
    const uint64_t b[4] = {w.key, holder[1], kGunSlot, 0};
    r = 0;
    if (done < 0 || !call(N_MAY_HOLD, b, 4, &r, 1) || !(r & 0xff)) {
        leaveOut(w, "the shop could not hand it over");
        return false;
    }
    w.slotDb = db;
    log(VISE_LOG_INFO, "%s: the shop can hand it over now", w.name);
    return true;
}

// Whether another item has the same limit list. In doubt yes.
bool sharedList(uintptr_t db, uintptr_t def, uintptr_t list) {
    Header items{};
    if (!rd(db + 0x58, items)) return true;
    uint8_t rows[64 * 0x68];
    for (uint32_t i = 0; i < items.count; i += 64) {
        const uint32_t n = items.count - i < 64 ? items.count - i : 64;
        if (!rdraw(items.ptr + i * uintptr_t{0x68}, rows, n * size_t{0x68})) return true;
        for (uint32_t j = 0; j < n; j++) {
            uintptr_t p = 0;
            uint32_t a = 0, b = 0;
            std::memcpy(&p, rows + j * 0x68 + 0x48, sizeof(p));
            if (p != list) continue;
            std::memcpy(&a, rows + j * 0x68, sizeof(a));
            if (!rd(def - 8, b) || a != b) return true;
        }
    }
    return false;
}
// The number itself is changed, not the item's row: Parq and ViceGarage swap the whole table for a copy at any moment, and a
// change to the old row would be lost. Only where another item has the same list does a copy of it go in the row.
// 1 raised now, 0 not there yet, -1 not as expected (found says what is there)
template <class T> int writeLimit(uintptr_t db, T& w, int& found) {
    Header h{};
    const uintptr_t def = itemDef(db, w.ammo);
    if (!def) return 0;
    uint32_t id = 0;
    SlotLimit list[8]{};
    int at = -1;
    const bool shape = rd(def + 8, id) && id == w.ammo && rd(def + 0x40, h) && h.count && h.count <= 8 && rdraw(h.ptr, list, h.count * sizeof(SlotLimit));
    if (shape) for (int i = 0; i < h.count; i++) if (list[i].slot == kAmmoSlot) at = i;
    found = at < 0 ? -1 : static_cast<int>(list[at].max);
    if (at < 0 || list[at].max != w.stockMax) return -1;
    uintptr_t mine = h.ptr;
    if (sharedList(db, def, h.ptr)) {
        mine = gameAlloc(h.count * sizeof(SlotLimit));
        if (!mine || !wrraw(mine, list, h.count * sizeof(SlotLimit)) || !swapList(def + 0x40, h, mine, h.count)) return 0;
    }
    w.limitAt = mine + at * sizeof(SlotLimit) + offsetof(SlotLimit, max);
    if (!wr(w.limitAt, static_cast<int64_t>(w.maxAmmo))) return 0;
    return 1;
}
// Called from the game's loader: no natives and no log here, raiseLimit checks and reports it later.
// Always looks at the list itself: a new database can have the address of an old one. A raised limit is left as it is.
void raiseEarly(uintptr_t db) {
    for (Weapon& w : weapons) {
        int found = 0;
        if (w.on && w.maxAmmo > w.stockMax && writeLimit(db, w, found) == 1)
            w.earlyDb.store(db, std::memory_order_release);
        if (w.on && w.category) openSlot(db, w);  // before the save is loaded, or a bought one would not fit
    }
    for (AmmoLimit& a : ammoLimits) {
        int found = 0;
        if (a.maxAmmo > a.stockMax && writeLimit(db, a, found) == 1)
            a.earlyDb.store(db, std::memory_order_release);
    }
}
// A surprise here only switches this part off.
template <class T> void raiseLimit(T& w) {
    uintptr_t db = 0;
    if (w.limitOff || w.maxAmmo <= w.stockMax || !rd(base + kItemDb, db) || !db || db == w.limitDb) return;
    const bool early = w.earlyDb.load(std::memory_order_acquire) == db;
    int found = 0;
    int done = early && !w.limitTries ? 1 : writeLimit(db, w, found);
    if (w.limitTries && done < 0 && found == static_cast<int>(w.maxAmmo)) done = 1;  // ours is still there
    if (!done) return;  // not loaded yet
    if (done < 0) {
        log(VISE_LOG_WARN, "%s: carry limit left alone: expected %u, found %d. Another mod may have changed it", w.name, w.stockMax, found);
        w.limitOff = true;
        return;
    }
    const uint64_t a[3] = {w.ammo, kAmmoSlot, 0};
    uint64_t r = 0;
    const bool answered = call(N_SLOT_MAX, a, 3, &r, 1);
    if (!answered || static_cast<uint32_t>(r) != w.maxAmmo) {
        if (w.limitTries++ < 2) {  // another mod put its own copy of the item table in place
            log(VISE_LOG_WARN, "%s: the game reads a carry limit of %d instead of %u, trying again (early %d)", w.name, answered ? static_cast<int>(r) : -1, w.maxAmmo, early ? 1 : 0);
            return;
        }
        if (int64_t there = 0; rd(base + kItemDb, db) && w.limitAt && rd(w.limitAt, there) && there == w.maxAmmo) wr(w.limitAt, static_cast<int64_t>(w.stockMax));
        log(VISE_LOG_WARN, "%s: carry limit taken back, the game does not read the new value. Another mod may set ammo limits too, for example vi-ammo-capacity", w.name);
        w.limitOff = true;
        return;
    }
    w.limitDb = db;
    const bool again = w.limitTries != 0;
    w.limitTries = 0;
    log(VISE_LOG_INFO, "%s: carry limit %u -> %u%s", w.name, w.stockMax, w.maxAmmo, again ? ", at another try" : early ? ", in place before the save was loaded" : "");
}

// 1 done, 0 later, -1 the game has no unlock record for it
int unlock(uint32_t key) {
    if (yes(N_VISIBLE, key) && yes(N_UNLOCKED, key) && yes(N_FORSALE, key)) return 1;
    if (!yes(N_VISIBLE, kPistol) || !yes(N_UNLOCKED, kPistol)) return 0;  // unlocks not loaded yet
    uintptr_t db = 0, p = 0;
    UnlockTable t{};
    if (!rd(base + kUnlockDb, db) || !db || !rd(db, t) || !t.slots || t.slots > 1048576 || (t.slots & (t.slots - 1)) || !t.rows) return 0;
    uint32_t i = key & (t.slots - 1);
    for (int j = 0; j < 512 && !p; j++, i = (i + 1) & (t.slots - 1)) {
        UnlockRow r{};
        if (!rd(t.rows + i * sizeof(r), r)) return 0;
        if (!r.key) return -1;
        if (r.key == key) p = r.value;
    }
    uint8_t f = 0;
    if (p < 0x10000 || !rd(p, f)) return 0;
    const uint8_t next = f | kUnlockMask;
    if (next != f && !wr(p, next)) return 0;
    if (next != f) log(VISE_LOG_INFO, "unlock flags of %08X: %02X -> %02X", key, f, next);
    return yes(N_VISIBLE, key) && yes(N_UNLOCKED, key) && yes(N_FORSALE, key) ? 1 : 0;
}

uintptr_t findNode(uintptr_t node, int depth, int& budget, uint32_t want) {
    uint32_t key = 0;
    uintptr_t list = 0;
    uint16_t n = 0;
    if (depth > 8 || --budget < 0 || !rd(node, key)) return 0;
    if (key == want) return node;
    if (!rd(node + 0x18, list) || !rd(node + 0x20, n) || n > 128) return 0;
    for (uint16_t i = 0; i < n; i++) {
        uintptr_t c = 0;
        if (!rd(list + i * sizeof(c), c)) return 0;
        if (const uintptr_t f = findNode(c, depth + 1, budget, want)) return f;
    }
    return 0;
}
struct Page { uintptr_t field; Header list; MenuRow rows[33 + kWeapons]; };
bool openPage(uint32_t set, uint32_t key, const Header& menus, Page& p) {
    for (uint32_t i = 0; i < menus.count; i++) {
        uint32_t k = 0;
        Header roots{};
        if (!rd(menus.ptr + i * 0x28, k) || k != set) continue;
        if (!rd(menus.ptr + i * 0x28 + 8, roots) || roots.count > 128) return false;
        int budget = 400;
        for (uint32_t j = 0; j < roots.count; j++) {
            uintptr_t c = 0, node = 0;
            if (!rd(roots.ptr + j * sizeof(c), c) || (node = findNode(c, 0, budget, key)) == 0) continue;
            p.field = node + 0x28;
            return rd(p.field, p.list) && p.list.count && p.list.count <= 32 && rdraw(p.list.ptr, p.rows, p.list.count * sizeof(MenuRow));
        }
    }
    return false;
}
int rowOf(const Page& p, uint32_t key) {
    for (int i = 0; i < p.list.count; i++) if (p.rows[i].key == key) return i;
    return -1;
}
// Copy of the reference item's row at the end of the page, in memory only; savePage puts it into the game.
void addRow(Page& p, int& n, uint32_t item, int like, bool ownPage) {
    if (rowOf(p, item) >= 0) return;
    MenuRow& r = p.rows[n++];
    r = p.rows[like];
    r.key = item;
    if (!ownPage) r.group = 0;  // no parts: the pistols' customization page would be empty
}
bool savePage(uintptr_t db, const Page& p, int n) {
    if (n == p.list.count) return true;
    const size_t bytes = static_cast<size_t>(n) * sizeof(MenuRow);
    const uintptr_t fresh = gameAlloc(bytes);
    return fresh && wrraw(fresh, p.rows, bytes) && publish(base + kMenuDb, db, p.field, p.list, fresh, static_cast<uint16_t>(n));
}
// The source list is sorted by item.
bool addSource(uintptr_t db, uintptr_t field, uint32_t item, uint32_t node) {
    Header h{};
    SourceRow row{}, buf[1001];
    uint32_t at = 0;
    if (!rd(field, h) || !h.count || h.count > 1000) return false;
    if (findRow(h, item, row, at)) return true;
    if (!rdraw(h.ptr, buf, h.count * sizeof(SourceRow))) return false;
    std::memmove(buf + at + 1, buf + at, (h.count - at) * sizeof(SourceRow));
    buf[at] = {item, node};
    const size_t bytes = (h.count + size_t{1}) * sizeof(SourceRow);
    const uintptr_t fresh = gameAlloc(bytes);
    return fresh && wrraw(fresh, buf, bytes) && publish(base + kMenuDb, db, field, h, fresh, static_cast<uint16_t>(h.count + 1));
}
bool listed(uint32_t set, uint32_t item, uint32_t node) {
    const uint64_t a[5] = {item, set, 0, node, 0};
    uint64_t r = 0;
    return call(N_LISTED, a, 5, &r, 1) && (r & 0xff);
}

// The menu database's lists; field is where the set's source list hangs.
bool openMenus(uintptr_t db, uint32_t set, Header& menus, uintptr_t& field, Header& src) {
    Header sets{};
    if (!rd(db + 0x20, sets) || !rd(db + 0x10, menus) || !sets.count || sets.count > 4096 || !menus.count || menus.count > 4096) return false;
    for (uint32_t i = 0; i < sets.count; i++) {
        uint32_t k = 0;
        if (!rd(sets.ptr + i * 0x18, k)) return false;
        if (k != set) continue;
        field = sets.ptr + i * 0x18 + 8;
        return rd(field, src) && src.count && src.count <= 1000;
    }
    return false;
}

// A page and the game's own line on it that new lines are copied from.
struct Shelf { uint32_t node, like; const char* name; Page page; int at, n; };
// Finds the page; at stays -1 when it does not look as expected.
void openShelf(uint32_t set, const Header& menus, const Header& src, Shelf& f) {
    SourceRow row{};
    uint32_t i = 0;
    f.at = openPage(set, f.node, menus, f.page) && findRow(src, f.like, row, i) && row.node == f.node ? rowOf(f.page, f.like) : -1;
    if (f.at >= 0 && f.page.rows[f.at].tag != kItemTag) f.at = -1;
    f.n = f.page.list.count;
}
Shelf& shelfOf(Shelf* shelves, uint32_t node) {
    while (shelves->node != node) shelves++;
    return *shelves;
}

// 1 done, 0 later, -1 refused
int addToShop() {
    uintptr_t db = 0, field = 0;
    Header menus{}, src{};
    if (!rd(base + kMenuDb, db) || !db) return 0;
    if (db == menuDone) return 1;
    if (!openMenus(db, kGunSet, menus, field, src)) return 0;
    Shelf shelves[] = {{kPistolNode, kPistol, "pistol"}, {kAmmoNode, kTemplate, "ammo"}, {kThrownNode, kGrenade, "thrown"},
                       {kLauncherNode, kRpg, "launcher"}, {kLauncherAmmoNode, kRpgAmmo, "launcher ammo"}, {kMeleeNode, kBaton, "melee"}, {kGearNode, kAmmoBag, "gear"}};
    for (Shelf& f : shelves) openShelf(kGunSet, menus, src, f);
    if (shelves[0].at < 0 || shelves[1].at < 0) { refuse("the shop's pages look different"); return -1; }

    for (Weapon& w : weapons) {
        if (!w.on) continue;
        Shelf &guns = shelfOf(shelves, w.gunNode), &ammo = w.ammo && w.ammoNode ? shelfOf(shelves, w.ammoNode) : guns;
        const bool gun = !w.thrown && !w.normal;
        if ((gun && guns.at < 0) || ammo.at < 0) { leaveOut(w, "the shop's page for it looks different"); continue; }
        if ((gun && !addSource(db, field, w.key, w.gunNode)) || (w.ammo && w.ammoNode && !addSource(db, field, w.ammo, w.ammoNode))) return 0;  // skips what is there
        if (gun) addRow(guns.page, guns.n, w.key, guns.at, false);
        if (w.ammo && w.ammoNode) addRow(ammo.page, ammo.n, w.ammo, ammo.at, true);
    }
    for (const Shelf& f : shelves) if (f.at >= 0 && !savePage(db, f.page, f.n)) return 0;
    menuDone = db;
    for (const Shelf& f : shelves) if (f.at >= 0) log(VISE_LOG_INFO, "gun shop: %s page %u -> %d entries", f.name, f.page.list.count, f.n);
    for (const Weapon& w : weapons) {
        if (!w.on) continue;
        const bool a = w.thrown || w.normal || listed(kGunSet, w.key, w.gunNode), b = w.ammo && w.ammoNode ? listed(kGunSet, w.ammo, w.ammoNode) : a;
        if (w.thrown || w.normal || !w.ammo || !w.ammoNode) log(b ? VISE_LOG_INFO : VISE_LOG_WARN, "%s: listed=%d", w.name, b ? 1 : 0);
        else log(a && b ? VISE_LOG_INFO : VISE_LOG_WARN, "%s: listed weapon=%d ammo=%d", w.name, a ? 1 : 0, b ? 1 : 0);
    }
    return 1;
}

// The weapon locker's choice of weapons to carry is a menu of its own with the same pages. A weapon missing there
// gets the kind of line the game gives the Coil Shocker: no parts page. A surprise only leaves that page as it is.
void addToLocker() {
    uintptr_t db = 0, field = 0;
    Header menus{}, src{};
    if (!rd(base + kMenuDb, db) || !db || db == lockerDone) return;
    Shelf shelves[] = {{kPistolNode, kPistol, "pistol"}, {kLauncherNode, kRpg, "launcher"}, {kLockerMeleeNode, kBaton, "melee"}};
    const bool open = openMenus(db, kLockerSet, menus, field, src);
    for (Shelf& f : shelves) {
        f.at = -1;
        if (open) openShelf(kLockerSet, menus, src, f);
        if (f.at < 0) { log(VISE_LOG_WARN, "weapon locker: %s page left alone, it looks different", f.name); continue; }
        for (const Weapon& w : weapons) {
            if (!w.on || w.thrown || w.lockerNode != f.node) continue;
            if (!addSource(db, field, w.key, f.node)) return;  // skips what is there
            const int before = f.n;
            addRow(f.page, f.n, w.key, f.at, false);
            if (f.n != before) f.page.rows[before].presentation = 0;
        }
        if (!savePage(db, f.page, f.n)) return;
    }
    lockerDone = db;
    for (const Shelf& f : shelves) {
        if (f.at < 0) continue;
        bool all = true;
        for (const Weapon& w : weapons) all = all && (!w.on || w.thrown || w.lockerNode != f.node || listed(kLockerSet, w.key, f.node));
        log(all ? VISE_LOG_INFO : VISE_LOG_WARN, "weapon locker: %s page %u -> %d entries, listed=%d", f.name, f.page.list.count, f.n, all ? 1 : 0);
    }
}

// Adrenaline for the convenience stores. Asked for once a second like the weapons, so it comes back when the game loads
// its databases again. A surprise only leaves the adrenaline out.
void addToStores() {
    Weapon& w = adrenaline;
    if (!w.on || setCosts(w, w.key, w.weaponCostDb) != 1) return;
    const int free = unlock(w.key);
    if (free < 0) return leaveOut(w, "the game has no unlock record for it");
    uintptr_t db = 0, field = 0;
    Header menus{}, src{};
    if (!free || !rd(base + kMenuDb, db) || !db || db == storeDone) return;
    if (!openMenus(db, kStoreSet, menus, field, src)) {
        if (openMenus(db, kGunSet, menus, field, src)) leaveOut(w, "the convenience stores' menu looks different");
        return;  // otherwise not loaded yet
    }
    Shelf f{kPocketNode, kZombix, "convenience stores"};
    openShelf(kStoreSet, menus, src, f);
    if (f.at < 0) return leaveOut(w, "the convenience stores' page looks different");
    if (!addSource(db, field, w.key, f.node)) return;  // skips what is there
    const int before = f.n;
    addRow(f.page, f.n, w.key, f.at, true);
    if (f.n != before) std::rotate(f.page.rows + f.at + 1, f.page.rows + before, f.page.rows + f.n);  // next to Zombix, not at the end
    if (!savePage(db, f.page, f.n)) return;
    storeDone = db;
    const bool there = listed(kStoreSet, w.key, f.node);
    log(there ? VISE_LOG_INFO : VISE_LOG_WARN, "%s: page %u -> %d entries, listed=%d", f.name, f.page.list.count, f.n, there ? 1 : 0);
}

// Own texts in the languages of the game, which names them by hash: de, fr, it, es, pt, pl, ru, zh-hant, zh-hans, ko, ja.
// Any other language gets English.
constexpr uint32_t kLanguages[] = {0x64CB58DA, 0xAA176149, 0x16E0B732, 0xC15B10C4, 0xBCC4F740, 0x0FFE1DB5, 0xCF079985, 0x1A5A82DA, 0xB45136C5, 0x05EB1317, 0x8CC421EB};
constexpr uint32_t kSpanishMexico = 0xA39448F0;
struct OwnName { uint32_t key; const char* in[std::size(kLanguages)]; };
constexpr OwnName kOwnNames[] = {
    {0x0208AC5F, {"Golf-Driver", "Driver de golf", "Driver da golf", "Driver de golf", "Driver de golfe", "Driver golfowy", "Драйвер для гольфа", "高爾夫一號木桿", "高尔夫一号木杆", "골프 드라이버", "ゴルフドライバー"}},
    {0x2B14D923, {"Golf-Eisen", "Fer de golf", "Ferro da golf", "Hierro de golf", "Ferro de golfe", "Żelazo golfowe", "Айрон для гольфа", "高爾夫鐵桿", "高尔夫铁杆", "골프 아이언", "ゴルフアイアン"}},
    {0x6D3C24F6, {"Golf-Wedge", "Wedge de golf", "Wedge da golf", "Wedge de golf", "Wedge de golfe", "Wedge golfowy", "Ведж для гольфа", "高爾夫挖起桿", "高尔夫挖起杆", "골프 웨지", "ゴルフウェッジ"}},
    {0x1D1EABBB, {"Golf-Putter", "Putter de golf", "Putter da golf", "Putter de golf", "Putter de golfe", "Putter golfowy", "Паттер для гольфа", "高爾夫推桿", "高尔夫推杆", "골프 퍼터", "ゴルフパター"}},
    {0x74FBF8D2, {"Minigolfschläger", "Putter de minigolf", "Putter da minigolf", "Putter de minigolf", "Putter de minigolfe", "Putter do minigolfa", "Паттер для мини-гольфа", "迷你高爾夫推桿", "迷你高尔夫推杆", "미니 골프 퍼터", "ミニゴルフパター"}},
    {0x3DF292D0, {"Nicht-tödliche Schrotflintenmunition", "Cartouches non létales", "Cartucce non letali", "Cartuchos no letales", "Cartuchos não letais", "Śrut obezwładniający", "Травматическая дробь", "非致命霰彈", "非致命霰弹", "비살상 산탄", "非致死性散弾"}},
    {0x7E2CAA45, {"Benzin", "Essence", "Benzina", "Gasolina", "Gasolina", "Benzyna", "Бензин", "汽油", "汽油", "휘발유", "ガソリン"}},
};
std::atomic<int> language{-1};  // place in kLanguages, -1 for English
uint32_t languageHash = 0;

void readLanguage() {
    uint64_t r = 0;
    if (!call(N_LANGUAGE, nullptr, 0, &r, 1) || static_cast<uint32_t>(r) == languageHash) return;
    languageHash = static_cast<uint32_t>(r);
    int now = -1;
    for (size_t i = 0; i < std::size(kLanguages); i++) if (languageHash == kLanguages[i] || (languageHash == kSpanishMexico && kLanguages[i] == 0xC15B10C4)) now = static_cast<int>(i);
    log(VISE_LOG_INFO, "language %08X", languageHash);
    if (language.exchange(now) == now) return;
    for (Weapon& w : weapons) w.textDone = false;
}
const char* nameOf(const Weapon& w, uint32_t key) {
    const int l = language.load();
    if (l >= 0 && !w.named) for (const OwnName& n : kOwnNames) if (n.key == key) return n.in[l];
    return w.label;
}

void setName(Weapon& w) {
    w.textDone = true;
    uint64_t r = 0;
    const uint32_t key = w.ammo ? w.ammo : w.key;
    const uint64_t a[1] = {key}, b[2] = {key, reinterpret_cast<uintptr_t>(nameOf(w, key))};
    if (w.ammo && !w.ownText && call(N_LABEL, a, 1, &r, 1) && (r & 0xff)) return;  // the game has a name of its own
    const bool ok = call(N_TEXT_SET, b, 2, &r, 1) && static_cast<int32_t>(r) == 1;
    w.ownText = ok;
    log(ok ? VISE_LOG_INFO : VISE_LOG_WARN, "%s: %s, set own name: %d", w.name, w.ammo ? "no ammo name in the game" : "shares its name in the game", ok ? 1 : 0);
}

// Keeps the homing launcher on `ammo`; the player cannot choose, so RPG rockets are never fired from it. The game needs a
// moment for the change. A few tries per ammo count, so this never fights the game.
void keepRockets(Weapon& w, const uint64_t* ped, int count) {
    if (count != w.lastAmmo || w.owned != 1) w.loadTries = 0;
    const uint64_t s[4] = {ped[0], ped[1], w.key, w.ammo};
    uint64_t r = 0, guid[2]{};
    if (!call(N_INVENTORY, ped, 2, &r, 1)) return;
    const uint64_t f[2] = {r, w.key}, g[3] = {ped[0], ped[1], reinterpret_cast<uintptr_t>(guid)};
    if (!call(N_FIND, f, 2, guid, 2) || (!guid[0] && !guid[1]) || !call(N_LOADED, g, 3, &r, 1) || !r) return;
    if (static_cast<uint32_t>(r) == w.ammo) {
        if (!w.loadLogged) log(VISE_LOG_INFO, "%s: loads homing rockets", w.name);
        w.loadLogged = true;
        return;
    }
    if (w.loadTries > kLoadTries) return;
    if (w.loadTries++ == kLoadTries) log(VISE_LOG_WARN, "%s: does not load homing rockets", w.name);
    else call(N_LOAD, s, 4, &r, 0);
}
// The inventory holds its limits: defaults for long and short arms (2, 2), then melee and its default (1, 1).
void raiseMelee(const uint64_t* ped) {
    static const uint8_t want[14] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0xB1, 0x00, 0x78, 0x00, 0x00};
    uint8_t head[sizeof(want)]{};
    uint64_t id = 0;
    uintptr_t all = 0;
    if (meleeMax <= 1 || !rd(base + kInventories, all) || !all || !call(N_INVENTORY, ped, 2, &id, 1) || !rd(base + kInventoryRva, head) || std::memcmp(head, want, sizeof(head))) return;
    const uintptr_t inventory = reinterpret_cast<uintptr_t (*)(uintptr_t, uint32_t)>(base + kInventoryRva)(all, static_cast<uint32_t>(id));
    uint32_t v[4]{}, number = 0;
    if (!inventory || !rd(inventory + 8, number) || !rd(inventory + 0x3CC, v)) {
        if (++meleeMisses == 40) log(VISE_LOG_WARN, "melee limit: no inventory found for number %X", static_cast<uint32_t>(id));
        return;
    }
    if (v[2] == meleeMax || v[2] == kRoom) return;
    if (number != static_cast<uint32_t>(id) || v[0] != 2 || v[1] != 2 || v[2] != 1 || v[3] != 1) {
        log(VISE_LOG_WARN, "melee limit left alone: found %u %u %u %u", v[0], v[1], v[2], v[3]);
        meleeMax = 1;
        manyMelee = false;
        return;
    }
    if (!wr(inventory + 0x3D4, meleeMax)) return;
    if (!meleeLogged) log(VISE_LOG_INFO, "melee weapons to carry: 1 -> %u", meleeMax);
    meleeLogged = true;
}

// Anywhere in the player's inventory, also when the ped does not have it because it was put away.
bool inInventory(const uint64_t* ped, uint32_t key) {
    uint64_t id = 0, guid[2]{};
    if (!call(N_INVENTORY, ped, 2, &id, 1)) return false;
    const uint64_t f[2] = {id, key};
    return call(N_FIND, f, 2, guid, 2) && (guid[0] || guid[1]);
}

int roundsOf(const uint64_t* ped, uint32_t ammo) {
    const uint64_t a[3] = {ped[0], ped[1], ammo};
    uint64_t r = 0;
    return call(N_AMMO, a, 3, &r, 1) ? static_cast<int32_t>(r) : 0;
}
void watchPlayer() {
    uint64_t ped[2]{}, r = 0;
    if (!call(N_PED, nullptr, 0, ped, 2) || (!ped[0] && !ped[1])) {
        for (Weapon& w : weapons) { w.sell = false; w.owned = -1; }
        return;
    }
    const bool other = ped[0] != lastPed[0] || ped[1] != lastPed[1];
    std::memcpy(lastPed, ped, sizeof(ped));
    raiseMelee(ped);
    for (Weapon& w : weapons) {
        if (!w.on) continue;
        if (other) w.owned = w.lastAmmo = -1;
        if (w.normal) {
            const int n = roundsOf(ped, w.ammo);
            if (w.lastAmmo >= 0 && n > w.lastAmmo) log(VISE_LOG_INFO, "%s: %d -> %d", w.name, w.lastAmmo, n);
            w.lastAmmo = n;
            continue;
        }
        const uint64_t h[5] = {ped[0], ped[1], w.key, 0, 0}, m[3] = {ped[0], ped[1], w.ammo}, c[3] = {ped[0], ped[1], w.key};
        if (!call(N_HAS, h, 5, &r, 1)) { w.sell = false; continue; }
        const int now = (r & 0xff) ? 1 : 0;
        const bool offered = !now && menuDone && !w.thrown && (!w.root || w.bareRoot), away = offered && inInventory(ped, w.key);
        w.sell = offered && !away;
        if (away && !w.awayLogged) log(VISE_LOG_INFO, "%s: put away somewhere, not for sale", w.name);
        w.awayLogged = away;
        const int count = !w.ammo ? 0 : call(N_AMMO, m, 3, &r, 1) ? static_cast<int32_t>(r) : -1;
        if (now != w.owned) {
            const int clip = now && w.ammo && call(N_CLIP, c, 3, &r, 1) ? static_cast<int32_t>(r) : -1;
            if (!w.ammo) log(VISE_LOG_INFO, "%s: %s", w.name, now ? "owned" : "not owned");
            else if (now) log(VISE_LOG_INFO, "%s: owned, ammo %d, magazine %d", w.name, count, clip);
            else log(VISE_LOG_INFO, "%s: not owned, the shop may sell it (ammo %d)", w.name, count);
        }
        if (now && w.lastAmmo >= 0 && count > w.lastAmmo) log(VISE_LOG_INFO, "%s: ammo %d -> %d", w.name, w.lastAmmo, count);
        if (w.fires && now) keepRockets(w, ped, count);
        w.owned = now;
        w.lastAmmo = count;
    }
    if (const uint32_t n = stayed.exchange(0, std::memory_order_relaxed); n && !stayedLogged) { stayedLogged = true; log(VISE_LOG_INFO, "melee weapons stay with the player at a car: %u", n); }
    if (const uint32_t k = keptKey.exchange(0, std::memory_order_relaxed); k && !keptLogged) { keptLogged = true; log(VISE_LOG_INFO, "melee weapon %08X kept above the melee limit", k); }
    if (const uint32_t k = refusedKey.exchange(0, std::memory_order_acquire))
        for (Weapon& w : weapons) if (w.key == k && !w.refusedLogged) { w.refusedLogged = true; log(VISE_LOG_INFO, "%s: the game says it does not fit (%X)", w.name, refusedAt.load(std::memory_order_relaxed)); }
    if (!askedLogged && asked.load(std::memory_order_relaxed)) { askedLogged = true; log(VISE_LOG_INFO, "%s", "the shop asked for a weapon's root component"); }
    if (!entryLogged && entries.load(std::memory_order_relaxed)) { entryLogged = true; log(VISE_LOG_INFO, "%s", "the shop looked for an owned weapon and found it"); }
}

// What decides whether a weapon is put away or dropped: a flag of the weapon, and the slot in its type's attributes.
struct Carry { uintptr_t flags, slot; uint32_t flagBits, kind; uint32_t words[12]; };
constexpr uint32_t kDropBit = 2;  // flag 0x81
bool readCarry(uint32_t key, Carry& c) {
    using SpecFn = uintptr_t (*)(uint32_t);
    const uintptr_t spec = reinterpret_cast<SpecFn>(base + kSpecRva)(key);
    uintptr_t type = 0, data = 0, list = 0;
    uint32_t n = 0;
    if (!spec || !rd(spec + 0x28, type) || !rd(type + 0x10, data) || !rd(data + 0x30, c.kind) || !rd(data + 0x434, n) || !n || n > 64 || !rd(data + 0x438, list)) return false;
    c.flags = spec + 0x84;
    if (!rd(c.flags, c.flagBits)) return false;
    for (uint32_t i = 0; i < n; i++) {
        uint32_t name = 0;
        if (!rd(list + i * sizeof(uintptr_t), c.slot) || !rd(c.slot + 8, name)) return false;
        if (name == kSlotName) return rd(c.slot, c.words);
    }
    return false;
}
// Writes only when this weapon and the baton differ exactly as known. The class (kind) decides how many the player may
// carry and stays: 1 is melee, golf clubs have one of their own, the rest has the binoculars'.
// A surprise leaves the weapon as the game has it.
constexpr uint32_t kKindGolf = 4;
void makeStowable(Weapon& w) {
    Carry mine{}, ref{}, tool{};
    if (!w.stow || !readCarry(w.key, mine) || !readCarry(kBaton, ref)) return;
    const bool done = !(mine.flagBits & kDropBit);
    if (done && w.stowLogged) return;
    int at = -1, slots = 0;
    for (int i = 4; i < 12; i++) if (ref.words[i] == kSlotMelee) { at = i; slots++; }
    const bool known = !done && slots == 1 && !(ref.flagBits & kDropBit) && (mine.kind == ref.kind || mine.kind == kKindGolf || (readCarry(kBinoculars, tool) && mine.kind == tool.kind)) &&
                       (mine.words[at] == kSlotHand || mine.words[at] == kSlotMelee);
    const bool ok = known && (mine.words[at] == kSlotMelee || wr(mine.slot + static_cast<uintptr_t>(at) * 4, kSlotMelee)) && wr(mine.flags, mine.flagBits & ~kDropBit);
    if (!ok) {
        w.stow = false;
        log(VISE_LOG_WARN, "%s: cannot be put away, its carry data looks different", w.name);
        for (const Carry* c : {&mine, &ref})
            log(VISE_LOG_INFO, "carry data: flags %08X kind %X slot %X %X %X %X | %X %X %X %X | %X %X %X %X", c->flagBits, c->kind, c->words[0], c->words[1], c->words[2], c->words[3], c->words[4],
                c->words[5], c->words[6], c->words[7], c->words[8], c->words[9], c->words[10], c->words[11]);
    } else if (!w.stowLogged) log(VISE_LOG_INFO, "%s: can be put away (kind %u)", w.name, mine.kind);
    w.stowLogged = true;
}

// The shop shows ammo as a 3D model and a picture, both named in the item's record. Where the game has none, or one that does
// not exist, the ammo borrows from another kind: a box of pistol rounds for the cartridges, of shotgun shells for the flares.
// The sniper ammo gets the picture of the normal one, but the box of the other non-lethal rifle ammo.
void giveModel(Weapon& w) {
    uintptr_t db = 0;
    uint64_t model = 0, other = 0, r = 0;
    uint32_t pic = 0, otherPic = 0;
    const uint32_t lender = w.ammo == 0x7EE6CAA1 ? kPistolAmmo : w.ammo == 0x171F0CF9 ? kShotgunAmmo : w.normal;
    if (!lender || !rd(base + kItemDb, db) || !db || db == w.modelDb) return;
    const uintptr_t mine = itemDef(db, w.ammo), from = itemDef(db, lender);
    if (!mine || !rd(mine + 0x20, model) || !rd(mine + 0x28, pic)) return;
    if (model && !call(N_MODEL, &model, 1, &r, 1)) return;
    const bool there = model && (r & 0xff);
    w.modelDb = db;
    if ((there && w.ammo != 0x171F0CF9) || !from || !rd(from + 0x20, other) || !rd(from + 0x28, otherPic) || !other) return;
    uint64_t box = 0;
    if (const uintptr_t soft = w.ammo == 0x8328416B ? itemDef(db, 0x30240037) : 0; soft && rd(soft + 0x20, box) && box && call(N_MODEL, &box, 1, &r, 1) && (r & 0xff)) other = box;
    if (!wr(mine + 0x20, other) || (!pic && otherPic && !wr(mine + 0x28, otherPic))) return;
    log(VISE_LOG_INFO, "%s: ammo borrows the model of %08X%s (own model: %s)", w.name, box && other == box ? 0x30240037 : lender, pic ? "" : " and its picture", !model ? "none" : there ? "exists" : "missing");
}
// true when the weapon can be listed or is left out; false means later
bool prepare(Weapon& w) {
    if (!w.on) return true;
    if ((!w.normal && !yes(N_VALID, w.key)) || !checkAmmo(w) || !checkSlot(w)) return !w.on;
    raiseLimit(w);
    giveModel(w);
    makeStowable(w);
    const uintptr_t before = w.ammoCostDb;
    if ((!w.normal && setCosts(w, w.key, w.weaponCostDb) != 1) || (w.root && setCosts(w, w.root, w.rootCostDb) != 1) ||
        (w.ammo && (w.thrown ? setThrownCost(w) : setCosts(w, w.ammo, w.ammoCostDb)) != 1)) return !w.on;
    if (w.ammoCostDb != before && w.thrown) log(VISE_LOG_INFO, "%s: $%u each", w.name, w.ammoPrice);
    else if (w.ammoCostDb != before && w.normal) log(VISE_LOG_INFO, "%s: %u for $%u", w.name, w.pack, w.ammoPrice);
    else if (w.ammoCostDb != before) log(VISE_LOG_INFO, "%s: $%u, ammo %u for $%u", w.name, w.price, w.pack, w.ammoPrice);
    if (w.label[0] && !w.textDone) setName(w);
    int gun = unlock(w.key);
    if (gun == 1 && w.root) gun = unlock(w.root);
    if (gun == 1 && w.fires && !ammoOfHook.on) gun = unlock(w.fires);
    const int rounds = gun == 1 && w.ammo ? unlock(w.ammo) : gun;
    if (rounds < 0) leaveOut(w, "the game has no unlock record for it");
    if (rounds) return true;
    if (!waitLogged) log(VISE_LOG_INFO, "%s: not unlocked yet, trying again", w.name);
    waitLogged = true;
    return false;
}

// 1 found, 0 not there yet, -1 other build. Native runners append sections of their own, so the image may be larger.
int findGame(vise_target_image_info_v1& img) {
    img = {};
    img.size = sizeof(img);
    if (api->target_image(api->ctx, &img) != VISE_OK || !img.base_address) return 0;
    if (img.image_size < kImageSize || img.coff_timestamp != kImageStamp) return -1;
    base = static_cast<uintptr_t>(img.base_address);
    if (img.image_size != kImageSize) log(VISE_LOG_INFO, "game image is larger than usual: %llu bytes", static_cast<unsigned long long>(img.image_size));
    return 1;
}
// At plugin start, before the game has loaded its databases and long before the first tick.
void watchLoader() {
    uintptr_t db = 0;
    vise_target_image_info_v1 img;
    const int game = findGame(img);
    if (game < 0) return;  // work() says so
    vise_status_t s = game ? place(mountHook) : VISE_ERR_UNAVAILABLE;
    if (game && place(settleHook) == VISE_OK && s != VISE_OK) {
        log(VISE_LOG_INFO, "carry limits: the first place in the game's loader is taken (%s), using the second", vise_status_name(s));
        s = VISE_OK;
    }
    if (s != VISE_OK) log(VISE_LOG_WARN, "carry limits come late (%s): ammo above the game's own limit is cut down at game start. Another mod may be in the way", vise_status_name(s));
    else if (rd(base + kItemDb, db) && db) log(VISE_LOG_INFO, "%s", "the item database was there before this mod");
    if (game && meleeMax > 1)
        if (const vise_status_t f = place(fitsHook); f != VISE_OK) log(VISE_LOG_WARN, "melee weapons above the game's own limit may be lost when a save is loaded (%s)", vise_status_name(f));
}

// VISE stops all of the game's threads for each hook, about 0.1 s every time. In the game that is one long pause, at the
// start nobody notices. What does not work here is tried again by install(), which also says so in the log.
void placeEarly() {
    if (!base) return;
    LARGE_INTEGER t{};
    QueryPerformanceCounter(&t);
    int n = 0;
    const auto put = [&](Hook& h) { const bool ok = place(h) == VISE_OK; n += ok; return ok; };
    put(rootHook);
    put(ammoOfHook);
    bool can = false;
    for (const Weapon& w : weapons) can = can || (w.on && w.category);
    if (can) {
        put(toolHook);
        if (put(displayHooks[0])) put(displayHooks[1]);
    }
    if (meleeMax > 1 && put(lockerHooks[0]) && put(lockerHooks[1])) put(carHook);
    for (Hook& h : ownedHooks) if (!put(h)) break;
    log(VISE_LOG_INFO, "%d hooks set at the start in %.0f ms", n, msSince(t));
}

// Otherwise the log would stay silent while nothing appears in the shop. Once, after about two minutes in the game.
bool allAmmo = false, alone = false;  // [max_ammo] is on; nothing to sell beside it
int waited = 0;
double setUpMs = 0, hooksMs = 0;  // the one long pause this mod causes, for the log
bool setUpLogged = false;
void stillWaiting(const char* what) {
    if (++waited == 120) log(VISE_LOG_WARN, "still waiting for %s, nothing is in the shop yet. If it stays like this, try it without other mods", what);
}
void work() {
    if (!base) {
        vise_target_image_info_v1 img;
        const int game = findGame(img);
        if (game < 0) {
            char why[96];
            std::snprintf(why, sizeof(why), "other game build (%llu bytes, time stamp %08X)", static_cast<unsigned long long>(img.image_size), img.coff_timestamp);
            return refuse(why, "it needs GTA VI 1.0.2.1");
        }
        if (!game) return;
    }
    readLanguage();
    for (AmmoLimit& a : ammoLimits) raiseLimit(a);  // needs none of the shop's hooks
    addToStores();  // neither does this
    if (stopped) return;
    // Hooks first: without them the shop would only show the weapons as sold out.
    LARGE_INTEGER t{};
    QueryPerformanceCounter(&t);
    const bool had = hooksReady;
    if (!had) hooksReady = install();
    if (!had) hooksMs += msSince(t);
    if (!hooksReady) {
        if (!stopped) stillWaiting("the weapon data or a free moment for the hooks");
        return;
    }
    bool ready = true, any = false;
    for (Weapon& w : weapons) {
        ready = prepare(w) && ready;
        if (stopped) return;
        any = any || w.on;
    }
    if (!any && !allAmmo && !adrenaline.on) return refuse("no weapon left to sell", "all are switched off in the .ini or were left out");
    if (!any) {
        if (!alone) log(VISE_LOG_INFO, "no weapon left to sell, only %s", !adrenaline.on ? "the ammo limits stay active" : allAmmo ? "the ammo limits and the adrenaline stay active" : "the adrenaline stays active");
        alone = true;
        return;
    }
    if (!ready) return stillWaiting("the unlocks and prices");
    const int added = addToShop();
    if (added == 1) addToLocker();
    else if (!added) stillWaiting("the shop's menu");
}

void VISE_CALL tick(void*, double dt) {
    if (stopped) return;
    workWait -= dt;
    ownWait -= dt;
    if (workWait <= 0) {
        workWait = 1.0;
        LARGE_INTEGER t{};
        QueryPerformanceCounter(&t);
        work();
        if (!setUpLogged) setUpMs += msSince(t);
        if (!setUpLogged && menuDone) { setUpLogged = true; log(VISE_LOG_INFO, "set up in %.0f ms, %.0f ms of it for the hooks", setUpMs, hooksMs); }
    }
    if (!stopped && hooksReady && ownWait <= 0) { ownWait = 0.25; watchPlayer(); }
}

// Full path of this plugin with the file name replaced; empty when unknown.
bool beside(const char* name, char (&path)[MAX_PATH]) {
    HMODULE self = nullptr;
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>(&tick), &self)) return false;
    const DWORD n = GetModuleFileNameA(self, path, MAX_PATH);
    char* slash = n && n < MAX_PATH ? std::strrchr(path, '\\') : nullptr;
    return slash && !strcpy_s(slash + 1, static_cast<size_t>(path + MAX_PATH - slash - 1), name);
}
// Beside a predecessor this mod does nothing but say so on the screen, with the full path of each file. The time counts
// from the first tick, when the loading screens are over. The texts are written before the overlay thread can read them.
constexpr double kNoticeSeconds = 60;
constexpr const char* kOldPlugins[] = {"coil-shocker.asi", "coil-shocker-native.asi", "coil-shocker-root.asi", "coil-shocker-owned.asi", "coil-shocker-ammo.asi", "flare-gun.asi"};
char noticePaths[std::size(kOldPlugins)][MAX_PATH * 3];  // UTF-8
int noticeCount = 0;
std::atomic<double> noticeTime{0};
vise_handle_t hudHandle{};

// Finds the predecessors in this folder; `names` is for the log, which gets no paths because people post it.
bool oldPlugins(char (&names)[160]) {
    char path[MAX_PATH]{};
    names[0] = 0;
    for (const char* name : kOldPlugins) {
        if (!beside(name, path) || GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) continue;
        if (names[0]) strcat_s(names, ", ");
        strcat_s(names, name);
        wchar_t wide[MAX_PATH]{};
        char (&out)[MAX_PATH * 3] = noticePaths[noticeCount++];
        if (!MultiByteToWideChar(CP_ACP, 0, path, -1, wide, MAX_PATH) || !WideCharToMultiByte(CP_UTF8, 0, wide, -1, out, sizeof(out), nullptr, nullptr)) strcpy_s(out, name);
    }
    return names[0] != 0;
}

void VISE_CALL noticeTick(void*, double dt) { noticeTime.store(noticeTime.load(std::memory_order_relaxed) + dt, std::memory_order_relaxed); }
void VISE_CALL noticeHud(void*, const vise_draw_api_v1* d) {
    const double t = noticeTime.load(std::memory_order_relaxed);
    if (t <= 0 || t > kNoticeSeconds || !d || d->size < offsetof(vise_draw_api_v1, measure_text) + sizeof(d->measure_text) ||
        !d->draw_rect || !d->draw_text || !d->measure_text) return;
    vise_str_view_t lines[2 + std::size(kOldPlugins)] = {sv("Special Weapons Buyable is switched off"),
                                                         sv("The old mod is still installed. Close the game and delete:")};
    const int count = 2 + noticeCount;
    for (int i = 2; i < count; i++) lines[i] = sv(noticePaths[i - 2]);
    // Text of 1/36 screen height; a line that would not fit gets smaller, long paths for example.
    const float size = d->viewport_height / 36, room = d->viewport_width * 0.8f;
    float scale[std::size(lines)]{}, widest = 0;
    for (int i = 0; i < count; i++) {
        float w = 0, h = 0;
        d->measure_text(d->ctx, lines[i], 1.0f, &w, &h);
        if (!(w > 0) || !(h > 0)) return;
        scale[i] = size / h * w > room ? room / w : size / h;
        widest = scale[i] * w > widest ? scale[i] * w : widest;
    }
    if (!(widest > 0)) return;
    const float line = size * 1.35f, pad = size;
    const float w = widest + 2 * pad, h = static_cast<float>(count) * line + 2 * pad, x = (d->viewport_width - w) / 2, y = d->viewport_height * 0.12f;
    d->draw_rect(d->ctx, x, y, w, h, 0.08f, 0.07f, 0.12f, 0.92f, 8);
    d->draw_rect(d->ctx, x, y, pad * 0.3f, h, 1.0f, 0.42f, 0.24f, 1, 0);
    for (int i = 0; i < count; i++)
        d->draw_text(d->ctx, x + pad, y + pad + static_cast<float>(i) * line, lines[i], scale[i], 1, i == 1 ? 1.0f : 0.77f, i == 1 ? 1.0f : 0.24f, 1, VISE_TEXT_ALIGN_LEFT);
}
bool showNotice(const vise_host_api_v1* host) {
    if (host->size < offsetof(vise_host_api_v1, unregister_hud) + sizeof(host->unregister_hud) || !host->register_hud || !host->unregister_hud) return false;
    int32_t can = 0;
    host->query_capability(host->ctx, sv("overlay_draw"), &can);
    if (!can) return false;
    if (host->register_hud(host->ctx, noticeHud, nullptr, &hudHandle) != VISE_OK) { hudHandle = {}; return false; }
    if (host->register_tick(host->ctx, noticeTick, nullptr, &tickHandle) == VISE_OK) return true;
    host->unregister_hud(host->ctx, hudHandle);
    hudHandle = {};
    return false;
}
void readIni() {
    char path[MAX_PATH]{};
    if (!beside("special-weapons-buyable.ini", path)) return;
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) log(VISE_LOG_WARN, "%s", "special-weapons-buyable.ini not found beside the .asi, using the defaults");
    if (const UINT n = GetPrivateProfileIntA("melee", "carry", static_cast<INT>(meleeMax), path); n >= 1 && n <= 10) meleeMax = n;
    const auto read = [&](const char* section, const char* k, uint32_t lo, uint32_t hi, uint32_t& v) {
        const UINT n = GetPrivateProfileIntA(section, k, static_cast<INT>(v), path);
        if (n >= lo && n <= hi) v = n;
        else log(VISE_LOG_WARN, "[%s] %s=%d ignored, allowed is %u to %u", section, k, static_cast<int>(n), lo, hi);
    };
    allAmmo = GetPrivateProfileIntA("max_ammo", "enabled", 0, path) == 1;  // off unless asked for
    if (allAmmo) for (AmmoLimit& a : ammoLimits) read("max_ammo", a.key, a.stockMax, kMostAmmo, a.maxAmmo);
    log(VISE_LOG_INFO, "ammo limits of the game's own weapons: %s", allAmmo ? "on, values from [max_ammo]" : "off (enabled=0 in [max_ammo])");
    adrenaline.on = GetPrivateProfileIntA(adrenaline.section, "enabled", 0, path) == 1;  // off unless asked for, too
    if (adrenaline.on) {
        read(adrenaline.section, "price", 1, 100000, adrenaline.price);
        log(VISE_LOG_INFO, "Adrenaline in convenience stores: on, $%u", adrenaline.price);
    } else log(VISE_LOG_INFO, "%s", "Adrenaline in convenience stores: off (enabled=0 in [adrenaline])");
    for (Weapon& w : weapons) {
        const auto number = [&](const char* k, uint32_t lo, uint32_t hi, uint32_t& v) { read(w.section, k, lo, hi, v); };
        uint32_t on = 1;
        number("enabled", 0, 1, on);
        w.on = on != 0;
        if (w.thrown) {
            number("price", 1, 100000, w.ammoPrice);
            w.price = w.ammoPrice;
        }
        else {
            if (!w.normal) number("price", 1, 10000000, w.price);
            if (w.stowable) {
                uint32_t stow = 1;
                number("stowable", 0, 1, stow);
                w.stow = stow != 0;
            }
            if (!w.ammo && !w.label[0]) continue;
        }
        if (!w.thrown && w.ammo) {
            number("ammo_pack", 1, w.stockMax, w.pack);
            number("ammo_price", 1, 100000, w.ammoPrice);
        }
        if (w.ammo) number("ammo_max", w.stockMax, kMostAmmo, w.maxAmmo);
        char name[sizeof(w.label)]{};
        if (GetPrivateProfileStringA(w.section, w.ammo ? "ammo_name" : "name", "", name, sizeof(name), path) && std::strcmp(name, w.label)) {
            std::memcpy(w.label, name, sizeof(name));
            w.named = true;
        }
    }
}
}  // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info) {
    if (!host || !info || host->abi_major != 1 || host->abi_minor < 6 ||
        host->size < offsetof(vise_host_api_v1, unregister_hook) + sizeof(host->unregister_hook) || !host->log || !host->register_tick ||
        !host->invoke_native || !host->target_image || !host->register_hook || !host->unregister_hook || !host->query_capability)
    {
        if (host && host->abi_major == 1 && host->size >= offsetof(vise_host_api_v1, log) + sizeof(host->log) && host->log) {
            api = host;
            log(VISE_LOG_WARN, "%s", "inactive: this VISE is too old for the mod, update VISE");
        }
        return VISE_ERR_ABI_MISMATCH;
    }
    api = host;
    info->size = sizeof(*info);
    info->abi_major = 1;
    info->abi_minor = 6;
    info->name = sv("Special Weapons Buyable");
    info->version = sv(kVersion);
    info->author = sv("Solilord");
    int32_t hooks = 0;
    host->query_capability(host->ctx, sv("hooks"), &hooks);
    if (!hooks) {
        log(VISE_LOG_WARN, "%s", "inactive: VISE reports no hooks capability, update VISE");
        return VISE_ERR_NOT_SUPPORTED;
    }
    if (char old[160]; oldPlugins(old)) {
        log(VISE_LOG_WARN, "inactive: delete %s, this mod replaces it", old);
        return showNotice(host) ? VISE_OK : VISE_ERR_ALREADY_REGISTERED;  // the notice needs a loaded plugin
    }
    log(VISE_LOG_INFO, "Special Weapons Buyable %s loaded", kVersion);
    readIni();
    if (char other[MAX_PATH]; GetModuleHandleA("vi-ammo-capacity.asi") || (beside("vi-ammo-capacity.asi", other) && GetFileAttributesA(other) != INVALID_FILE_ATTRIBUTES))
        log(VISE_LOG_WARN, "%s", "vi-ammo-capacity.asi is installed too. Both mods set ammo limits, use only one of them");
    for (const Weapon& w : weapons)
        if (w.on && w.thrown) log(VISE_LOG_INFO, "%s: $%u each, up to %u", w.name, w.ammoPrice, w.maxAmmo);
        else if (w.on && !w.ammo) log(VISE_LOG_INFO, "%s: $%u", w.name, w.price);
        else if (w.on && w.normal) log(VISE_LOG_INFO, "%s: %u for $%u, up to %u", w.name, w.pack, w.ammoPrice, w.maxAmmo);
        else if (w.on) log(VISE_LOG_INFO, "%s: $%u, ammo %u for $%u, carry limit %u", w.name, w.price, w.pack, w.ammoPrice, w.maxAmmo);
        else log(VISE_LOG_INFO, "%s: switched off in the .ini", w.name);
    watchLoader();
    placeEarly();
    return host->register_tick(host->ctx, tick, nullptr, &tickHandle);
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host) {
    stopped = true;
    for (Weapon& w : weapons) w.sell = false;
    showOwned = false;
    manyMelee = false;
    if (host && hudHandle.id) host->unregister_hud(host->ctx, hudHandle);
    if (host && tickHandle.id && host->unregister_tick) host->unregister_tick(host->ctx, tickHandle);
}
