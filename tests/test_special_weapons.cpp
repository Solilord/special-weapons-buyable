// Offline test of the real special-weapons-buyable.asi. Does not start the game. Arguments: the .asi, scratch folder.
// A reserved block of memory stands in for the game image: databases as in 1.0.2.1, function heads the
// plugins check, and natives that go wrapper -> inner function like the game's, through VISE-like hooks.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include "vise.h"
using u8 = uint8_t; using u16 = uint16_t; using u32 = uint32_t; using u64 = uint64_t;
static std::vector<std::string> L;
#define C(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); for (auto& l : L) puts(l.c_str()); exit(1); } } while (0)

constexpr u32 FL = 0xCECD88AB, FA = 0x171F0CF9, CO = 0xF591E1D5, CA = 0x7EE6CAA1, PI = 0xA0F6D6A7, W1 = 0x241C85A2, RV = 0x64356159;
constexpr u32 MO = 0x517AB3F0, MA = 0x5633F9D5, FB = 0x82ACE2D4, FBA = 0x9AAA64AC, GR = 0x2144350E, BO = 0xF84B15C2, NT = 0x57A3A0FA;  // thrown ones: the shop sells their ammo
constexpr u32 FREE = 0x3B79583B, SHOP = 0xC96FEC6B, CASH = 0x7C407083, SET = 0x15812A9B, LOCK = 0xE7D23526, NP = 0xF9E83DE3, NA = 0x2F9051DA, TAG = 0xD3B360C4, NOSLOT = 0xA1212100;
constexpr u32 HO_ = 0x5DDF8E20, HR = 0x9021A6C9, HA = 0x67E45803, SP = 0x9C7767FE, SR = 0x96642AD7, SA = 0x785B097B, RP = 0x1FEF3CBD, RA = 0x96A68870, NL = 0xCDF8ECAA, NLA = 0x2BA14635;  // launchers have a root of their own
constexpr u32 NM = 0x44A9EE34, NLM = 0x127D5DA2, ST = 0x304358ED;  // melee: shop page, locker page, the baton that is there
struct Melee { u32 key, root, price; }; constexpr Melee melee[] = {{0x29E48687, 0x9AFD79FB, 50}, {0xA856495A, 0x35403F5D, 25}, {0xED6E6008, 0x9C7E66A5, 50}, {0x25DCBACC, 0x45684902, 50}};
// Round 4: sports things and tools. Only the basketball has a root of its own; the mini football has no price in the game.
constexpr u32 NG = 0x2C411649, BAG = 0xBFD0C5C4, BINO = 0xA120AF7B, TOOL = 0x2B264F7E, HELD = 0, SPORTS = 0, CLUB = 1, GOLF = 4, CAN = 0xA2FB1CAE, FUEL = 0x7E2CAA45;  // gear page, a line that is there; classes as read in the game
struct Toy { u32 key, root, stock, price, node, kind; }; constexpr Toy toys[] = {
    {0x0208AC5F, 0, 150, 150, NM, GOLF}, {0x2B14D923, 0, 150, 150, NM, GOLF}, {0x6D3C24F6, 0, 150, 150, NM, GOLF}, {0x1D1EABBB, 0, 150, 150, NM, GOLF}, {0x74FBF8D2, 0, 50, 50, NM, GOLF}, {0x7B806ACE, 0, 15, 15, NM, CLUB},
    {0xA2FB1CAE, 0, 25, 25, NG, HELD}, {0x48281305, 0, 25, 25, NG, SPORTS}, {0x665A20B5, 0x17B61137, 20, 20, NG, SPORTS}, {0x300AEA9F, 0, 15, 15, NG, SPORTS}, {0x9BFBEA47, 0, 0, 25, NG, SPORTS}, {0xC35C9BF1, 0, 15, 15, NG, SPORTS}};
constexpr int TOYS = sizeof(toys) / sizeof(toys[0]); static bool ownToy[TOYS], storedToy[TOYS];
static int toyOf(u32 k) { for (int i = 0; i < TOYS; i++) if (toys[i].key == k) return i; return -1; }
// Rubber rounds: a second ammo type three pistols take. The game itself loads them, in the wheel's modify menu.
constexpr u32 PA = 0x743D4F54, RUB = 0xC2A7045A, RIFLE = 0x30240037, SHELL = 0x3DF292D0, SNIPE = 0x8328416B;
struct Soft { u32 ammo, normal, pack, price; int max; const char* section; }; constexpr Soft softs[] = {{RUB, PA, 50, 36, 100, "rubber_pistol_ammo"}, {RIFLE, 0x0D05319F, 30, 32, 300, "rubber_rifle_ammo"}, {SHELL, 0x90083D3B, 10, 22, 100, "soft_shotgun_ammo"}, {SNIPE, 0x4C98087B, 20, 45, 80, "soft_sniper_ammo"}};
static bool isSoft(u32 a) { for (auto& s : softs) if (s.ammo == a) return true; return false; }
static bool isNormal(u32 a) { for (auto& s : softs) if (s.normal == a) return true; return false; }
// Convenience stores: a menu of their own. The game has a price for adrenaline, but no line for it; Zombix is on the page.
constexpr u32 STORE = 0x926C187C, NC = 0x324D1FFB, ZO = 0x2D06662E, AD = 0x11B52F05, SMOKES = 0x3C9C3511;
static u32 language = 0x742DDC13;  // en-us, also after the test for languages
static u32 inHand, pistolLoad, pistolSoon; static int32_t rubber, pistolRounds; static int pistolSets;
struct H { u64 ptr; u16 n, cap; u32 rest; };
struct Cur { u32 id, amount; };
struct Var { u32 id, pack, kind, pad; H cur, unl; };
struct Cost { u32 key, pad; u64 a, b; H v; };
struct Src { u32 key, node; };
struct Menu { u32 key, tag, flags, pres, other, group; };
struct Lim { int64_t max; u32 slot, pad; };
struct Item { u64 guid[2]; u32 item; u8 parent[16]; u32 slot, eq, pad; u64 f30; u32 qty, f3c; };
struct Frame { const u64* args; u64* ret; int32_t argc; };

static u8* G;                         // fake image
static u64 slots[32];                 // where each patched function jumps
static std::map<u64, int> fnAt;       // rva -> slot
static std::map<u64, u64> hooked;     // handle -> rva
static std::map<u64, u64> before;     // rva -> previous slot value
static u64 nextHandle = 100;
static std::map<u32, u32> visePrice; static bool own[2], stored[2], rootOfFlare; static u64 invGuid[2][2] = {{1, 11}, {2, 22}};
static bool refuseAmmoOf, ownHoming; static u32 loaded, soon; static bool stuck, ownMelee; static int32_t homingRockets, rpgRockets; static int ammoSets; static bool oddRoot; static u32 noUnlock; static int32_t ammoCount; static int refuseInner; static u32 slotMaxForced; static bool noHooks;
static std::map<u32, std::string> texts;
static vise_tick_fn ticks[4]; static int nTicks;

template <class T> T* arr(size_t n) { return static_cast<T*>(calloc(n ? n : 1, sizeof(T))); }
static void* commit(u64 rva, size_t n) { void* p = VirtualAlloc(G + rva, n, MEM_COMMIT, PAGE_EXECUTE_READWRITE); C(p); return G + rva; }
template <class T> T& at(u64 rva) { commit(rva, sizeof(T)); return *reinterpret_cast<T*>(G + rva); }
static void* gameAlloc(u64 align, u64 n) { void* p = _aligned_malloc(n, align); if (p) memset(p, 0xCD, n); return p; }

// Function: the real first bytes, then undo what they did and jump through slots[i].
static void func(u64 rva, std::vector<u8> head, std::vector<u8> undo, void* target) {
    const int i = static_cast<int>(fnAt.size()); fnAt[rva] = i; slots[i] = reinterpret_cast<u64>(target);
    u8* p = static_cast<u8*>(commit(rva, 64));
    memcpy(p, head.data(), head.size()); p += head.size();
    memcpy(p, undo.data(), undo.size()); p += undo.size();
    const u64 s = reinterpret_cast<u64>(&slots[i]);
    *p++ = 0x48; *p++ = 0xB8; memcpy(p, &s, 8); p += 8; *p++ = 0xFF; *p++ = 0x20;  // mov rax,&slot; jmp [rax]
}
static u32 gRoot(u32 w) { if (const int t = toyOf(w); t >= 0) return toys[t].root; for (auto& m : melee) if (m.key == w) return m.root; return w == PI ? 0xB4728725 : w == W1 ? 0xD01BFE8C : w == FL && rootOfFlare ? 0x1234 : w == HO_ ? HR : w == SP ? (oddRoot ? 0x77 : SR) : 0; }
// Weapon specs: flags at +0x74, type at +0x28; the type's data at +0x10 has the carry class and the list of attributes.
constexpr u32 SLOT = 0x621B30ED, HAND = 0xE2E6A20D, STOW = 0x3B8F078A;
static u32 lastKey; static std::map<u32, u8*> specs;
static u8* gSpec(u32 k) { lastKey = k; auto i = specs.find(k); return i == specs.end() ? nullptr : i->second; }
static u32* slotOf(u32 k) { u8* d = *reinterpret_cast<u8**>(*reinterpret_cast<u8**>(specs[k] + 0x28) + 0x10); u8** a = *reinterpret_cast<u8***>(d + 0x438); return reinterpret_cast<u32*>(a[1] + 0x18); }
static u32* flagOf(u32 k) { return reinterpret_cast<u32*>(specs[k] + 0x84); }
static u8* specType(u32 slot, u32 kind = CLUB) {
    u8 *t = arr<u8>(0x130), *d = arr<u8>(0x500), **a = arr<u8*>(3); *reinterpret_cast<u8**>(t + 0x10) = d; *reinterpret_cast<u32*>(d + 0x30) = kind; *reinterpret_cast<u32*>(d + 0x434) = 3; *reinterpret_cast<u8***>(d + 0x438) = a;
    const u32 names[3] = {0xA8DFFE2B, SLOT, 0xB60A5655}; for (int i = 0; i < 3; i++) { a[i] = arr<u8>(0x40); *reinterpret_cast<u32*>(a[i] + 8) = names[i]; *reinterpret_cast<u32*>(a[i] + 0xC) = 0xE4DF46D5; *reinterpret_cast<u32*>(a[i] + 0x18) = i == 1 ? slot : 0x99; }
    return t;
}
static void spec(u32 k, u8* type, u32 flags) { u8* s = arr<u8>(0x100); *reinterpret_cast<u8**>(s + 0x28) = type; *reinterpret_cast<u32*>(s + 0x84) = flags; specs[k] = s; }
static u8* inventory; static u64 inventories; static u8* gInventory(u64 all, u32 id) { C(all == inventories); return id == 77 ? inventory : nullptr; }  // by inventory number, as the game's own item natives do
static u32& carried(int o) { return *reinterpret_cast<u32*>(inventory + o); }  // 3CC, 3D0 defaults long and short, 3D4 melee now, 3D8 its default
static u32 gAmmoOf(u32 k) { return k == FL ? FA : k == HO_ || k == RP ? RA : k == SP ? SA : k == CAN ? FUEL : k == CO ? CA : 0; }
static int who(const u64* g) { for (int i = 0; i < 2; i++) if (g && (own[i] || stored[i]) && g[0] == invGuid[i][0] && g[1] == invGuid[i][1]) return i; return -1; }
static int32_t gCount(u32, const u64*, u32) { return 0; }
static bool gEntry(u32, const u64*, u32, u32, void*) { return false; }
static bool gInUse(u32, const u64*) { return false; }
static u32 bagKey(const u64* g) { return g && g[1] == 8 ? g[0] == 1 ? ST : g[0] == 2 ? PI : g[0] >= 10 && g[0] < 14 ? melee[g[0] - 10].key : 0 : 0; }  // what else lies in the inventory
static bool gGet(u32, const u64* g, void* o) { if (const u32 k = bagKey(g)) { Item d{}; d.item = k; memcpy(o, &d, sizeof(d)); return true; } if (g && g[1] == 7 && g[0] >= 100 && g[0] < 100 + TOYS && ownToy[g[0] - 100]) { Item d{}; d.item = toys[g[0] - 100].key; memcpy(o, &d, sizeof(d)); return true; } const int i = who(g); if (i < 0) return false; Item d{}; d.item = i ? CO : FL; memcpy(o, &d, sizeof(d)); return true; }
template <class F> F inner(u64 rva) { return reinterpret_cast<F>(G + rva); }
static void hRoot(Frame* f) { f->ret[0] = inner<decltype(&gRoot)>(0x4AB3470)(static_cast<u32>(f->args[0])); }
static void hCount(Frame* f) { f->ret[0] = static_cast<u64>(static_cast<int64_t>(inner<decltype(&gCount)>(0x3EA83F0)(static_cast<u32>(f->args[0]), reinterpret_cast<u64*>(f->args[1]), static_cast<u32>(f->args[2])))); }
static void hEntry(Frame* f) { f->ret[0] = inner<decltype(&gEntry)>(0x3EA8280)(static_cast<u32>(f->args[0]), reinterpret_cast<u64*>(f->args[1]), static_cast<u32>(f->args[2]), static_cast<u32>(f->args[3]), reinterpret_cast<void*>(f->args[4])); }
static void hInUse(Frame* f) { f->ret[0] = inner<decltype(&gInUse)>(0x3EA7A50)(static_cast<u32>(f->args[0]), reinterpret_cast<u64*>(f->args[1])); }
static void hGet(Frame* f) { f->ret[0] = inner<decltype(&gGet)>(0x3EA7E90)(static_cast<u32>(f->args[0]), reinterpret_cast<u64*>(f->args[1]), reinterpret_cast<void*>(f->args[2])); }
static bool selectionOff, refuseLocker;
static bool refuseHud; static u32 carriedIn; static void hGroup(Frame* f) { f->ret[0] = 0x1234; } static void hPlace(Frame* f) { f->ret[0] = static_cast<u64>(static_cast<int64_t>(static_cast<int32_t>(carriedIn))); }
static bool refuseTool; static void hTool(Frame* f) { const u32 k = static_cast<u32>(f->args[0]); f->ret[0] = k == CAN || k == BINO; }
static void hMelee(Frame* f) { bool m = static_cast<u32>(f->args[0]) == ST; for (auto& w : melee) m = m || w.key == static_cast<u32>(f->args[0]); f->ret[0] = m; }
// The weapon wheel at a car hands over its changes: per weapon the inventory, its id and 1 put away, 2 to 4 take.
#pragma pack(push, 4)
struct Change { u64 head; u32 inventory; u64 guid[2]; u32 what; u8 chosen, pad[3]; int32_t slot; };
#pragma pack(pop)
static_assert(offsetof(Change, guid) == 0xC && offsetof(Change, what) == 0x1C && offsetof(Change, chosen) == 0x20);
struct Changes { u64 head; u32 count, pad; u32 stride, pad2; u64 rest[2]; Change* at[8]; };
static_assert(offsetof(Changes, count) == 8 && offsetof(Changes, stride) == 0x10 && offsetof(Changes, at) == 0x28);
static std::vector<u32> carOut, carIn; static bool refuseCar;
static void hCar(Frame* f) { C(f->args[0] == 5 && f->args[1] == 6); const Changes* c = reinterpret_cast<Changes*>(f->args[4]); for (u32 i = 0; c && i < c->count; i++) { const Change& x = *c->at[i]; if (x.what == 1) carOut.push_back(static_cast<u32>(x.guid[0])); else if (x.what) carIn.push_back(static_cast<u32>(x.guid[0])); } f->ret[0] = 1; }
static void hSelection(Frame* f) { f->ret[0] = selectionOff; }
static u64 script(u64 rva, std::vector<u64> a) { u64 r[4]{}; Frame f{a.data(), r, static_cast<int32_t>(a.size())}; reinterpret_cast<void (*)(Frame*)>(G + rva)(&f); return r[0]; }
static u64 rootOf(u32 w) { return script(0x4A82A90, {w}); }

// ---- databases
static u8* unlockByte(u32 k) {
    u8* db = *reinterpret_cast<u8**>(G + 0xA922F90); struct R { u32 k, p; u64 v; }; const u32 n = *reinterpret_cast<u32*>(db);
    R* r = *reinterpret_cast<R**>(db + 8); for (u32 i = k & (n - 1);; i = (i + 1) & (n - 1)) { if (r[i].k == k) return reinterpret_cast<u8*>(r[i].v); if (!r[i].k) return nullptr; }
}
static Cost* cost(u32 k) { u8* db = *reinterpret_cast<u8**>(G + 0xABB9AA8); H& h = *reinterpret_cast<H*>(db + 0x30); Cost* c = reinterpret_cast<Cost*>(h.ptr); for (int i = 0; i < h.n; i++) { C(!i || c[i - 1].key < c[i].key); if (c[i].key == k) return c + i; } return nullptr; }
static Lim* limits(u32 k, int& n) { u8* db = *reinterpret_cast<u8**>(G + 0xABB75A0); H& h = *reinterpret_cast<H*>(db + 0x58); for (int i = 0; i < h.n; i++) { u8* r = reinterpret_cast<u8*>(h.ptr) + i * 0x68; if (*reinterpret_cast<u32*>(r) == k) { H& l = *reinterpret_cast<H*>(r + 8 + 0x40); n = l.n; return reinterpret_cast<Lim*>(l.ptr); } } n = 0; return nullptr; }
static const u32 HOLDER = 0x7A2BBA25, HOLDERCAT = 0x11112222, CANCAT = 0x26CEFF83, GUNSLOT = 0x7A78C04D;
static u8* defOf(u32 k) { u8* db = *reinterpret_cast<u8**>(G + 0xABB75A0); H& h = *reinterpret_cast<H*>(db + 0x58); for (int i = 0; i < h.n; i++) { u8* r = reinterpret_cast<u8*>(h.ptr) + i * 0x68; if (*reinterpret_cast<u32*>(r) == k) return r + 8; } return nullptr; }
static std::vector<u32> canSlots() { u8* d = defOf(0xA2FB1CAE); H& h = *reinterpret_cast<H*>(*reinterpret_cast<u8**>(d) + 0x28); u32* p = reinterpret_cast<u32*>(h.ptr); return {p, p + h.n}; }
static bool slotIgnored = false; static size_t slotsEarly = 0;
static int limit(u32 k) { int n; Lim* l = limits(k, n); for (int i = 0; i < n; i++) if (l[i].slot == 0xB0117842) return static_cast<int>(l[i].max); return -1; }
static u8 *pistolNode, *ammoNode, *lockerNode, *thrownNode, *launchNode, *launchAmmoNode, *lockerLaunch, *meleeNode, *lockerMelee, *gearNode, *storeNode;
static u8* node(u32 key, std::vector<Menu> rows) { u8* n = arr<u8>(0x40); Menu* m = arr<Menu>(rows.size()); std::copy(rows.begin(), rows.end(), m); const u16 c = static_cast<u16>(rows.size()); *reinterpret_cast<u32*>(n) = key; *reinterpret_cast<H*>(n + 0x28) = {reinterpret_cast<u64>(m), c, c, 0}; return n; } static H *source, *lockerSource, *storeSource;
static std::vector<Menu> page(u8* node) { H& h = *reinterpret_cast<H*>(node + 0x28); Menu* m = reinterpret_cast<Menu*>(h.ptr); return {m, m + h.n}; }
static const Menu* onPage(u8* node, u32 k) { static std::vector<Menu> p; p = page(node); const Menu* f = nullptr; for (auto& m : p) if (m.key == k) { C(!f); f = &m; } return f; }
static u32 sourceNode(u32 k, const H* from = source) { Src* s = reinterpret_cast<Src*>(from->ptr); u32 r = 0; for (int i = 0; i < from->n; i++) { C(!i || s[i - 1].key < s[i].key); if (s[i].key == k) r = s[i].node; } return r; }
static Cost mk(u32 k, u32 pk, u32 amount, bool free) {
    Var* v = arr<Var>(2); int n = 0; if (free) { v[n].id = FREE; v[n].pack = pk; v[n++].kind = 0x537EE473; }
    Cur* c = arr<Cur>(1); *c = {CASH, amount}; v[n].id = SHOP; v[n].pack = pk; v[n].kind = 0x537EE473; v[n++].cur = {reinterpret_cast<u64>(c), 1, 1, 0};
    Cost r{}; r.key = k; r.v = {reinterpret_cast<u64>(v), static_cast<u16>(n), static_cast<u16>(n), 0}; return r;
}
static void menuDb() {
    u8* db = arr<u8>(256); Menu* g = arr<Menu>(8); const u32 pistols[8] = {0x63701876, 0x29EB8AE0, 0xB46F4EFE, 0x362C337E, 0x5875B5DC, 0x58A6DAA2, 0x9FCAD864, PI};
    for (int i = 0; i < 8; i++) g[i] = {pistols[i], TAG, 0, 0x782D43DB, 0, 0xF7B7206A};
    Menu* a = arr<Menu>(9); for (u32 i = 0; i < 9; i++) a[i] = {i == 4 ? RV : 0x1000 + i, TAG, 0, 0x11, 0, 0};
    pistolNode = arr<u8>(0x40); *reinterpret_cast<u32*>(pistolNode) = NP; *reinterpret_cast<H*>(pistolNode + 0x28) = {reinterpret_cast<u64>(g), 8, 8, 0};
    ammoNode = arr<u8>(0x40); *reinterpret_cast<u32*>(ammoNode) = NA; *reinterpret_cast<H*>(ammoNode + 0x28) = {reinterpret_cast<u64>(a), 9, 9, 0};
    u8* top = arr<u8>(0x40); thrownNode = arr<u8>(0x40); Menu* t = arr<Menu>(2); t[0] = {GR, TAG, 0, 0, 0, 0}; t[1] = {BO, TAG, 0, 0, 0, 0}; *reinterpret_cast<u32*>(thrownNode) = NT; *reinterpret_cast<H*>(thrownNode + 0x28) = {reinterpret_cast<u64>(t), 2, 2, 0};
    u64* kids = arr<u64>(7); gearNode = node(NG, {{0x7001, TAG, 0, 0, 0, 0}, {BAG, TAG, 0, 0, 0, 0}}); kids[6] = reinterpret_cast<u64>(gearNode); meleeNode = node(NM, {{0x6B992EEE, TAG, 0, 0x782D43DB, 0, 0x7F727EC5}, {ST, TAG, 0, 0, 0, 0}}); kids[5] = reinterpret_cast<u64>(meleeNode); launchNode = node(NL, {{RP, TAG, 0, 0x782D43DB, 0, 0xB840E53D}}); launchAmmoNode = node(NLA, {{RA, TAG, 0, 0, 0, 0}, {HA, TAG, 0, 0, 0, 0}}); kids[3] = reinterpret_cast<u64>(launchNode); kids[4] = reinterpret_cast<u64>(launchAmmoNode); kids[2] = reinterpret_cast<u64>(thrownNode); kids[0] = reinterpret_cast<u64>(ammoNode); kids[1] = reinterpret_cast<u64>(pistolNode);
    *reinterpret_cast<u32*>(top) = 7; *reinterpret_cast<H*>(top + 0x18) = {reinterpret_cast<u64>(kids), 7, 7, 0};
    u64* roots = arr<u64>(1); roots[0] = reinterpret_cast<u64>(top);
    u8* rec = arr<u8>(3 * 0x28); *reinterpret_cast<u32*>(rec) = SET; *reinterpret_cast<H*>(rec + 8) = {reinterpret_cast<u64>(roots), 1, 1, 0};
    // The weapon locker: the game lists the Coil Shocker there itself, without a parts page, but not the Flare Gun.
    Menu* k = arr<Menu>(9); std::copy(g, g + 8, k); k[8] = {CO, TAG, 0, 0, 0, 0};
    lockerNode = arr<u8>(0x40); *reinterpret_cast<u32*>(lockerNode) = NP; *reinterpret_cast<H*>(lockerNode + 0x28) = {reinterpret_cast<u64>(k), 9, 9, 0};
    u64* lroots = arr<u64>(3); lockerMelee = node(NLM, {{ST, TAG, 0, 0, 0, 0}, {melee[0].key, TAG, 0, 0, 0, 0}, {melee[1].key, TAG, 0, 0, 0, 0}}); lroots[2] = reinterpret_cast<u64>(lockerMelee); lockerLaunch = node(NL, {{RP, TAG, 0, 0x782D43DB, 0, 0xB840E53D}}); lroots[1] = reinterpret_cast<u64>(lockerLaunch); lroots[0] = reinterpret_cast<u64>(lockerNode);
    *reinterpret_cast<u32*>(rec + 0x28) = LOCK; *reinterpret_cast<H*>(rec + 0x30) = {reinterpret_cast<u64>(lroots), 3, 3, 0};
    u64* croots = arr<u64>(1); storeNode = node(NC, {{ZO, TAG, 0, 0, 0, 0}, {0xDBECA8C0, TAG, 0, 0, 0, 0}, {SMOKES, TAG, 0, 0, 0, 0}}); croots[0] = reinterpret_cast<u64>(storeNode);
    *reinterpret_cast<u32*>(rec + 0x50) = STORE; *reinterpret_cast<H*>(rec + 0x58) = {reinterpret_cast<u64>(croots), 1, 1, 0};
    *reinterpret_cast<H*>(db + 0x10) = {reinterpret_cast<u64>(rec), 3, 3, 0};
    std::vector<Src> s; for (u32 p : pistols) s.push_back({p, NP}); s.push_back({RV, NA}); s.push_back({GR, NT}); s.push_back({BO, NT}); s.push_back({RP, NL}); s.push_back({RA, NLA}); s.push_back({HA, NLA}); s.push_back({ST, NM}); s.push_back({BAG, NG}); for (u32 i = 0; s.size() < 91; i++) s.push_back({0x20000000 + i * 0x1010101, 0x55});
    std::sort(s.begin(), s.end(), [](Src x, Src y) { return x.key < y.key; });
    Src* sp = arr<Src>(91); std::copy(s.begin(), s.end(), sp); u8* set = arr<u8>(3 * 0x18); *reinterpret_cast<u32*>(set) = SET; source = reinterpret_cast<H*>(set + 8); *source = {reinterpret_cast<u64>(sp), 91, 91, 0};
    std::vector<Src> ls; for (u32 p : pistols) ls.push_back({p, NP}); ls.push_back({CO, NP}); ls.push_back({RP, NL}); ls.push_back({ST, NLM}); ls.push_back({melee[0].key, NLM}); ls.push_back({melee[1].key, NLM}); std::sort(ls.begin(), ls.end(), [](Src x, Src y) { return x.key < y.key; });
    Src* lp = arr<Src>(13); std::copy(ls.begin(), ls.end(), lp); *reinterpret_cast<u32*>(set + 0x18) = LOCK; lockerSource = reinterpret_cast<H*>(set + 0x20); *lockerSource = {reinterpret_cast<u64>(lp), 13, 13, 0};
    Src* cs = arr<Src>(3); cs[0] = {ZO, NC}; cs[1] = {SMOKES, NC}; cs[2] = {0xDBECA8C0, NC}; *reinterpret_cast<u32*>(set + 0x30) = STORE; storeSource = reinterpret_cast<H*>(set + 0x38); *storeSource = {reinterpret_cast<u64>(cs), 3, 3, 0};
    *reinterpret_cast<H*>(db + 0x20) = {reinterpret_cast<u64>(set), 3, 3, 0}; at<u64>(0xABB8E50) = reinterpret_cast<u64>(db);
}
static u8 gFits(u8*, u8*, void*, u8); static int meleeCount; static bool toolRefused;
// The game puts a loaded database in place; what it reads right then is what a save is cut down to.
static int cutFlare, cutCoil;
// Parq and ViceGarage keep a thread that copies the item table, adds its garages and puts the copy in place, at any moment once the game shows the database.
static bool copyRace; static u64 copied;
static int settled; static void gSettle(u8* loader, u64*, u64) { settled++; if (copied) reinterpret_cast<H*>(*reinterpret_cast<u64*>(loader + 0xC50) + 0x58)->ptr = copied; copied = 0; }
static bool gMount(u8* loader, u64* res) { const u64 old = *reinterpret_cast<u64*>(loader + 0xC50); *reinterpret_cast<u64*>(loader + 0xC50) = *res;
    if (copyRace) { const H h = *reinterpret_cast<H*>(*res + 0x58); u8* c = arr<u8>(h.n * 0x68); memcpy(c, reinterpret_cast<void*>(h.ptr), h.n * size_t{0x68}); copied = reinterpret_cast<u64>(c); }
    reinterpret_cast<void (*)(u8*, u64*, u64)>(G + 0x58A5EB0)(loader, res, old); if (loader == G + 0xABB6950) { cutFlare = limit(FA); cutCoil = limit(CA); slotsEarly = canSlots().size(); } return true; }
static void world() {
    for (auto& f : fnAt) (void)f; fnAt.clear(); hooked.clear(); before.clear(); L.clear(); texts.clear(); visePrice.clear(); nTicks = 0; own[0] = own[1] = stored[0] = stored[1] = rootOfFlare = false; ammoCount = 0; refuseInner = 0; ownHoming = false; loaded = RA; soon = 0; stuck = ownMelee = false; homingRockets = rpgRockets = 0; ammoSets = 0; for (bool& b : ownToy) b = false; for (bool& b : storedToy) b = false;
    inHand = pistolLoad = pistolSoon = 0; rubber = pistolRounds = pistolSets = 0;
    if (G) VirtualFree(G, 0, MEM_RELEASE);
    G = static_cast<u8*>(VirtualAlloc(nullptr, 184995840, MEM_RESERVE, PAGE_EXECUTE_READWRITE)); C(G);
    const std::vector<u8> undoH = {0x48, 0x83, 0xC4, 0x28, 0x5F, 0x5E};
    const auto handler = [&](u64 rva, u8 js, void* t) { func(rva, {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, js}, undoH, t); };
    handler(0x4A82A90, 0x30, &hRoot); handler(0x3E8A0D0, 0x38, &hCount); handler(0x3E8A130, 0x46, &hEntry); handler(0x3E8A6A0, 0x35, &hInUse); handler(0x3E8A4B0, 0x39, &hGet);
    func(0x3EA83F0, {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x38, 0x49, 0x89, 0xD6}, {0x48, 0x83, 0xC4, 0x38, 0x5B, 0x5F, 0x5E, 0x41, 0x5E}, &gCount);
    func(0x3EA8280, {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x38, 0x48, 0x89, 0xD6}, {0x48, 0x83, 0xC4, 0x38, 0x5B, 0x5D, 0x5F, 0x5E, 0x41, 0x5E, 0x41, 0x5F}, &gEntry);
    func(0x3EA7A50, {0x56, 0x57, 0x48, 0x83, 0xEC, 0x38, 0x48, 0x89, 0xD7}, {0x48, 0x83, 0xC4, 0x38, 0x5F, 0x5E}, &gInUse);
    func(0x3EA7E90, {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x89, 0xD7}, {0x48, 0x83, 0xC4, 0x30, 0x5B, 0x5F, 0x5E, 0x41, 0x5E, 0x41, 0x5F}, &gGet);
    func(0x1614B50, {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0xF8, 0x01, 0x00, 0x00}, {0x48, 0x81, 0xC4, 0xF8, 0x01, 0x00, 0x00, 0x5B, 0x5D, 0x5F, 0x5E, 0x41, 0x5E, 0x41, 0x5F}, reinterpret_cast<void*>(&gFits)); meleeCount = 0; toolRefused = false;
    func(0x4AB2EC0, {0x56, 0x57, 0x48, 0x83, 0xEC, 0x48}, {0x48, 0x83, 0xC4, 0x48, 0x5F, 0x5E}, &gAmmoOf);
    func(0x58A5DF0, {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x02, 0x48, 0x85, 0xC0}, {0x48, 0x83, 0xC4, 0x20, 0x5B, 0x5F, 0x5E, 0x41, 0x5E, 0x41, 0x5F}, &gMount);
    func(0x58A5EB0, {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x8D, 0x71, 0x30, 0x48, 0x89, 0xCF}, {0x48, 0x83, 0xC4, 0x28, 0x5B, 0x5F, 0x5E, 0x41, 0x5E}, &gSettle);
    // Root starts with sub rsp,28h; call 81790h; ... The code behind the call undoes both and goes on.
    const u8 rootHead[] = {0x48, 0x83, 0xEC, 0x28, 0xE8, 0x17, 0xE3, 0x5C, 0xFB, 0x48, 0x85, 0xC0, 0x74, 0x08, 0x8B, 0x40, 0x70};
    memcpy(commit(0x4AB3470, 64), rootHead, sizeof(rootHead)); (void)0;
    std::vector<u8> back = {0x90, 0x90, 0x90, 0x90, 0x90, 0x48, 0x83, 0xC4, 0x28, 0x48, 0xB8}; const u64 lk = reinterpret_cast<u64>(&lastKey); for (int i = 0; i < 8; i++) back.push_back(static_cast<u8>(lk >> (8 * i))); back.push_back(0x8B); back.push_back(0x08);  // key back into ecx
    func(0x4AB3470, std::vector<u8>(rootHead, rootHead + sizeof(rootHead)), back, &gRoot); func(0x81790, {}, {}, &gSpec);
    handler(0x4A87C60, 0x30, &hGroup); func(0x4A87CC0, {0x56, 0x57, 0x48, 0x83, 0xEC, 0x38, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, 0x3F}, {0x48, 0x83, 0xC4, 0x38, 0x5F, 0x5E}, &hPlace); carriedIn = 0x3B8F078A;
    handler(0x4A8AF50, 0x31, &hTool); handler(0x4A8B250, 0x31, &hMelee); func(0x4A8B730, {0x56, 0x57, 0x48, 0x83, 0xEC, 0x38, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, 0x3F}, {0x48, 0x83, 0xC4, 0x38, 0x5F, 0x5E}, &hSelection); selectionOff = false;
    func(0x44C2650, {0x56, 0x57, 0x48, 0x83, 0xEC, 0x48, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, 0x4E}, {0x48, 0x83, 0xC4, 0x48, 0x5F, 0x5E}, &hCar);
    func(0xB44D50, {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0xB1, 0x00, 0x78, 0x00, 0x00}, {0x48, 0x83, 0xC4, 0x20, 0x5B, 0x5F, 0x5E}, &gInventory); inventory = arr<u8>(0x500); carried(8) = 77; inventories = reinterpret_cast<u64>(arr<u8>(64)); at<u64>(0xA922BD8) = inventories; carried(0x3CC) = carried(0x3D0) = 2; carried(0x3D4) = carried(0x3D8) = 1;
    specs.clear(); u8* bats = specType(HAND); spec(ST, specType(STOW), 0x100); spec(melee[0].key, bats, 0x102); spec(melee[1].key, bats, 0x102); spec(melee[2].key, specType(HAND), 0x102); spec(melee[3].key, specType(HAND), 0x102); u8* clubs = specType(HAND, GOLF); for (int i = 0; i < TOYS; i++) spec(toys[i].key, i < 5 ? clubs : specType(HAND, toys[i].kind), 0x102); spec(BINO, specType(TOOL, HELD), 0x100);
    // Allocator: mov rax,rcx; mov rcx,rdx; mov rdx,rax; jmp f(bytes, align)
    u8* a = static_cast<u8*>(commit(0x4D9C140, 64)); const u8 ah[] = {0x48, 0x89, 0xC8, 0x48, 0x89, 0xD1, 0x48, 0x89, 0xC2, 0xE9, 0, 0, 0, 0, 0x48, 0x87, 0xCA, 0x48, 0xB8}; memcpy(a, ah, sizeof(ah));
    const u64 ga = reinterpret_cast<u64>(&gameAlloc); memcpy(a + sizeof(ah), &ga, 8); a[sizeof(ah) + 8] = 0xFF; a[sizeof(ah) + 9] = 0xE0;

    std::vector<Cost> c = {mk(RV, 50, 32, true), mk(FA, 1, 50, false), mk(FL, 1, 375, false), mk(MA, 1, 75, true), mk(FBA, 1, 30, true), mk(GR, 1, 140, true), mk(MO, 1, 75, false), mk(FB, 1, 150, false), mk(HO_, 1, 25, false), mk(HR, 1, 25, false), mk(HA, 5, 25, false), mk(SP, 1, 150, false), mk(SR, 1, 150, false), mk(SA, 5, 15, false), mk(RA, 1, 200, false), mk(PI, 1, 300, false), mk(RUB, 50, 36, false), mk(RIFLE, 30, 32, false), mk(SHELL, 10, 22, false), mk(SNIPE, 20, 45, true), mk(PA, 50, 24, true), mk(AD, 1, 8, false), mk(ZO, 1, 15, true), mk(0x90000000, 1, 5, false)};
    for (auto& m : melee) { c.push_back(mk(m.key, 1, m.price, false)); c.push_back(mk(m.root, 1, m.price, false)); }
    for (auto& m : toys) for (u32 k : {m.key, m.root}) if (k && m.stock) c.push_back(mk(k, 1, m.stock, false));
    std::sort(c.begin(), c.end(), [](const Cost& x, const Cost& y) { return x.key < y.key; });
    Cost* cp = arr<Cost>(c.size()); std::copy(c.begin(), c.end(), cp); u8* cdb = arr<u8>(256); *reinterpret_cast<H*>(cdb + 0x30) = {reinterpret_cast<u64>(cp), static_cast<u16>(c.size()), static_cast<u16>(c.size()), 0}; at<u64>(0xABB9AA8) = reinterpret_cast<u64>(cdb);
    u8* idb = arr<u8>(256); u8* rows = arr<u8>(26 * 0x68); std::vector<std::pair<u32, int>> items{{FA, 6}, {MA, 5}, {RV, 60}, {HA, 5}, {SA, 10}, {FUEL, 1000}, {CA, 12}, {FBA, 5}, {HOLDER, 1}, {CAN, 1}, {RUB, 100}, {RIFLE, 300}, {SHELL, 100}, {SNIPE, 80}, {0x4C98087B, 80}, {0x90083D3B, 100}, {0x0D05319F, 300}, {PA, 100}, {0x6C7D23B8, 300}, {0x7BCB8955, 120}, {0x6AA1343F, 200}, {0x0FBFDA6F, 200}, {0x57BD498F, 12}, {0x96A68870, 5}, {0x2144350E, 5}, {0xF84B15C2, 5}}; std::sort(items.begin(), items.end());
    for (int i = 0; i < 26; i++) { u8* r = rows + i * 0x68; *reinterpret_cast<u32*>(r) = items[i].first; *reinterpret_cast<u32*>(r + 16) = items[i].first; Lim* l = arr<Lim>(2); l[0] = {0, 0xD7E2D44A, 0}; l[1] = {items[i].second, 0xB0117842, 0}; *reinterpret_cast<H*>(r + 0x48) = {reinterpret_cast<u64>(l), 2, 2, 0}; }
    *reinterpret_cast<H*>(idb + 0x58) = {reinterpret_cast<u64>(rows), 26, 26, 0}; at<u64>(0xABB75A0) = reinterpret_cast<u64>(idb);
    {   // the can's category as in the game: no weapon slot
        u8* cat = arr<u8>(0x38); u32* sl = arr<u32>(3); sl[0] = 0x1D2757A5; sl[1] = 0x2AE8F328; sl[2] = 0xB0D77466; *reinterpret_cast<u32*>(cat) = CANCAT; *reinterpret_cast<H*>(cat + 0x28) = {reinterpret_cast<u64>(sl), 3, 3, 0};
        *reinterpret_cast<u64*>(defOf(CAN)) = reinterpret_cast<u64>(cat); *reinterpret_cast<u32*>(defOf(CAN) + 0xC) = CANCAT;
    }
    struct R { u32 k, p; u64 v; }; R* ur = arr<R>(64); std::vector<u32> locks{AD, RUB, RIFLE, SHELL, SNIPE, FUEL, FL, FA, CO, CA, PI, RV, MA, FBA, MO, FB, HO_, HR, HA, SP, SR, SA, RA, melee[0].key, melee[0].root, melee[1].key, melee[1].root, melee[2].key, melee[2].root, melee[3].key, melee[3].root}; for (auto& m : toys) { locks.push_back(m.key); if (m.root) locks.push_back(m.root); } for (u32 k : locks) { if (k == noUnlock) continue; u32 i = k & 63; while (ur[i].k) i = (i + 1) & 63; u8* b = arr<u8>(8); *b = k == PI || k == RV ? 0x0E : 0x00; ur[i] = {k, 0, reinterpret_cast<u64>(b)}; }
    u8* udb = arr<u8>(32); *reinterpret_cast<u32*>(udb) = 64; *reinterpret_cast<u32*>(udb + 4) = 6; *reinterpret_cast<u64*>(udb + 8) = reinterpret_cast<u64>(ur); at<u64>(0xA922F90) = reinterpret_cast<u64>(udb);
    menuDb();
}

// ---- host
static void VISE_CALL lg(void*, vise_log_level_t, vise_str_view_t s) { L.emplace_back(s.data, s.len); }
static vise_status_t VISE_CALL rt(void*, vise_tick_fn f, void*, vise_handle_t* h) { ticks[nTicks++] = f; h->id = 7; return VISE_OK; }
static vise_status_t VISE_CALL ut(void*, vise_handle_t) { return VISE_OK; }
static vise_status_t VISE_CALL qc(void*, vise_str_view_t, int32_t* o) { *o = noHooks ? 0 : 1; return VISE_OK; }
static u64 imageSize = 184995840; static u32 imageStamp = 0x6AF783D4;
static vise_status_t VISE_CALL ti(void*, vise_target_image_info_v1* i) { i->image_size = imageSize; i->coff_timestamp = imageStamp; i->base_address = reinterpret_cast<u64>(G); return VISE_OK; }
static vise_status_t VISE_CALL rh(void*, const vise_hook_desc_v1* d, vise_handle_t* o) {
    if (before.count(d->target_rva)) return VISE_ERR_ALREADY_REGISTERED;
    C(fnAt.count(d->target_rva)); if (memcmp(G + d->target_rva, d->expected, d->expected_len)) return VISE_ERR_NOT_FOUND;
    if (refuseAmmoOf && d->target_rva == 0x4AB2EC0) return VISE_ERR_NOT_SUPPORTED;
    if (refuseHud && d->target_rva == 0x4A87CC0) return VISE_ERR_NOT_SUPPORTED;
    if (refuseTool && d->target_rva == 0x4A8AF50) return VISE_ERR_NOT_SUPPORTED;
    if (refuseCar && d->target_rva == 0x44C2650) return VISE_ERR_NOT_SUPPORTED;
    if (refuseLocker && d->target_rva == 0x4A8B250) return VISE_ERR_NOT_SUPPORTED;
    if (refuseInner && d->target_rva == 0x4AB3470) return refuseInner == 2 ? VISE_ERR_ALREADY_REGISTERED : refuseInner == 3 ? VISE_ERR_UNAVAILABLE : VISE_ERR_NOT_SUPPORTED;
    u64& s = slots[fnAt[d->target_rva]]; *d->original = reinterpret_cast<void*>(s); before[d->target_rva] = s; s = reinterpret_cast<u64>(d->detour); o->id = static_cast<decltype(o->id)>(++nextHandle); hooked[o->id] = d->target_rva; return VISE_OK;
}
static vise_status_t VISE_CALL uh(void*, vise_handle_t h) { C(hooked.count(h.id)); const u64 r = hooked[h.id]; slots[fnAt[r]] = before[r]; before.erase(r); hooked.erase(h.id); return VISE_OK; }
static vise_status_t VISE_CALL nat(void*, u64 h, vise_native_ctx_v1* c) {
    const u32 k = static_cast<u32>(c->args[0]); u64& r = c->returns[0]; c->return_count = 1; int n = 0;
    switch (h) {
    case 0x2E5B68EBD9A750A6: r = rootOf(k); break;
    case 0x77CCC02E92A2AE4E: r = k == FL || k == CO || k == MO || k == FB || k == HO_ || k == SP; for (auto& m : melee) r = r || k == m.key; r = r || toyOf(k) >= 0; break;
    case 0x70CEED7D1368EFE5: r = inner<decltype(&gAmmoOf)>(0x4AB2EC0)(k); break;
    case 0x5C09919CEC2DCB5D: C(c->args[0] == 5 && c->args[1] == 6); r = 77; break;
    case 0xAAD84E6D43647EEB: { const u32 w = static_cast<u32>(c->args[1]); if (const int t = toyOf(w); t >= 0) { C(k == 77); c->return_count = 2; const bool in = ownToy[t] || storedToy[t]; c->returns[0] = in ? 100 + t : 0; c->returns[1] = in ? 7 : 0; break; } C(k == 77 && (w == HO_ || w == FL || w == CO)); c->return_count = 2; c->returns[0] = c->returns[1] = 0;
        if (w == HO_) { if (ownHoming) { c->returns[0] = 3; c->returns[1] = 33; } } else { const int i = w == CO; if (own[i] || stored[i]) { c->returns[0] = invGuid[i][0]; c->returns[1] = invGuid[i][1]; } } break; }
    case 0xA9A929595062E985: { const u64* g = reinterpret_cast<const u64*>(c->args[2]); if (g[0] == 4) { C(g[1] == 44); r = pistolLoad; if (pistolSoon) { pistolLoad = pistolSoon; pistolSoon = 0; } break; } C(c->args[0] == 5 && c->args[1] == 6 && g[0] == 3 && g[1] == 33); r = loaded; } if (soon) { loaded = soon; soon = 0; } break;  // as in the game: the change shows a little later
    case 0xA71ADD9A96D61DDE: { C(c->args[0] == 5 && c->args[1] == 6); u64* g = reinterpret_cast<u64*>(c->args[2]); r = inHand != 0; if (r) { g[0] = 4; g[1] = 44; } break; }
    case 0x465FE2ABC5781BB4: C(c->args[0] == 5 && c->args[1] == 6); r = inHand != 0; *reinterpret_cast<u32*>(c->args[2]) = inHand; break;
    case 0xF848F103C6D37271: r = c->args[0] != 0x602968F15A5B5D28 && c->args[0] != 0xBAD; break;  // the flares' own model is not in the game
    case 0x397CA033246E825A: r = language; break;
    case 0xADC7CC1D3363BC6C: { const u32 a = static_cast<u32>(c->args[3]); if (inHand && static_cast<u32>(c->args[2]) == inHand) { C(isNormal(a)); pistolSets++; pistolSoon = a; c->return_count = 0; break; } C(c->args[0] == 5 && c->args[1] == 6 && static_cast<u32>(c->args[2]) == HO_ && (a == RA || a == HA)); if (!stuck) soon = a; ammoSets++; c->return_count = 0; break; }
    case 0x4023EC4D016F5443: { u32* o = reinterpret_cast<u32*>(c->args[1]); o[0] = k; o[1] = k == HOLDER ? HOLDERCAT : k == RUB || k == PA ? 0xDBB9ABD6 : isSoft(k) || isNormal(k) ? 0x83E3C493 : 0xA9BF2F76; o[2] = 5; r = 1; break; }
    case 0x6D2FBEBBFE02252C: { Cost* q = cost(k); r = q ? q->v.n : 0; break; }
    case 0x8A50F6947A775EB4: case 0x49FBF18A3B499F38: case 0xF79734D90E203BC7: { u8* b = unlockByte(k); r = b && (*b & 0x0E) == 0x0E; break; }
    case 0xD790C2F4B1F419C5: { const u32 s = static_cast<u32>(c->args[1]); r = sourceNode(k, s == LOCK ? lockerSource : s == STORE ? storeSource : source) != 0; } break;
    case 0x8BA6C1B45C849525: r = 0; break;
    case 0x5649534554585354: texts[k] = reinterpret_cast<const char*>(c->args[1]); r = 1; break;
    case 0x5649534549435354: visePrice[k] = static_cast<u32>(c->args[1]); r = 1; break;
    case 0x6471F11FF69D8A77: c->return_count = 2; c->returns[0] = 5; c->returns[1] = 6; break;
    case 0x770BD74372134FD0: { for (auto& m : melee) if (static_cast<u32>(c->args[2]) == m.key) { r = ownMelee; return VISE_OK; } const u32 w = static_cast<u32>(c->args[2]); if (const int t = toyOf(w); t >= 0) { r = ownToy[t]; return VISE_OK; } r = w == CO ? own[1] : w == HO_ ? ownHoming : w == FL && own[0]; break; }
    case 0xAA86B93EC62DDFCE: { const u32 a = static_cast<u32>(c->args[2]); r = static_cast<u64>(isSoft(a) ? rubber : isNormal(a) ? pistolRounds : a == HA ? homingRockets : a == RA ? rpgRockets : ammoCount); break; }
    case 0xA88BD51A7A9006D3: { const auto s = canSlots(); r = k == CAN && c->args[1] == HOLDERCAT && c->args[2] == GUNSLOT && !slotIgnored && std::binary_search(s.begin(), s.end(), GUNSLOT); break; }
    case 0x1D895AB517F1AF41: r = slotMaxForced && k == CA ? slotMaxForced : static_cast<u64>(limit(k)); break;
    case 0x8CB2BC12796D1755: *reinterpret_cast<int32_t*>(c->args[2]) = 18; r = 1; break;
    case 0x15769D055C723003: r = 1; break;
    default: printf("unknown native %llX\n", h); C(false);
    }
    (void)n; return VISE_OK;
}
static vise_host_api_v1 host() { vise_host_api_v1 x{}; x.size = sizeof(x); x.abi_major = 1; x.abi_minor = 6; x.log = lg; x.register_tick = rt; x.unregister_tick = ut; x.query_capability = qc; x.invoke_native = nat; x.target_image = ti; x.register_hook = rh; x.unregister_hook = uh; return x; }
static int has(const char* s) { int n = 0; for (auto& l : L) n += l.find(s) != std::string::npos; return n; }
static void run(double seconds) { for (double t = 0; t < seconds; t += 0.05) for (int i = 0; i < nTicks; i++) ticks[i](nullptr, 0.05); }

struct Plugin { HMODULE m; std::string file; vise_status_t(VISE_CALL* init)(const vise_host_api_v1*, vise_plugin_info_v1*); void(VISE_CALL* down)(const vise_host_api_v1*); };
static vise_host_api_v1 HO;
static Plugin load(const std::string& from, const std::string& to, const char* ini) {
    C(CopyFileA(from.c_str(), to.c_str(), FALSE)); std::string i = to; i.replace(i.rfind('.'), std::string::npos, ".ini"); DeleteFileA(i.c_str());
    if (ini) { FILE* f = nullptr; C(!fopen_s(&f, i.c_str(), "wb") && f); fputs(ini, f); fclose(f); }
    Plugin p{LoadLibraryA(to.c_str()), to, nullptr, nullptr}; C(p.m);
    p.init = reinterpret_cast<decltype(p.init)>(GetProcAddress(p.m, "vise_plugin_init")); p.down = reinterpret_cast<decltype(p.down)>(GetProcAddress(p.m, "vise_plugin_shutdown")); C(p.init && p.down);
    vise_plugin_info_v1 info{}; C(p.init(&HO, &info) == VISE_OK); return p;
}
static void drop(Plugin& p) { p.down(&HO); FreeLibrary(p.m); DeleteFileA(p.file.c_str()); p.file.replace(p.file.rfind('.'), std::string::npos, ".ini"); DeleteFileA(p.file.c_str()); }
static const u64* invent(int i) { return invGuid[i]; }
// What the shop does to show a weapon as owned: count entries in "no slot", read the first, compare, ask "in use".
static bool shopSeesOwned(int i, u32 weapon) {
    Item d{}; const u64 g = reinterpret_cast<u64>(invent(i)), o = reinterpret_cast<u64>(&d);
    if (static_cast<int32_t>(script(0x3E8A0D0, {1, g, NOSLOT})) != 1) return false;
    if (!script(0x3E8A130, {1, g, NOSLOT, 0, o})) return false;
    return d.item == static_cast<u32>(rootOf(weapon)) && d.slot == NOSLOT && script(0x3E8A6A0, {1, reinterpret_cast<u64>(d.guid)});
}
static void checkAmmo(u32 k, u32 packs, u32 amount, int most) {
    Cost* a = cost(k); C(a && a->v.n == 2); Var* v = reinterpret_cast<Var*>(a->v.ptr);
    C(v[0].id == FREE && v[0].pack == 1 && !v[0].cur.n && v[1].id == SHOP && v[1].pack == packs && v[1].cur.n == 1);
    Cur* c = reinterpret_cast<Cur*>(v[1].cur.ptr); C(c->id == CASH && c->amount == amount && limit(k) == most && limit(RV) == 60);
    const Menu* m = onPage(ammoNode, k); C(m && m->tag == TAG && m->pres == 0x11 && sourceNode(k) == NA && *unlockByte(k) == 0x0E);
}
static void checkGun(u32 k) {
    const Menu* m = onPage(pistolNode, k); C(m && m->tag == TAG && m->pres == 0x782D43DB && m->group == 0 && sourceNode(k) == NP && *unlockByte(k) == 0x0E);
    m = onPage(pistolNode, PI); C(m && m->group == 0xF7B7206A);
}
static void checkLocker(bool flare) {
    const Menu* m = onPage(lockerNode, CO); C(m && m->tag == TAG && !m->pres && !m->group && sourceNode(CO, lockerSource) == NP);
    m = onPage(lockerNode, FL); C(!!m == flare && sourceNode(FL, lockerSource) == (flare ? NP : 0)); if (m) C(m->tag == TAG && !m->flags && !m->pres && !m->other && !m->group);
    m = onPage(lockerNode, PI); C(m && m->pres == 0x782D43DB && m->group == 0xF7B7206A);
    C(page(lockerNode).size() == (flare ? 10u : 9u) && lockerSource->n == (flare ? 24 : 23) && !onPage(lockerNode, FA) && !sourceNode(FA, lockerSource));
}
static void checkThrown(u32 w, u32 k, u32 amount, int most) {
    Cost* a = cost(k); C(a && a->v.n == 2); Var* v = reinterpret_cast<Var*>(a->v.ptr); C(v[0].id == FREE && v[0].pack == 1 && !v[0].cur.n && v[1].id == SHOP && v[1].pack == 1 && v[1].cur.n == 1);
    Cur* c = reinterpret_cast<Cur*>(v[1].cur.ptr); C(c->id == CASH && c->amount == amount && limit(k) == most);
    const Menu* m = onPage(thrownNode, k); C(m && m->tag == TAG && !m->pres && !m->group && sourceNode(k) == NT && *unlockByte(k) == 0x0E);
    // Without one of them the shop buys the weapon itself first: it must be unlocked and cost what the tile says.
    a = cost(w); C(a && a->v.n == 1 && *unlockByte(w) == 0x0E); v = reinterpret_cast<Var*>(a->v.ptr); c = reinterpret_cast<Cur*>(v->cur.ptr); C(v->id == SHOP && v->pack == 1 && c->id == CASH && c->amount == amount);
    C(!sourceNode(w) && !onPage(pistolNode, w) && !onPage(ammoNode, k) && !sourceNode(w, lockerSource) && rootOf(w) == 0);  // the weapon itself: the shop hands it over
    C(onPage(thrownNode, GR) && onPage(thrownNode, BO));
}
// Launchers: the shop reads price and lock from the root, so weapon and root must agree.
static void checkLauncher(u32 w, u32 root, u32 a, u32 price, u32 packs, u32 amount, int most) {
    for (u32 k : {w, root}) { Cost* q = cost(k); C(q && q->v.n == 1 && *unlockByte(k) == 0x0E); Var* v = reinterpret_cast<Var*>(q->v.ptr); Cur* c = reinterpret_cast<Cur*>(v->cur.ptr); C(v->id == SHOP && v->pack == 1 && c->id == CASH && c->amount == price); }
    C(rootOf(w) == root); const Menu* m = onPage(launchNode, w); C(m && m->tag == TAG && m->pres == 0x782D43DB && !m->group && sourceNode(w) == NL);
    m = onPage(lockerLaunch, w); C(m && m->tag == TAG && !m->pres && !m->group && sourceNode(w, lockerSource) == NL); m = onPage(launchNode, RP); C(m && m->group == 0xB840E53D);
    Cost* q = cost(a); C(q && q->v.n == 2); Var* v = reinterpret_cast<Var*>(q->v.ptr); C(v[0].id == FREE && v[0].pack == 1 && v[1].id == SHOP && v[1].pack == packs && reinterpret_cast<Cur*>(v[1].cur.ptr)->amount == amount);
    C(limit(a) == most && *unlockByte(a) == 0x0E && onPage(launchAmmoNode, a) && sourceNode(a) == NLA && !onPage(ammoNode, a) && !onPage(pistolNode, w));
}
// The shop asks for the homing launcher's ammo and must hear the homing rocket; the RPG and its rocket stay as they are.
static void rpgRocketKept(bool unlocked) { Cost* q = cost(RA); C(q && q->v.n == 1); Var* v = reinterpret_cast<Var*>(q->v.ptr); C(v->pack == 1 && reinterpret_cast<Cur*>(v->cur.ptr)->amount == 200 && onPage(launchAmmoNode, RA) && sourceNode(RA) == NLA && *unlockByte(RA) == (unlocked ? 0x0E : 0) && inner<decltype(&gAmmoOf)>(0x4AB2EC0)(RP) == RA); }
static void checkMelee(const Melee& w, u32 price) {
    for (u32 k : {w.key, w.root}) { Cost* q = cost(k); C(q && q->v.n == 1 && *unlockByte(k) == 0x0E); Var* v = reinterpret_cast<Var*>(q->v.ptr); C(v->id == SHOP && v->pack == 1 && reinterpret_cast<Cur*>(v->cur.ptr)->amount == price); }
    const Menu* m = onPage(meleeNode, w.key); C(m && m->tag == TAG && !m->pres && !m->group && sourceNode(w.key) == NM && !onPage(pistolNode, w.key));
    m = onPage(lockerMelee, w.key); C(m && m->tag == TAG && !m->pres && !m->group && sourceNode(w.key, lockerSource) == NLM && rootOf(w.key) == w.root);
}
// Clubs and the racket go to the melee pages of shop and locker, the rest to the gear page only.
static void checkToy(const Toy& w, u32 price) {
    for (u32 k : {w.key, w.root}) if (k) { C(*unlockByte(k) == 0x0E); Cost* q = cost(k); if (!w.stock) { C(!q && visePrice[k] == price); continue; } C(q && q->v.n == 1); Var* v = reinterpret_cast<Var*>(q->v.ptr); C(v->id == SHOP && v->pack == 1 && reinterpret_cast<Cur*>(v->cur.ptr)->amount == price); }
    const Menu* m = onPage(w.node == NM ? meleeNode : gearNode, w.key); C(m && m->tag == TAG && !m->pres && !m->group && sourceNode(w.key) == w.node && !onPage(pistolNode, w.key) && !onPage(w.node == NM ? gearNode : meleeNode, w.key));
    m = onPage(lockerMelee, w.key); C(w.node == NM ? m && !m->pres && !m->group && sourceNode(w.key, lockerSource) == NLM : !m && !sourceNode(w.key, lockerSource));
}
// The game's "may it carry one more": melee weapons are counted against the limit of the inventory, others always fit.

static u8 gFits(u8* inner, u8* s, void*, u8) { u8* data = *reinterpret_cast<u8**>(*reinterpret_cast<u8**>(s + 0x28) + 0x10); return *reinterpret_cast<u32*>(data + 0x30) == 1 ? meleeCount < static_cast<int>(*reinterpret_cast<u32*>(inner + 0x244)) : !toolRefused; }
static bool fits(u32 key, u64 from) { u8* s = specs[key]; *reinterpret_cast<u32*>(s + 0x20) = key; return reinterpret_cast<u8 (*)(u8*, u8*, void*, u8)>(G + from)(inventory + 0x190, s, nullptr, 0) != 0; }
// sub rsp,28h; call 1614B50; add rsp,28h; ret, with the call where the game has it
static u64 fitCaller(u64 callRva) { u8* p = static_cast<u8*>(commit(callRva - 4, 16)); const int32_t rel = static_cast<int32_t>(0x1614B50 - static_cast<int64_t>(callRva + 5)); const u8 a[] = {0x48, 0x83, 0xEC, 0x28, 0xE8}, b[] = {0x48, 0x83, 0xC4, 0x28, 0xC3}; memcpy(p, a, 5); memcpy(p + 5, &rel, 4); memcpy(p + 9, b, 5); return callRva - 4; }
static bool shopSeesToy(int i) {
    Item d{}; const u64 id[2] = {static_cast<u64>(100 + i), 7}, g = reinterpret_cast<u64>(id), o = reinterpret_cast<u64>(&d);
    return static_cast<int32_t>(script(0x3E8A0D0, {1, g, NOSLOT})) == 1 && script(0x3E8A130, {1, g, NOSLOT, 0, o}) && d.item == static_cast<u32>(rootOf(toys[i].key)) && script(0x3E8A6A0, {1, reinterpret_cast<u64>(d.guid)});
}
static void noLauncher(u32 w) { C(!onPage(launchNode, w) && !onPage(lockerLaunch, w) && !sourceNode(w) && !sourceNode(w, lockerSource)); }
static void notThrown(u32 k) { C(!onPage(thrownNode, k) && !sourceNode(k) && limit(k) == 5 && (k == noUnlock || !*unlockByte(k))); }
static u32 flarePrice() { Cost* w = cost(FL); C(w->v.n == 1); Var* v = reinterpret_cast<Var*>(w->v.ptr); C(v->id == SHOP && v->pack == 1); return reinterpret_cast<Cur*>(v->cur.ptr)->amount; }
static void untouched(u32 k, u32 a) { C(!sourceNode(k) && !sourceNode(a) && !onPage(pistolNode, k) && !onPage(ammoNode, a) && rootOf(k) == 0); }
static void put(const std::string& p) { FILE* f = nullptr; C(!fopen_s(&f, p.c_str(), "wb") && f); fclose(f); }
// The overlay: collects what a frame draws and checks that it stays on the screen.
static vise_hud_fn hud; static std::string shown; static int boxes;
static vise_status_t VISE_CALL rhud(void*, vise_hud_fn f, void*, vise_handle_t* o) { C(!hud); hud = f; o->id = 77; return VISE_OK; }
static vise_status_t VISE_CALL uhud(void*, vise_handle_t h) { C(hud && h.id == 77); hud = nullptr; return VISE_OK; }
static void VISE_CALL drect(void*, float x, float y, float w, float h, float, float, float, float, float) { C(x >= 0 && y >= 0 && w > 0 && h > 0 && x + w <= 1280 && y + h <= 720); boxes++; }
static void VISE_CALL dmeasure(void*, vise_str_view_t t, float k, float* w, float* h) { *w = 14.0f * k * t.len; *h = 18.0f * k; }
static void VISE_CALL dtext(void*, float x, float y, vise_str_view_t t, float k, float, float, float, float, int32_t align) {
    C(align == VISE_TEXT_ALIGN_LEFT && k > 0 && x >= 0 && y >= 0 && x + 14 * k * t.len <= 1280 && y + 18 * k <= 720); shown.append(t.data, t.len); shown += '\n';
}
static void frame() {
    vise_draw_api_v1 d{}; d.size = sizeof(d); d.viewport_width = 1280; d.viewport_height = 720; d.draw_rect = drect; d.draw_text = dtext; d.measure_text = dmeasure;
    shown.clear(); boxes = 0; C(hud); hud(nullptr, &d);
}
int main(int argc, char** argv) {
    if (argc < 3) return 2;
    setvbuf(stdout, nullptr, _IONBF, 0);
    const std::string from = argv[1], dir = std::string(argv[2]) + "\\", to = dir + "special-weapons-buyable.asi"; HO = host();
    for (const char* old : {"coil-shocker.asi", "coil-shocker-root.asi", "flare-gun.asi"}) DeleteFileA((dir + old).c_str());  // left by a failed run
    {   // defaults
        world(); Plugin p = load(from, to, nullptr); run(4); C(has("stopped") == 0 && has("left out") == 0);
        checkGun(CO); checkGun(FL); checkLocker(true); checkAmmo(CA, 4, 20, 36); checkAmmo(FA, 1, 50, 18); C(flarePrice() == 375 && visePrice.size() == 2 && visePrice[0x9BFBEA47] == 25 && visePrice[CO] == 450);
        checkLauncher(HO_, HR, HA, 22000, 1, 400, 5); checkLauncher(SP, SR, SA, 150, 1, 3, 10); rpgRocketKept(false); C(inner<decltype(&gAmmoOf)>(0x4AB2EC0)(HO_) == HA); C(page(launchAmmoNode).size() == 3);
        checkThrown(MO, MA, 75, 5); checkThrown(FB, FBA, 30, 5); C(page(thrownNode).size() == 4);
        C(source->n == 120 && page(pistolNode).size() == 10 && page(ammoNode).size() == 15 && !texts[FA].empty() && !texts[CA].empty());
        for (int s = 0; s < 4; s++) {  // every mix of owned weapons
            own[0] = s & 1; own[1] = (s & 2) != 0; run(1);
            C(rootOf(FL) == (own[0] ? 0 : FL) && rootOf(CO) == (own[1] ? 0 : CO) && rootOf(PI) == 0xB4728725 && rootOf(W1) == 0xD01BFE8C);
            C(shopSeesOwned(0, FL) == own[0] && shopSeesOwned(1, CO) == own[1]);
        }
        C(has("] set up in ") == 1);
        const size_t lines = L.size(); run(20); C(L.size() == lines && source->n == 120);
        ammoCount = 7; run(1); C(has("Flare Gun: ammo 0 -> 7") == 1 && has("Coil Shocker: ammo 0 -> 7") == 1);
        menuDb(); run(3); checkGun(CO); checkGun(FL); checkLocker(true); checkLauncher(HO_, HR, HA, 22000, 1, 400, 5); checkLauncher(SP, SR, SA, 150, 1, 3, 10); checkThrown(MO, MA, 75, 5); checkThrown(FB, FBA, 30, 5); C(source->n == 120 && page(ammoNode).size() == 15); drop(p); puts("ok defaults");
    }
    {   // game start: the item database comes before any tick, and a save right after it must meet the high limits
        world(); u64& db = at<u64>(0xABB75A0); u64 res[2] = {db, 0}; db = 0; cutFlare = cutCoil = 0; Plugin p = load(from, to, nullptr);
        const auto mount = [&](u64 loader) { commit(loader, 0xC58); return reinterpret_cast<bool (*)(u8*, u64*)>(G + 0x58A5DF0)(G + loader, res); };
        C(mount(0xABB75A8) && !db); db = res[0]; C(limit(FA) == 6 && limit(CA) == 12); db = 0;  // another database: hands off
        C(mount(0xABB6950) && db == res[0]); C(cutFlare == 18 && cutCoil == 36 && limit(RV) == 60);
        run(4); checkAmmo(CA, 4, 20, 36); checkAmmo(FA, 1, 50, 18); C(has("carry limit") == 7 && has("before the save") == 2 && has("stopped") == 0);
        C(mount(0xABB6950)); run(2); C(limit(FA) == 18 && limit(CA) == 36); drop(p); C(slotsEarly == 4); puts("ok early limit");
    }
    {   // an unexpected limit is left alone, early too
        world(); u64& db = at<u64>(0xABB75A0); u64 res[2] = {db, 0}; int n; limits(FA, n)[1].max = 7; db = 0; Plugin p = load(from, to, nullptr); commit(0xABB6950, 0xC58);
        reinterpret_cast<bool (*)(u8*, u64*)>(G + 0x58A5DF0)(G + 0xABB6950, res); C(cutFlare == 7 && cutCoil == 36); run(4); C(limit(FA) == 7 && has("carry limit left alone") == 1); checkGun(FL); drop(p); puts("ok odd limit");
    }
    {   // ammo of the game's own weapons
        const char* all = "[max_ammo]\r\nenabled=1\r\npistol=500\r\nrevolver=200\r\nsmg=900\r\nshotgun=50\r\nrifle=9999\r\nmarksman_rifle=10000\r\nsniper_rifle=81\r\nmachine_gun=800\r\nsmall_game_rifle=201\r\ngrenade_launcher=24\r\nrpg=20\r\ngrenade=15\r\nsticky_bomb=25\r\n[coil_shocker]\r\nammo_max=2000\r\n";
        const auto raised = [] { C(limit(PA) == 500 && limit(0x6C7D23B8) == 900 && limit(0x0D05319F) == 9999 && limit(0x4C98087B) == 81 && limit(0x6AA1343F) == 800 && limit(0x0FBFDA6F) == 201 && limit(0x57BD498F) == 24 && limit(0x96A68870) == 20 && limit(0x2144350E) == 15 && limit(0xF84B15C2) == 25 && limit(CA) == 2000);
            C(limit(0x90083D3B) == 100 && limit(0x7BCB8955) == 120 && limit(RV) == 60 && limit(RIFLE) == 300 && limit(RUB) == 100); };  // too low, too high, not as expected, others
        world(); u64& db = at<u64>(0xABB75A0); u64 res[2] = {db, 0}; db = 0; Plugin p = load(from, to, all); commit(0xABB6950, 0xC58);
        reinterpret_cast<bool (*)(u8*, u64*)>(G + 0x58A5DF0)(G + 0xABB6950, res); raised(); run(4); raised(); C(has("Revolver Ammo: carry limit left alone") == 1 && has("stopped") == 0); checkGun(FL);
        const size_t lines = L.size(); run(20); C(L.size() == lines); drop(p);
        world(); p = load(from, to, all); run(4); raised(); drop(p);  // database there first
        world(); p = load(from, to, nullptr); run(4); C(limit(PA) == 100 && limit(0x96A68870) == 5 && limit(0x0D05319F) == 300); drop(p); 
        for (const char* off : {"enabled=0\r\n", ""}) {  // switched off, or no switch: the values do nothing, the mod's own weapons keep theirs
            const std::string ini = std::string("[max_ammo]\r\n") + off + "pistol=500\r\nrpg=20\r\n[coil_shocker]\r\nammo_max=2000\r\n";
            world(); p = load(from, to, ini.c_str()); run(4); C(limit(PA) == 100 && limit(0x96A68870) == 5 && limit(CA) == 2000); drop(p);
        }
        puts("ok ammo of the other weapons");
    }
    {   // the log says what is wrong and what to do
        world(); Plugin p = load(from, to, nullptr); run(4); C(has(".ini not found") == 1 && has("vi-ammo-capacity") == 0 && has("ammo limits of the game's own weapons: off") == 1 && has("still waiting") == 0); drop(p);
        world(); p = load(from, to, "[max_ammo]\r\nenabled=1\r\npistol=50\r\nrpg=10000\r\nsmg=many\r\nrifle=400\r\n[coil_shocker]\r\nprice=0\r\n"); run(4);
        C(has(".ini not found") == 0 && has("ammo limits of the game's own weapons: on") == 1 && has("[max_ammo] pistol=50 ignored") == 1 && has("100 to 9999") == 1 && has("[max_ammo] rpg=10000 ignored") == 1 && has("[max_ammo] smg=0 ignored") == 1 && has("[coil_shocker] price=0 ignored") == 1 && has(" ignored") == 4); drop(p);
        put(dir + "vi-ammo-capacity.asi"); world(); p = load(from, to, nullptr); run(4); C(has("vi-ammo-capacity.asi is installed too") == 1 && has("stopped") == 0 && limit(CA) == 36); checkGun(FL); drop(p); DeleteFileA((dir + "vi-ammo-capacity.asi").c_str());
        world(); slotMaxForced = 12; p = load(from, to, nullptr); run(4); C(has("Coil Shocker: carry limit taken back") == 1 && has("Another mod may set") == 1 && limit(CA) == 12); checkGun(FL); drop(p); slotMaxForced = 0;  // as that mod answers
        world(); refuseInner = 2; p = load(from, to, nullptr); run(4); C(has("stopped: hook refused (already_registered)") == 1 && has("another mod already") == 1 && has("sells nothing") == 1); drop(p);
        world(); refuseInner = 3; p = load(from, to, nullptr); run(100); C(has("still waiting") == 0); run(40); C(has("still waiting") == 1); run(200); C(has("still waiting") == 1 && has("stopped") == 0); refuseInner = 0; run(4); checkGun(FL); drop(p);
        world(); noHooks = true; C(CopyFileA(from.c_str(), to.c_str(), FALSE)); HMODULE h = LoadLibraryA(to.c_str()); C(h); vise_plugin_info_v1 info{}; const auto init = reinterpret_cast<decltype(Plugin::init)>(GetProcAddress(h, "vise_plugin_init"));
        C(init(&HO, &info) == VISE_ERR_NOT_SUPPORTED && has("inactive") == 1 && has("update VISE") == 1); noHooks = false;
        L.clear(); vise_host_api_v1 old = HO; old.abi_minor = 5; C(init(&old, &info) == VISE_ERR_ABI_MISMATCH && has("inactive") == 1 && has("update VISE") == 1);  // too old, but it can log
        L.clear(); old.size = 16; C(init(&old, &info) == VISE_ERR_ABI_MISMATCH && L.empty()); old = HO; old.abi_major = 2; C(init(&old, &info) == VISE_ERR_ABI_MISMATCH && L.empty()); FreeLibrary(h); DeleteFileA(to.c_str());
        std::string none = "[max_ammo]\r\nenabled=1\r\npistol=500\r\n";  // nothing to sell: the limits alone still work
        for (const char* n : {"coil_shocker", "flare_gun", "molotov", "flash_grenade", "homing_launcher", "speargun", "baseball_bat", "aluminum_bat", "machete", "pool_cue", "driver", "iron", "wedge", "putter", "mini_putter", "tennis_racket", "gas_can", "wheee_disc", "basketball", "football", "mini_football", "volleyball", "rubber_pistol_ammo", "rubber_rifle_ammo", "soft_shotgun_ammo", "soft_sniper_ammo"}) none += std::string("[") + n + "]\r\nenabled=0\r\n";
        world(); p = load(from, to, none.c_str()); run(140); C(limit(PA) == 500 && has("stopped") == 0 && has("only the ammo limits") == 1 && has("still waiting") == 0 && before.count(0x58A5EB0) == 1 && before.count(0x58A5DF0) == 1); untouched(FL, FA); drop(p);
        none.replace(none.find("=1"), 2, "=0"); world(); p = load(from, to, none.c_str()); run(4); C(limit(PA) == 100 && has("stopped: no weapon left to sell") == 1); drop(p); puts("ok log hints");
    }
    // Another mod has a jump at the start of one of the two functions (Leonida Outfitters: the outer one). The other one does, and
    // the byte is put back before the load only because the jump's target is not there in this test.
    for (const u64 taken : {0x58A5DF0ull, 0x58A5EB0ull}) {
        world(); u64& db = at<u64>(0xABB75A0); u64 res[2] = {db, 0}; db = 0; cutFlare = cutCoil = settled = 0; G[taken] ^= 1; Plugin p = load(from, to, nullptr); G[taken] ^= 1; commit(0xABB6950, 0xC58);
        C(before.size() >= 1 && before.count(taken) == 0 && has("cut down") == 0);
        const auto mount = [&] { return reinterpret_cast<bool (*)(u8*, u64*)>(G + 0x58A5DF0)(G + 0xABB6950, res); };
        C(mount() && settled == 1 && cutFlare == 18 && cutCoil == 36); run(4); C(has("before the save") == 2 && has("stopped") == 0); checkGun(FL);
        int n; limits(FA, n)[1].max = 6; C(limit(FA) == 6 && mount() && cutFlare == 18);  // a new database where the old one was
        drop(p); printf("ok early limit beside another mod %llX\n", taken);
    }
    {   // the raised limit is gone again at the first look: put back, not given up
        world(); u64& db = at<u64>(0xABB75A0); u64 res[2] = {db, 0}; db = 0; Plugin p = load(from, to, nullptr); commit(0xABB6950, 0xC58);
        C(reinterpret_cast<bool (*)(u8*, u64*)>(G + 0x58A5DF0)(G + 0xABB6950, res)); int n; limits(FA, n)[1].max = 6; run(6);
        C(limit(FA) == 18 && limit(CA) == 36 && has("Flare Gun: the game reads a carry limit of 6 instead of 18") == 1 && has("at another try") == 1 && has("taken back") == 0); checkGun(FL); drop(p); puts("ok limit put back");
    }
    {   // the item table is copied while the limits are raised, and the copy goes in afterwards
        world(); u64& db = at<u64>(0xABB75A0); u64 res[2] = {db, 0}; db = 0; G[0x58A5DF0] ^= 1; Plugin p = load(from, to, nullptr); G[0x58A5DF0] ^= 1; commit(0xABB6950, 0xC58);
        copyRace = true; reinterpret_cast<bool (*)(u8*, u64*)>(G + 0x58A5DF0)(G + 0xABB6950, res); copyRace = false; C(cutFlare == 18 && cutCoil == 36); run(4);
        C(limit(FA) == 18 && limit(CA) == 36 && limit(RV) == 60 && has("before the save") == 2 && has("trying again") == 0); checkGun(FL); drop(p); puts("ok table copied meanwhile");
    }
    {   // two items with one list: only ours is raised
        world(); u64 row[2] = {}; const H t = *reinterpret_cast<H*>(at<u64>(0xABB75A0) + 0x58);
        for (int i = 0; i < t.n; i++) { const u64 r = t.ptr + i * u64{0x68}; const u32 k = *reinterpret_cast<u32*>(r); if (k == FA) row[0] = r; if (k == RV) row[1] = r; }
        C(row[0] && row[1]); *reinterpret_cast<H*>(row[1] + 0x48) = *reinterpret_cast<H*>(row[0] + 0x48);
        Plugin p = load(from, to, nullptr); run(4); C(limit(FA) == 18 && limit(RV) == 6 && limit(CA) == 36); checkGun(FL); drop(p); puts("ok shared list");
    }
    {   // all hooks go in at the start, where a pause does not matter; until the self test nothing in the game is different
        world(); std::vector<u64> all{0x4AB3470, 0x4AB2EC0, 0x4A8AF50, 0x4A87CC0, 0x4A87C60, 0x4A8B250, 0x4A8B730, 0x44C2650, 0x3EA7A50, 0x3EA8280, 0x3EA83F0, 0x58A5EB0, 0x58A5DF0};
        const auto answers = [] { std::vector<u64> r{inner<decltype(&gAmmoOf)>(0x4AB2EC0)(HO_)}; for (u32 k : {CO, FL, HO_, SP, PI, W1, CAN}) for (u64 h : {0x4A82A90, 0x4A8AF50, 0x4A87C60}) { r.push_back(script(h, {k})); r.push_back(script(0x4A87CC0, {1, 2, 3})); } return r; };
        const auto stock = answers(); Plugin p = load(from, to, nullptr);
        for (u64 h : all) C(before.count(h) == 1); C(answers() == stock); const size_t n = hooked.size();
        run(4); C(hooked.size() == n && answers() != stock && inner<decltype(&gAmmoOf)>(0x4AB2EC0)(HO_) == HA && has("self test passed") == 1 && has("stopped") == 0); checkGun(FL); drop(p); puts("ok hooks at the start");
    }
    {   // a different start of both functions: the limits come with the first tick as before
        world(); G[0x58A5DF0] ^= 1; G[0x58A5EB0] ^= 1; Plugin p = load(from, to, nullptr); run(4); C(limit(FA) == 18 && limit(CA) == 36 && has("cut down") == 1 && has("stopped") == 0); drop(p); puts("ok no early hook");
    }
    {   // a different pistol page in the weapon locker costs only that page
        world(); *reinterpret_cast<u32*>(lockerNode) = 1; Plugin p = load(from, to, nullptr); run(10); checkGun(CO); checkGun(FL);
        C(has("pistol page left alone") == 1 && has("stopped") == 0 && !sourceNode(FL, lockerSource) && lockerSource->n == 23 && onPage(lockerLaunch, HO_)); drop(p); puts("ok other locker");
    }
    {   // settings of each weapon stay apart
        world(); Plugin p = load(from, to, "[coil_shocker]\r\nprice=500\r\nammo_pack=5\r\nammo_price=30\r\nammo_max=48\r\nammo_name=A\r\n[flare_gun]\r\nprice=999\r\nammo_pack=2\r\nammo_price=70\r\nammo_max=30\r\nammo_name=B\r\n"); run(4);
        checkAmmo(CA, 5, 30, 48); checkAmmo(FA, 2, 70, 30); C(flarePrice() == 999 && visePrice[CO] == 500 && texts[CA] == "A" && texts[FA] == "B"); drop(p); puts("ok settings");
    }
    for (int off = 0; off < 2; off++) {  // one weapon switched off: the game keeps its own data for it
        world(); Plugin p = load(from, to, off ? "[flare_gun]\r\nenabled=0\r\n" : "[coil_shocker]\r\nenabled=0\r\n"); run(4);
        untouched(off ? FL : CO, off ? FA : CA); checkGun(off ? CO : FL); checkLocker(!off); C(source->n == 118 && limit(off ? FA : CA) == (off ? 6 : 12)); own[0] = own[1] = true; run(1);
        C(shopSeesOwned(0, FL) == !off && shopSeesOwned(1, CO) == !!off); drop(p); printf("ok switched off %d\n", off);
    }
    {   // put away: the ped does not have it, but it is still in the inventory, so it is not sold a second time
        world(); Plugin p = load(from, to, nullptr); run(4); C(rootOf(FL) == FL && rootOf(CO) == CO);
        stored[0] = stored[1] = true; run(1); C(!rootOf(FL) && !rootOf(CO) && shopSeesOwned(0, FL) && shopSeesOwned(1, CO));
        stored[1] = false; run(1); C(!rootOf(FL) && rootOf(CO) == CO); drop(p); puts("ok stored");
    }
    {   // a changed game price drops only that weapon
        world(); reinterpret_cast<Cur*>(reinterpret_cast<Var*>(cost(FA)->v.ptr)->cur.ptr)->amount = 51; Plugin p = load(from, to, nullptr); run(4);
        C(has("Flare Gun left out") == 1 && has("stopped") == 0); untouched(FL, FA); checkGun(CO); checkAmmo(CA, 4, 20, 36); drop(p); puts("ok one left out");
    }
    {   // the homing launcher takes homing rockets only, with or without some in the pocket
        world(); Plugin p = load(from, to, nullptr); run(4); C(!ammoSets); rpgRockets = 1; ownHoming = true; run(1); C(loaded == HA && has("loads homing rockets") == 1);
        const int sets = ammoSets; homingRockets = 3; run(5); C(ammoSets == sets); loaded = RA; homingRockets = 2; run(1); C(loaded == HA);
        homingRockets = 0; loaded = RA; run(1); C(loaded == HA && has("does not load") == 0 && has("loads homing rockets") == 1);
        ownHoming = false; run(1); loaded = RA; ownHoming = true; run(1); C(loaded == HA); drop(p);
        world(); stuck = true; p = load(from, to, nullptr); run(4); ownHoming = true; run(20); C(loaded == RA && ammoSets == 8 && has("does not load") == 1 && has("loads homing rockets") == 0);  // gives up
        homingRockets = 1; stuck = false; run(1); C(loaded == HA); drop(p); puts("ok homing rockets");
        world(); refuseAmmoOf = true; p = load(from, to, nullptr); run(4); C(has("stopped") == 0 && has("left out") == 0 && *unlockByte(RA) == 0x0E); checkLauncher(HO_, HR, HA, 22000, 1, 400, 5); refuseAmmoOf = false; drop(p);
        world(); p = load(from, to, "[homing_launcher]\r\nenabled=0\r\n"); run(4); C(inner<decltype(&gAmmoOf)>(0x4AB2EC0)(HO_) == RA); noLauncher(HO_); drop(p); puts("ok homing fallback");
    }
    {   // melee: no ammo at all; settings, one off, another page
        world(); Plugin p = load(from, to, nullptr); run(4); for (auto& m : melee) checkMelee(m, m.price); C(!sourceNode(0) && !onPage(ammoNode, 0) && page(meleeNode).size() == 12 && page(lockerMelee).size() == 11 && has("left out") == 0);
        ownMelee = true; run(2); C(has("Machete: owned") == 1 && has("Pool Cue: owned") == 1 && has("can be put away") == 16); for (auto& m : melee) C(*slotOf(m.key) == STOW && *flagOf(m.key) == 0x100); C(*slotOf(ST) == STOW && *flagOf(ST) == 0x100); const size_t lines = L.size(); run(10); C(L.size() == lines); drop(p);
        world(); p = load(from, to, "[machete]\r\nprice=80\r\n[pool_cue]\r\nenabled=0\r\n"); run(4); checkMelee(melee[2], 80); checkMelee(melee[0], 50); C(!onPage(meleeNode, melee[3].key) && !sourceNode(melee[3].key) && !*unlockByte(melee[3].key)); drop(p);
        world(); *reinterpret_cast<u32*>(meleeNode) = 1; p = load(from, to, nullptr); run(4); C(has("left out") == 10 && has("stopped") == 0 && !sourceNode(melee[0].key)); checkGun(FL); checkLauncher(HO_, HR, HA, 22000, 1, 400, 5); drop(p); puts("ok melee");
        world(); p = load(from, to, "[baseball_bat]\r\nstowable=0\r\n[machete]\r\nstowable=0\r\n"); run(4); C(*slotOf(melee[2].key) == HAND && *flagOf(melee[2].key) == 0x102 && *flagOf(melee[0].key) == 0x102 && *flagOf(melee[1].key) == 0x100); checkMelee(melee[2], 50); drop(p);
        world(); *slotOf(melee[2].key) = 0x55; *flagOf(melee[3].key) = 0x100; p = load(from, to, nullptr); run(4); C(*slotOf(melee[2].key) == 0x55 && *flagOf(melee[2].key) == 0x102 && *slotOf(melee[3].key) == HAND && has("cannot be put away") == 2 && has("left out") == 0); checkMelee(melee[2], 50); drop(p);
        world(); specs.erase(ST); p = load(from, to, nullptr); run(4); C(*flagOf(melee[0].key) == 0x102 && has("left out") == 0 && has("stopped") == 0); checkMelee(melee[0], 50); drop(p); puts("ok put away");
        world(); p = load(from, to, nullptr); run(4); C(carried(0x3D4) == 5 && carried(0x3D8) == 1 && carried(0x3CC) == 2 && has("melee weapons to carry: 1 -> 5") == 1); carried(0x3D4) = 1; run(1); C(carried(0x3D4) == 5); drop(p);
        world(); p = load(from, to, "[melee]\r\ncarry=3\r\n"); run(4); C(carried(0x3D4) == 3); drop(p); world(); p = load(from, to, "[melee]\r\ncarry=1\r\n"); run(4); C(carried(0x3D4) == 1 && has("to carry") == 0); drop(p);
        world(); carried(0x3D8) = 7; p = load(from, to, nullptr); run(4); C(carried(0x3D4) == 1 && has("melee limit left alone") == 1 && has("stopped") == 0); drop(p);
        world(); carried(8) = 78; p = load(from, to, nullptr); run(4); C(carried(0x3D4) == 1 && has("melee limit left alone") == 1); drop(p); world(); u8* const kept = inventory; inventory = nullptr; p = load(from, to, nullptr); run(20); C(has("no inventory found") == 1 && has("stopped") == 0); inventory = kept; drop(p); puts("ok melee limit");
        {   // What is in a save is kept: the game throws out melee weapons above the limit while it loads, before the first tick.
            for (u64 site : {0xFD0FDEull, 0x2EE4B0Full, 0x2EC7E6Full}) {
                world(); const u64 in = fitCaller(site), ask = fitCaller(0x4AAEA21); p = load(from, to, nullptr); meleeCount = 1; C(!specs.count(0x1234)); C(fits(melee[0].key, in) && fits(melee[0].key, ask)); meleeCount = 9; C(fits(melee[0].key, in) && !fits(melee[0].key, ask) && carried(0x3D4) == 1);
                run(4); C(carried(0x3D4) == 5 && fits(melee[1].key, in) && !fits(melee[1].key, ask) && carried(0x3D4) == 5 && has("melee limit left alone") == 0 && has("kept above the melee limit") == 1);
                toolRefused = true; C(!fits(CAN, in)); run(1); C(has("Gas Can: the game says it does not fit") == 1); drop(p);
            }
            world(); u64 in = fitCaller(0xFD0FDE); carried(0x3CC) = 3; p = load(from, to, nullptr); meleeCount = 1; C(!fits(melee[0].key, in) && carried(0x3D4) == 1); drop(p);  // other limits: hands off
            world(); in = fitCaller(0xFD0FDE); p = load(from, to, "[melee]\r\ncarry=1\r\n"); meleeCount = 1; C(!fits(melee[0].key, in)); drop(p); puts("ok melee kept");
        }
        // The weapon locker: only the melee question right after its opening question is answered with no, so nothing else is put down.
        const auto isMelee = [](u32 k) { return script(0x4A8B250, {k}) != 0; }; const auto opens = [] { return script(0x4A8B730, {5, 6, 0}) != 0; };
        world(); p = load(from, to, nullptr); run(4); C(isMelee(ST) && isMelee(melee[0].key) && !isMelee(PI)); C(!opens() && !isMelee(ST) && isMelee(ST)); C(!opens() && !isMelee(melee[2].key) && isMelee(melee[2].key));
        C(!opens()); Sleep(60); C(isMelee(ST)); selectionOff = true; C(opens() && isMelee(ST)); drop(p);
        world(); p = load(from, to, "[melee]\r\ncarry=1\r\n"); run(4); C(!opens() && isMelee(ST)); drop(p);
        world(); refuseLocker = true; p = load(from, to, nullptr); run(4); C(!opens() && isMelee(ST) && has("stopped") == 0 && has("locker takes one melee") == 1 && carried(0x3D4) == 5); drop(p); refuseLocker = false; puts("ok locker melee");
        // The weapon wheel at a car has one place for melee weapons and puts all others away. They stay, everything else goes on.
        const auto car = [](std::vector<Change> v) {
            Changes c{}; c.count = static_cast<u32>(v.size()); c.stride = 8; for (size_t i = 0; i < v.size(); i++) c.at[i] = &v[i]; const std::vector<Change> was = v; carOut.clear(); carIn.clear();
            C(script(0x44C2650, {5, 6, 8, 9, reinterpret_cast<u64>(&c)}) == 1); for (size_t i = 0; i < v.size(); i++) C(!memcmp(&v[i], &was[i], sizeof(Change)));  // the script's own list is as before
        };
        const auto change = [](u64 id, u64 kind, u32 what, bool chosen = false) { Change x{}; x.inventory = 77; x.guid[0] = id; x.guid[1] = kind; x.what = what; x.chosen = chosen; return x; };
        const std::vector<Change> bat{change(1, 8, 1), change(10, 8, 1), change(100, 7, 1), change(100 + TOYS - 1, 7, 1), change(2, 8, 1), change(99, 99, 1), change(11, 8, 4, true)};
        using Ids = std::vector<u32>;
        ownToy[0] = ownToy[TOYS - 1] = true;
        world(); ownToy[0] = ownToy[TOYS - 1] = true; p = load(from, to, nullptr); run(4); car(bat); C((carOut == Ids{2, 99}) && (carIn == Ids{11})); run(1); C(has("melee weapons stay with the player at a car") == 1);
        car(bat); run(1); C(has("melee weapons stay with the player at a car") == 1); car({change(10, 8, 1, true), change(2, 8, 1, true)}); C((carOut == Ids{2}) && carIn.empty()); car({}); C(carOut.empty() && carIn.empty());
        C(script(0x44C2650, {5, 6, 8, 9, 0}) == 1); drop(p);
        world(); p = load(from, to, "[melee]\r\ncarry=1\r\n"); run(4); car(bat); C(carOut.size() == 6 && carIn.size() == 1); drop(p);  // as the game does it
        world(); refuseCar = true; p = load(from, to, nullptr); run(4); car(bat); C(carOut.size() == 6 && has("stopped") == 0 && has("puts melee weapons away at a car") == 1); C(!opens() && !isMelee(ST)); drop(p); refuseCar = false; ownToy[0] = ownToy[TOYS - 1] = false; puts("ok car melee");
    }
    {   // round 4: sports things and tools
        world(); Plugin p = load(from, to, nullptr); run(4); C(has("stopped") == 0 && has("left out") == 0 && has("cannot be put away") == 0 && page(gearNode).size() == 8); for (auto& t : toys) checkToy(t, t.price);
        for (auto& t : toys) C(*slotOf(t.key) == STOW && *flagOf(t.key) == 0x100);
        for (int i = 0; i < TOYS; i++) {  // for sale until owned, then the check mark; no other one changes
            C(rootOf(toys[i].key) == toys[i].key); ownToy[i] = true; run(1); C(!rootOf(toys[i].key) && shopSeesToy(i));  // a root, even a real one, makes the shop look in another slot
            for (int o = 0; o < TOYS; o++) if (o != i) C(rootOf(toys[o].key) == toys[o].key);
            ownToy[i] = false; run(1); C(rootOf(toys[i].key) == toys[i].key);
        }
        C((canSlots() == std::vector<u32>{0x1D2757A5, 0x2AE8F328, GUNSLOT, 0xB0D77466}) && has("Gas Can: the shop can hand it over now") == 1);
        {   // put away somewhere: not sold a second time
            const int can = toyOf(CAN), disc = can + 1; storedToy[can] = storedToy[disc] = true; run(1); C(!rootOf(CAN) && !rootOf(toys[disc].key) && has("Gas Can: put away somewhere") == 1 && has("Wheee Disc: put away somewhere") == 1);
            ownToy[can] = true; run(1); C(!rootOf(CAN)); ownToy[can] = storedToy[can] = storedToy[disc] = false; run(1); C(rootOf(CAN) == CAN && rootOf(toys[disc].key) == toys[disc].key);
        }
        C(!script(0x4A8AF50, {CAN}) && script(0x4A8AF50, {BINO}));  // the shop lets go of the can, other tools stay as they are
        {   // the ammo display asks for the group, then for the carry slot, and shows nothing for the melee slot
            const auto place = [](u32 k) { C(script(0x4A87C60, {k}) == 0x1234); return static_cast<u32>(script(0x4A87CC0, {1, 2, 3})); };
            C(place(CAN) == HAND && static_cast<u32>(script(0x4A87CC0, {1, 2, 3})) == 0x3B8F078A && place(toys[7].key) == 0x3B8F078A); carriedIn = 0x777; C(place(CAN) == 0x777); carriedIn = 0x3B8F078A;
        }
        {   // the can comes with fuel: a gift needs a free cost, a refill a price, and three packs must fit in
            Cost* q = cost(FUEL); C(q && q->v.n == 2); Var* v = reinterpret_cast<Var*>(q->v.ptr); C(v[0].id == FREE && v[0].pack == 1 && !v[0].cur.n && v[1].id == SHOP && v[1].pack == 333 && reinterpret_cast<Cur*>(v[1].cur.ptr)->amount == 5);
            C(limit(FUEL) == 1000 && *unlockByte(FUEL) == 0x0E && !onPage(gearNode, FUEL) && !sourceNode(FUEL) && !onPage(ammoNode, FUEL) && texts[FUEL] == "Gasoline");
        }
        C(texts[toys[0].key] == "Golf Driver" && texts[toys[4].key] == "Mini Golf Putter" && !texts.count(toys[5].key) && !texts.count(toys[8].key)); drop(p);
        world(); p = load(from, to, "[driver]\r\nname=Holz\r\nprice=99\r\n[mini_football]\r\nprice=7\r\n[basketball]\r\nprice=33\r\nstowable=0\r\n[gas_can]\r\nenabled=0\r\n"); run(4); checkToy(toys[0], 99); checkToy(toys[10], 7); checkToy(toys[8], 33); C(*flagOf(toys[8].key) == 0x102 && *slotOf(toys[8].key) == HAND && texts[toys[0].key] == "Holz" && !cost(FUEL) && !sourceNode(FUEL));
        C(!onPage(gearNode, toys[6].key) && !sourceNode(toys[6].key) && !*unlockByte(toys[6].key) && script(0x4A8AF50, {CAN}) && *flagOf(toys[6].key) == 0x102 && !rootOf(toys[6].key)); drop(p);
        world(); *reinterpret_cast<u32*>(gearNode) = 1; p = load(from, to, nullptr); run(4); C(has("left out") == 6 && has("stopped") == 0); checkToy(toys[0], 150); checkGun(FL); checkMelee(melee[0], 50); drop(p);
        world(); refuseTool = true; p = load(from, to, nullptr); run(4); C(script(0x4A8AF50, {CAN}) && has("Gas Can: the shop cannot put it away") == 1 && has("stopped") == 0 && onPage(gearNode, CAN)); checkGun(FL); drop(p); refuseTool = false;
        world(); refuseHud = true; p = load(from, to, nullptr); run(4); script(0x4A87C60, {CAN}); C(static_cast<u32>(script(0x4A87CC0, {1, 2, 3})) == 0x3B8F078A && has("Gas Can: no fuel display") == 1 && has("stopped") == 0 && onPage(gearNode, CAN)); checkGun(FL); drop(p); refuseHud = false;
        world(); slotIgnored = true; p = load(from, to, nullptr); run(4); C(has("Gas Can left out") == 1 && has("stopped") == 0 && !sourceNode(CAN)); checkGun(FL); drop(p); slotIgnored = false;
        world(); *reinterpret_cast<u32*>(*reinterpret_cast<u8**>(defOf(CAN))) = 1; p = load(from, to, nullptr); run(4); C(has("Gas Can left out") == 1 && has("stopped") == 0 && canSlots().size() == 3); checkGun(FL); drop(p);
        world(); specs.erase(BINO); p = load(from, to, nullptr); run(4); C(*flagOf(toys[7].key) == 0x102 && *flagOf(toys[0].key) == 0x100 && has("left out") == 0); drop(p);
        world(); p = load(from, to, "[gas_can]\r\nstowable=0\r\nammo_pack=100\r\nammo_price=9\r\n"); run(4); C(*flagOf(CAN) == 0x102 && reinterpret_cast<Var*>(cost(FUEL)->v.ptr)[1].pack == 100); drop(p);
        world(); spec(toys[7].key, specType(HAND, 0x55), 0x102); p = load(from, to, nullptr); run(4); C(*flagOf(toys[7].key) == 0x102 && *slotOf(toys[7].key) == HAND && has("Wheee Disc: cannot be put away") == 1 && has("left out") == 0); drop(p); puts("ok sports and tools");
    }
    {   // rubber rounds: only an ammo line. The game does the switching; the mod loads normal rounds when they run out
        world(); Plugin p = load(from, to, nullptr); run(4); C(has("stopped") == 0 && has("left out") == 0); checkAmmo(RUB, 50, 36, 100);
        C(!sourceNode(RUB, lockerSource) && !onPage(pistolNode, RUB) && !sourceNode(PA) && *unlockByte(PI) == 0x0E && rootOf(RUB) == 0 && !texts[RUB].empty());
        // The mod never loads anything: the game switches in the modify menu and goes back to normal rounds by itself.
        inHand = PI; pistolLoad = RUB; pistolRounds = rubber = 50; run(3); rubber = 0; run(3); C(!pistolSets && pistolLoad == RUB && has("stopped") == 0); drop(p);
        world(); p = load(from, to, "[rubber_pistol_ammo]\r\nammo_pack=20\r\nammo_price=9\r\nammo_max=200\r\nswitch_key=k\r\n"); run(4); checkAmmo(RUB, 20, 9, 200); drop(p);
        world(); p = load(from, to, "[rubber_pistol_ammo]\r\nenabled=0\r\n"); run(4); C(!sourceNode(RUB) && !onPage(ammoNode, RUB) && !*unlockByte(RUB) && cost(RUB)->v.n == 1); checkGun(FL); drop(p);
        world(); reinterpret_cast<Var*>(cost(RUB)->v.ptr)->pack = 49; p = load(from, to, nullptr); run(4); C(has("left out") == 1 && has("stopped") == 0 && !sourceNode(RUB)); checkGun(FL); drop(p);
        for (auto& s : softs) {  // every kind: page, price, limit; one switched off leaves the others
            world(); p = load(from, to, nullptr); run(4); C(has("left out") == 0); checkAmmo(s.ammo, s.pack, s.price, s.max); C(!sourceNode(s.normal) && !sourceNode(s.ammo, lockerSource) && !onPage(pistolNode, s.ammo) && !texts[s.ammo].empty());
            drop(p);
            world(); p = load(from, to, ("[" + std::string(s.section) + "]\r\nenabled=0\r\n").c_str()); run(4); for (auto& o : softs) C((sourceNode(o.ammo) != 0) == (&o != &s)); C(has("stopped") == 0); drop(p);
        }
        {   // the sniper ammo has no picture in the game and gets the one of the normal ammo, all others keep their own
            const auto pic = [](u32 k) { return *reinterpret_cast<u32*>(defOf(k) + 0x28); }; const auto model = [](u32 k) { return *reinterpret_cast<u64*>(defOf(k) + 0x20); };
            const auto give = [](u32 k, u64 m, u32 t) { *reinterpret_cast<u64*>(defOf(k) + 0x20) = m; *reinterpret_cast<u32*>(defOf(k) + 0x28) = t; };
            world(); give(0x4C98087B, 0x1D98A1B2C3D4E5F6, 0x8EA5C4CA); give(0x0D05319F, 5, 6); give(RIFLE, 7, 8); give(PA, 11, 12); give(0x90083D3B, 13, 14); give(FA, 0x602968F15A5B5D28, 16); give(CA, 0, 0); p = load(from, to, nullptr); run(4);
            C(pic(SNIPE) == 0x8EA5C4CA && model(SNIPE) == 7 && pic(RIFLE) == 8 && model(RIFLE) == 7 && pic(0x4C98087B) == 0x8EA5C4CA && model(CA) == 11 && pic(CA) == 12 && model(FA) == 13 && pic(FA) == 16 && model(PA) == 11 && model(0x90083D3B) == 13 && has("borrows the model") == 5 && has("stopped") == 0);
            const size_t n = L.size(); run(5); C(L.size() == n); drop(p);
            world(); give(0x4C98087B, 21, 22); give(RIFLE, 0xBAD, 8); p = load(from, to, nullptr); run(4); C(model(SNIPE) == 21 && pic(SNIPE) == 22 && has("stopped") == 0); drop(p);  // no such box in the game: the normal one
        }
        world(); reinterpret_cast<Var*>(cost(SNIPE)->v.ptr)[0].pack = 21; p = load(from, to, nullptr); run(4); C(has("left out") == 1 && !sourceNode(SNIPE) && sourceNode(SHELL)); drop(p);
        world(); { Cost* q = cost(RIFLE); *q = mk(RIFLE, 30, 32, true); } p = load(from, to, nullptr); run(4); C(has("left out") == 1 && !sourceNode(RIFLE) && sourceNode(SNIPE)); drop(p); puts("ok rubber rounds");
    }
    {   // adrenaline in convenience stores: only when it is switched on, right behind Zombix
        const auto amount = [](u32 k) { Cost* q = cost(k); C(q && q->v.n == 1); Var* v = reinterpret_cast<Var*>(q->v.ptr); C(v->id == SHOP && v->pack == 1 && v->cur.n == 1); return reinterpret_cast<Cur*>(v->cur.ptr)->amount; };
        const auto sold = [&](u32 price) {
            const auto s = page(storeNode); C(s.size() == 4 && s[0].key == ZO && s[1].key == AD && s[2].key == 0xDBECA8C0 && s[3].key == SMOKES && s[1].tag == TAG && !s[1].flags && !s[1].pres && !s[1].other && !s[1].group);
            C(sourceNode(AD, storeSource) == NC && sourceNode(ZO, storeSource) == NC && storeSource->n == 4 && *unlockByte(AD) == 0x0E && amount(AD) == price && !sourceNode(AD) && !sourceNode(AD, lockerSource) && cost(ZO)->v.n == 2);
        };
        const auto notSold = [&] { C(page(storeNode).size() == 3 && storeSource->n == 3 && !*unlockByte(AD) && amount(AD) == 8); };
        const std::string shipped = [] { std::string t; FILE* f = nullptr; C(!fopen_s(&f, "config/special-weapons-buyable.ini", "rb") && f); char b[4096]; for (size_t n; (n = fread(b, 1, sizeof(b), f)) > 0;) t.append(b, n); fclose(f); return t; }();
        C(shipped.find("[adrenaline]") != std::string::npos);
        Plugin p;
        for (const char* off : {static_cast<const char*>(nullptr), "", "[adrenaline]\r\nprice=20\r\n", "[adrenaline]\r\nenabled=0\r\nprice=20\r\n", shipped.c_str()}) {
            world(); p = load(from, to, off); run(4); notSold(); C(has("Adrenaline in convenience stores: off") == 1 && has("left out") == 0 && has("stopped") == 0); checkGun(FL); drop(p);
        }
        world(); p = load(from, to, "[adrenaline]\r\nenabled=1\r\n"); run(4); sold(8); C(has("Adrenaline in convenience stores: on, $8") == 1 && has("convenience stores: page 3 -> 4 entries, listed=1") == 1 && has("left out") == 0 && has("stopped") == 0); checkGun(FL); checkThrown(MO, MA, 75, 5);
        const size_t lines = L.size(); run(20); C(L.size() == lines); sold(8);
        menuDb(); run(3); sold(8); C(onPage(pistolNode, FL)); drop(p);  // the game loads its menus again
        world(); p = load(from, to, "[adrenaline]\r\nenabled=1\r\nprice=25\r\n"); run(4); sold(25); drop(p);
        world(); p = load(from, to, "[adrenaline]\r\nenabled=1\r\nprice=0\r\n"); run(4); sold(8); C(has("[adrenaline] price=0 ignored") == 1); drop(p);
        // anything unexpected costs only the adrenaline
        world(); *reinterpret_cast<u32*>(storeNode) = 1; p = load(from, to, "[adrenaline]\r\nenabled=1\r\n"); run(4); C(has("Adrenaline left out") == 1 && has("stopped") == 0 && page(storeNode).size() == 3 && storeSource->n == 3); checkGun(FL); drop(p);
        world(); reinterpret_cast<Cur*>(reinterpret_cast<Var*>(cost(AD)->v.ptr)->cur.ptr)->amount = 9; p = load(from, to, "[adrenaline]\r\nenabled=1\r\nprice=25\r\n"); run(4); C(has("Adrenaline left out") == 1 && has("stopped") == 0 && amount(AD) == 9 && page(storeNode).size() == 3); checkGun(FL); drop(p);
        noUnlock = AD; world(); p = load(from, to, "[adrenaline]\r\nenabled=1\r\n"); run(4); C(has("Adrenaline left out") == 1 && has("stopped") == 0 && page(storeNode).size() == 3); checkGun(FL); drop(p); noUnlock = 0;
        // every weapon off: the adrenaline alone still works
        std::string alone = "[adrenaline]\r\nenabled=1\r\n"; for (const char* n : {"coil_shocker", "flare_gun", "molotov", "flash_grenade", "homing_launcher", "speargun", "baseball_bat", "aluminum_bat", "machete", "pool_cue", "driver", "iron", "wedge", "putter", "mini_putter", "tennis_racket", "gas_can", "wheee_disc", "basketball", "football", "mini_football", "volleyball", "rubber_pistol_ammo", "rubber_rifle_ammo", "soft_shotgun_ammo", "soft_sniper_ammo"}) alone += std::string("[") + n + "]\r\nenabled=0\r\n";
        world(); p = load(from, to, alone.c_str()); run(10); sold(8); C(has("stopped") == 0 && has("only the adrenaline stays") == 1); untouched(FL, FA); drop(p); puts("ok adrenaline");
    }
    {   // own names follow the language of the game
        const u32 drv = toys[0].key, mini = toys[4].key, langs[] = {0x64CB58DA, 0xAA176149, 0x16E0B732, 0xC15B10C4, 0xA39448F0, 0xBCC4F740, 0x0FFE1DB5, 0xCF079985, 0x1A5A82DA, 0xB45136C5, 0x05EB1317, 0x8CC421EB};
        world(); language = 0x64CB58DA; Plugin p = load(from, to, "[driver]\r\nname=Golf Driver\r\n[iron]\r\nname=Mein Eisen\r\n[wedge]\r\nname=\r\n"); run(4);
        C(texts[drv] == "Golf-Driver" && texts[mini] == "Minigolfschl\xC3\xA4ger" && texts[FUEL] == "Benzin" && texts[SHELL] == "Nicht-t\xC3\xB6" "dliche Schrotflintenmunition" && texts[toys[1].key] == "Mein Eisen" && texts[toys[2].key] == "Golf-Wedge");  // the old default is not a name of the player's
        for (u32 id : langs) {
            language = id; run(2); C(texts[drv] != "" && texts[toys[1].key] == "Mein Eisen" && texts[FUEL] != "Gasoline" && texts[drv].size() < 64);
        }
        C(texts[drv] == "\xE3\x82\xB4\xE3\x83\xAB\xE3\x83\x95\xE3\x83\x89\xE3\x83\xA9\xE3\x82\xA4\xE3\x83\x90\xE3\x83\xBC");
        for (u32 id : {0x742DDC13u, 0x12345678u}) { language = 0x64CB58DA; run(2); language = id; run(2); C(texts[drv] == "Golf Driver" && texts[FUEL] == "Gasoline"); }
        const size_t n = L.size(); run(10); C(L.size() == n && has("stopped") == 0); drop(p); language = 0x742DDC13; puts("ok languages");
    }
    {   // launchers: settings, one off, another page, another root
        world(); Plugin p = load(from, to, "[homing_launcher]\r\nprice=30000\r\nammo_pack=2\r\nammo_price=450\r\nammo_max=8\r\n[speargun]\r\nenabled=0\r\n"); run(4);
        checkLauncher(HO_, HR, HA, 30000, 2, 450, 8); noLauncher(SP); C(!sourceNode(SA) && limit(SA) == 10 && !*unlockByte(SP) && !*unlockByte(SR)); drop(p);
        world(); *reinterpret_cast<u32*>(launchNode) = 1; p = load(from, to, nullptr); run(4); C(has("left out") == 2 && has("stopped") == 0 && !sourceNode(HO_) && !sourceNode(SP) && !sourceNode(SA)); checkGun(FL); checkThrown(MO, MA, 75, 5); drop(p);
        world(); *reinterpret_cast<u32*>(lockerLaunch) = 1; p = load(from, to, nullptr); run(4); C(has("stopped") == 0 && onPage(launchNode, HO_) && !sourceNode(HO_, lockerSource) && onPage(lockerNode, FL)); drop(p);
        oddRoot = true; world(); p = load(from, to, nullptr); run(4); C(has("Speargun left out") == 1 && has("stopped") == 0); noLauncher(SP); checkLauncher(HO_, HR, HA, 22000, 1, 400, 5); drop(p); oddRoot = false; puts("ok launchers");
    }
    {   // thrown weapons: own price and limit, one of them off
        world(); Plugin p = load(from, to, "[molotov]\r\nprice=99\r\nammo_max=9\r\n[flash_grenade]\r\nenabled=0\r\n"); run(4);
        checkThrown(MO, MA, 99, 9); notThrown(FBA); C(limit(RV) == 60 && page(thrownNode).size() == 3 && has("stopped") == 0); checkGun(FL); drop(p); puts("ok thrown settings");
    }
    {   // a changed game price, a missing unlock record or another page costs only the thrown weapons concerned
        world(); reinterpret_cast<Cur*>(reinterpret_cast<Var*>(cost(MA)->v.ptr)[1].cur.ptr)->amount = 76; Plugin p = load(from, to, nullptr); run(4);
        C(has("Molotov left out") == 1); notThrown(MA); checkThrown(FB, FBA, 30, 5); checkGun(FL); checkGun(CO); drop(p);
        noUnlock = MA; world(); p = load(from, to, nullptr); run(4); C(has("Molotov left out") == 1); notThrown(MA); checkThrown(FB, FBA, 30, 5); checkGun(FL); drop(p); noUnlock = 0;
        world(); *reinterpret_cast<u32*>(thrownNode) = 1; p = load(from, to, nullptr); run(4); C(has("left out") == 2 && has("stopped") == 0 && !sourceNode(MA) && !sourceNode(FBA) && page(thrownNode).size() == 2); checkGun(FL); checkGun(CO); drop(p); puts("ok thrown left out");
    }
    {   // native runners such as Tequila append sections: larger image, same game
        world(); imageSize = 185020416; Plugin p = load(from, to, nullptr); run(4); C(has("stopped") == 0 && has("left out") == 0 && before.count(0x58A5EB0) == 1 && before.count(0x58A5DF0) == 1 && has("cut down") == 0 && has("185020416") == 1); checkGun(FL); checkGun(CO); drop(p);
        // a smaller image or another time stamp is another game: nothing is touched, and the log says what was found
        for (int bad = 0; bad < 3; bad++) {
            world(); imageSize = bad == 0 ? 184995839 : bad == 1 ? 184995840 : 185020416; imageStamp = bad ? 0x6AF783D5 : 0x6AF783D4; p = load(from, to, nullptr); run(4);
            C(has("stopped: other game build") == 1 && has(std::to_string(imageSize).c_str()) == 1 && has(bad ? "6AF783D5" : "6AF783D4") == 1 && hooked.empty() && source->n == 91 && limit(FA) == 6 && limit(CA) == 12);
            untouched(FL, FA); untouched(CO, CA); drop(p);
        }
        imageSize = 184995840; imageStamp = 0x6AF783D4; puts("ok image size");
    }
    for (int bad = 0; bad < 2; bad++) {  // hooks impossible: stop before changing anything
        world(); refuseInner = bad; if (!bad) G[0x3EA83F0] ^= 1; Plugin p = load(from, to, nullptr); run(4); if (!bad) G[0x3EA83F0] ^= 1;
        C(has("stopped") == 1 && hooked.empty() && source->n == 91 && limit(FA) == 6 && limit(CA) == 12); untouched(FL, FA); untouched(CO, CA); notThrown(MA); notThrown(FBA); drop(p); printf("ok hooks refused %d\n", bad);
    }
    for (const char* old : {"coil-shocker.asi", "coil-shocker-root.asi", "flare-gun.asi"}) {  // beside a predecessor
        world(); put(dir + old); C(CopyFileA(from.c_str(), to.c_str(), FALSE)); HMODULE m = LoadLibraryA(to.c_str()); C(m); vise_plugin_info_v1 info{};
        C(reinterpret_cast<decltype(Plugin::init)>(GetProcAddress(m, "vise_plugin_init"))(&HO, &info) != VISE_OK && nTicks == 0 && has(old) == 1);
        FreeLibrary(m); DeleteFileA((dir + old).c_str()); DeleteFileA(to.c_str());
    }
    puts("ok predecessors");
    {   // the same with an overlay: a notice in the game names every old file, for a while, and nothing else happens
        world(); HO.register_hud = rhud; HO.unregister_hud = uhud; put(dir + "coil-shocker.asi"); put(dir + "flare-gun.asi");
        Plugin p = load(from, to, nullptr); C(hud && nTicks == 1 && hooked.empty() && has("inactive") == 1);
        char abs[MAX_PATH]{}; C(GetFullPathNameA(dir.c_str(), MAX_PATH, abs, nullptr) && abs[1] == ':'); const std::string full = abs;
        frame(); C(shown.empty() && !boxes);  // still loading
        run(1); frame(); C(boxes && shown.find("Special Weapons Buyable is switched off") != std::string::npos && shown.find("\n" + full + "coil-shocker.asi\n" + full + "flare-gun.asi\n") != std::string::npos && has(full.c_str()) == 0);
        C(shown.find("coil-shocker-root.asi") == std::string::npos); run(20); frame(); C(boxes); run(60); frame(); C(shown.empty() && !boxes);
        C(hooked.empty() && source->n == 91 && limit(FA) == 6); untouched(FL, FA); untouched(CO, CA); notThrown(MA); notThrown(FBA); drop(p); C(!hud);
        DeleteFileA((dir + "coil-shocker.asi").c_str()); DeleteFileA((dir + "flare-gun.asi").c_str());
        world(); Plugin q = load(from, to, nullptr); C(!hud); run(4); checkGun(FL); drop(q); puts("ok notice");  // clean folder: no notice
        HO = host();
    }
    puts("ALL OK");
}
