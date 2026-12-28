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
constexpr u32 FREE = 0x3B79583B, SHOP = 0xC96FEC6B, CASH = 0x7C407083, SET = 0x15812A9B, LOCK = 0xE7D23526, NP = 0xF9E83DE3, NA = 0x2F9051DA, TAG = 0xD3B360C4, NOSLOT = 0xA1212100;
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
static u64 slots[16];                 // where each patched function jumps
static std::map<u64, int> fnAt;       // rva -> slot
static std::map<u64, u64> hooked;     // handle -> rva
static std::map<u64, u64> before;     // rva -> previous slot value
static u64 nextHandle = 100;
static std::map<u32, u32> visePrice; static bool own[2], rootOfFlare; static u64 invGuid[2][2] = {{1, 11}, {2, 22}};
static int32_t ammoCount; static int refuseInner;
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
static u32 gRoot(u32 w) { return w == PI ? 0xB4728725 : w == W1 ? 0xD01BFE8C : w == FL && rootOfFlare ? 0x1234 : 0; }
static int who(const u64* g) { for (int i = 0; i < 2; i++) if (g && own[i] && g[0] == invGuid[i][0] && g[1] == invGuid[i][1]) return i; return -1; }
static int32_t gCount(u32, const u64*, u32) { return 0; }
static bool gEntry(u32, const u64*, u32, u32, void*) { return false; }
static bool gInUse(u32, const u64*) { return false; }
static bool gGet(u32, const u64* g, void* o) { const int i = who(g); if (i < 0) return false; Item d{}; d.item = i ? CO : FL; memcpy(o, &d, sizeof(d)); return true; }
template <class F> F inner(u64 rva) { return reinterpret_cast<F>(G + rva); }
static void hRoot(Frame* f) { f->ret[0] = inner<decltype(&gRoot)>(0x4AB3470)(static_cast<u32>(f->args[0])); }
static void hCount(Frame* f) { f->ret[0] = static_cast<u64>(static_cast<int64_t>(inner<decltype(&gCount)>(0x3EA83F0)(static_cast<u32>(f->args[0]), reinterpret_cast<u64*>(f->args[1]), static_cast<u32>(f->args[2])))); }
static void hEntry(Frame* f) { f->ret[0] = inner<decltype(&gEntry)>(0x3EA8280)(static_cast<u32>(f->args[0]), reinterpret_cast<u64*>(f->args[1]), static_cast<u32>(f->args[2]), static_cast<u32>(f->args[3]), reinterpret_cast<void*>(f->args[4])); }
static void hInUse(Frame* f) { f->ret[0] = inner<decltype(&gInUse)>(0x3EA7A50)(static_cast<u32>(f->args[0]), reinterpret_cast<u64*>(f->args[1])); }
static void hGet(Frame* f) { f->ret[0] = inner<decltype(&gGet)>(0x3EA7E90)(static_cast<u32>(f->args[0]), reinterpret_cast<u64*>(f->args[1]), reinterpret_cast<void*>(f->args[2])); }
static u64 script(u64 rva, std::vector<u64> a) { u64 r[4]{}; Frame f{a.data(), r, static_cast<int32_t>(a.size())}; reinterpret_cast<void (*)(Frame*)>(G + rva)(&f); return r[0]; }
static u64 rootOf(u32 w) { return script(0x4A82A90, {w}); }

// ---- databases
static u8* unlockByte(u32 k) {
    u8* db = *reinterpret_cast<u8**>(G + 0xA922F90); struct R { u32 k, p; u64 v; }; const u32 n = *reinterpret_cast<u32*>(db);
    R* r = *reinterpret_cast<R**>(db + 8); for (u32 i = k & (n - 1);; i = (i + 1) & (n - 1)) { if (r[i].k == k) return reinterpret_cast<u8*>(r[i].v); if (!r[i].k) return nullptr; }
}
static Cost* cost(u32 k) { u8* db = *reinterpret_cast<u8**>(G + 0xABB9AA8); H& h = *reinterpret_cast<H*>(db + 0x30); Cost* c = reinterpret_cast<Cost*>(h.ptr); for (int i = 0; i < h.n; i++) { C(!i || c[i - 1].key < c[i].key); if (c[i].key == k) return c + i; } return nullptr; }
static Lim* limits(u32 k, int& n) { u8* db = *reinterpret_cast<u8**>(G + 0xABB75A0); H& h = *reinterpret_cast<H*>(db + 0x58); for (int i = 0; i < h.n; i++) { u8* r = reinterpret_cast<u8*>(h.ptr) + i * 0x68; if (*reinterpret_cast<u32*>(r) == k) { H& l = *reinterpret_cast<H*>(r + 8 + 0x40); n = l.n; return reinterpret_cast<Lim*>(l.ptr); } } n = 0; return nullptr; }
static int limit(u32 k) { int n; Lim* l = limits(k, n); for (int i = 0; i < n; i++) if (l[i].slot == 0xB0117842) return static_cast<int>(l[i].max); return -1; }
static u8 *pistolNode, *ammoNode, *lockerNode; static H *source, *lockerSource;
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
    u8* top = arr<u8>(0x40); u64* kids = arr<u64>(2); kids[0] = reinterpret_cast<u64>(ammoNode); kids[1] = reinterpret_cast<u64>(pistolNode);
    *reinterpret_cast<u32*>(top) = 7; *reinterpret_cast<H*>(top + 0x18) = {reinterpret_cast<u64>(kids), 2, 2, 0};
    u64* roots = arr<u64>(1); roots[0] = reinterpret_cast<u64>(top);
    u8* rec = arr<u8>(2 * 0x28); *reinterpret_cast<u32*>(rec) = SET; *reinterpret_cast<H*>(rec + 8) = {reinterpret_cast<u64>(roots), 1, 1, 0};
    // The weapon locker: the game lists the Coil Shocker there itself, without a parts page, but not the Flare Gun.
    Menu* k = arr<Menu>(9); std::copy(g, g + 8, k); k[8] = {CO, TAG, 0, 0, 0, 0};
    lockerNode = arr<u8>(0x40); *reinterpret_cast<u32*>(lockerNode) = NP; *reinterpret_cast<H*>(lockerNode + 0x28) = {reinterpret_cast<u64>(k), 9, 9, 0};
    u64* lroots = arr<u64>(1); lroots[0] = reinterpret_cast<u64>(lockerNode);
    *reinterpret_cast<u32*>(rec + 0x28) = LOCK; *reinterpret_cast<H*>(rec + 0x30) = {reinterpret_cast<u64>(lroots), 1, 1, 0};
    *reinterpret_cast<H*>(db + 0x10) = {reinterpret_cast<u64>(rec), 2, 2, 0};
    std::vector<Src> s; for (u32 p : pistols) s.push_back({p, NP}); s.push_back({RV, NA}); for (u32 i = 0; s.size() < 91; i++) s.push_back({0x20000000 + i * 0x1010101, 0x55});
    std::sort(s.begin(), s.end(), [](Src x, Src y) { return x.key < y.key; });
    Src* sp = arr<Src>(91); std::copy(s.begin(), s.end(), sp); u8* set = arr<u8>(2 * 0x18); *reinterpret_cast<u32*>(set) = SET; source = reinterpret_cast<H*>(set + 8); *source = {reinterpret_cast<u64>(sp), 91, 91, 0};
    std::vector<Src> ls; for (u32 p : pistols) ls.push_back({p, NP}); ls.push_back({CO, NP}); std::sort(ls.begin(), ls.end(), [](Src x, Src y) { return x.key < y.key; });
    Src* lp = arr<Src>(9); std::copy(ls.begin(), ls.end(), lp); *reinterpret_cast<u32*>(set + 0x18) = LOCK; lockerSource = reinterpret_cast<H*>(set + 0x20); *lockerSource = {reinterpret_cast<u64>(lp), 9, 9, 0};
    *reinterpret_cast<H*>(db + 0x20) = {reinterpret_cast<u64>(set), 2, 2, 0}; at<u64>(0xABB8E50) = reinterpret_cast<u64>(db);
}
// The game puts a loaded database in place; what it reads right then is what a save is cut down to.
static int cutFlare, cutCoil;
static bool gMount(u8* loader, u64* res) { *reinterpret_cast<u64*>(loader + 0xC50) = *res; if (loader == G + 0xABB6950) { cutFlare = limit(FA); cutCoil = limit(CA); } return true; }
static void world() {
    for (auto& f : fnAt) (void)f; fnAt.clear(); hooked.clear(); before.clear(); L.clear(); texts.clear(); visePrice.clear(); nTicks = 0; own[0] = own[1] = rootOfFlare = false; ammoCount = 0; refuseInner = 0;
    if (G) VirtualFree(G, 0, MEM_RELEASE);
    G = static_cast<u8*>(VirtualAlloc(nullptr, 184995840, MEM_RESERVE, PAGE_EXECUTE_READWRITE)); C(G);
    const std::vector<u8> undoH = {0x48, 0x83, 0xC4, 0x28, 0x5F, 0x5E};
    const auto handler = [&](u64 rva, u8 js, void* t) { func(rva, {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, js}, undoH, t); };
    handler(0x4A82A90, 0x30, &hRoot); handler(0x3E8A0D0, 0x38, &hCount); handler(0x3E8A130, 0x46, &hEntry); handler(0x3E8A6A0, 0x35, &hInUse); handler(0x3E8A4B0, 0x39, &hGet);
    func(0x3EA83F0, {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x38, 0x49, 0x89, 0xD6}, {0x48, 0x83, 0xC4, 0x38, 0x5B, 0x5F, 0x5E, 0x41, 0x5E}, &gCount);
    func(0x3EA8280, {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x38, 0x48, 0x89, 0xD6}, {0x48, 0x83, 0xC4, 0x38, 0x5B, 0x5D, 0x5F, 0x5E, 0x41, 0x5E, 0x41, 0x5F}, &gEntry);
    func(0x3EA7A50, {0x56, 0x57, 0x48, 0x83, 0xEC, 0x38, 0x48, 0x89, 0xD7}, {0x48, 0x83, 0xC4, 0x38, 0x5F, 0x5E}, &gInUse);
    func(0x3EA7E90, {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x89, 0xD7}, {0x48, 0x83, 0xC4, 0x30, 0x5B, 0x5F, 0x5E, 0x41, 0x5E, 0x41, 0x5F}, &gGet);
    func(0x58A5DF0, {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x02, 0x48, 0x85, 0xC0}, {0x48, 0x83, 0xC4, 0x20, 0x5B, 0x5F, 0x5E, 0x41, 0x5E, 0x41, 0x5F}, &gMount);
    // Root starts with sub rsp,28h; call 81790h; ... The code behind the call undoes both and goes on.
    const u8 rootHead[] = {0x48, 0x83, 0xEC, 0x28, 0xE8, 0x17, 0xE3, 0x5C, 0xFB, 0x48, 0x85, 0xC0, 0x74, 0x08, 0x8B, 0x40, 0x70};
    memcpy(commit(0x4AB3470, 64), rootHead, sizeof(rootHead)); func(0x81790, {}, {0x48, 0x83, 0xC4, 0x30}, &gRoot); fnAt[0x4AB3470] = fnAt[0x81790]; fnAt.emplace(0xFFFFFFFF, 0);
    // Allocator: mov rax,rcx; mov rcx,rdx; mov rdx,rax; jmp f(bytes, align)
    u8* a = static_cast<u8*>(commit(0x4D9C140, 64)); const u8 ah[] = {0x48, 0x89, 0xC8, 0x48, 0x89, 0xD1, 0x48, 0x89, 0xC2, 0xE9, 0, 0, 0, 0, 0x48, 0x87, 0xCA, 0x48, 0xB8}; memcpy(a, ah, sizeof(ah));
    const u64 ga = reinterpret_cast<u64>(&gameAlloc); memcpy(a + sizeof(ah), &ga, 8); a[sizeof(ah) + 8] = 0xFF; a[sizeof(ah) + 9] = 0xE0;

    std::vector<Cost> c = {mk(RV, 50, 32, true), mk(FA, 1, 50, false), mk(FL, 1, 375, false), mk(PI, 1, 300, false), mk(0x90000000, 1, 5, false)};
    std::sort(c.begin(), c.end(), [](const Cost& x, const Cost& y) { return x.key < y.key; });
    Cost* cp = arr<Cost>(c.size()); std::copy(c.begin(), c.end(), cp); u8* cdb = arr<u8>(256); *reinterpret_cast<H*>(cdb + 0x30) = {reinterpret_cast<u64>(cp), static_cast<u16>(c.size()), static_cast<u16>(c.size()), 0}; at<u64>(0xABB9AA8) = reinterpret_cast<u64>(cdb);
    u8* idb = arr<u8>(256); u8* rows = arr<u8>(3 * 0x68); const u32 ids[3] = {FA, RV, CA}; const int mx[3] = {6, 60, 12};
    for (int i = 0; i < 3; i++) { u8* r = rows + i * 0x68; *reinterpret_cast<u32*>(r) = ids[i]; *reinterpret_cast<u32*>(r + 16) = ids[i]; Lim* l = arr<Lim>(2); l[0] = {0, 0xD7E2D44A, 0}; l[1] = {mx[i], 0xB0117842, 0}; *reinterpret_cast<H*>(r + 0x48) = {reinterpret_cast<u64>(l), 2, 2, 0}; }
    *reinterpret_cast<H*>(idb + 0x58) = {reinterpret_cast<u64>(rows), 3, 3, 0}; at<u64>(0xABB75A0) = reinterpret_cast<u64>(idb);
    struct R { u32 k, p; u64 v; }; R* ur = arr<R>(64); for (u32 k : {FL, FA, CO, CA, PI, RV}) { u32 i = k & 63; while (ur[i].k) i = (i + 1) & 63; u8* b = arr<u8>(8); *b = k == PI || k == RV ? 0x0E : 0x00; ur[i] = {k, 0, reinterpret_cast<u64>(b)}; }
    u8* udb = arr<u8>(32); *reinterpret_cast<u32*>(udb) = 64; *reinterpret_cast<u32*>(udb + 4) = 6; *reinterpret_cast<u64*>(udb + 8) = reinterpret_cast<u64>(ur); at<u64>(0xA922F90) = reinterpret_cast<u64>(udb);
    menuDb();
}

// ---- host
static void VISE_CALL lg(void*, vise_log_level_t, vise_str_view_t s) { L.emplace_back(s.data, s.len); }
static vise_status_t VISE_CALL rt(void*, vise_tick_fn f, void*, vise_handle_t* h) { ticks[nTicks++] = f; h->id = 7; return VISE_OK; }
static vise_status_t VISE_CALL ut(void*, vise_handle_t) { return VISE_OK; }
static vise_status_t VISE_CALL qc(void*, vise_str_view_t, int32_t* o) { *o = 1; return VISE_OK; }
static vise_status_t VISE_CALL ti(void*, vise_target_image_info_v1* i) { i->image_size = 184995840; i->coff_timestamp = 0x6AF783D4; i->base_address = reinterpret_cast<u64>(G); return VISE_OK; }
static vise_status_t VISE_CALL rh(void*, const vise_hook_desc_v1* d, vise_handle_t* o) {
    if (before.count(d->target_rva)) return VISE_ERR_ALREADY_REGISTERED;
    C(fnAt.count(d->target_rva)); if (memcmp(G + d->target_rva, d->expected, d->expected_len)) return VISE_ERR_NOT_FOUND;
    if (refuseInner && d->target_rva == 0x4AB3470) return VISE_ERR_NOT_SUPPORTED;
    u64& s = slots[fnAt[d->target_rva]]; *d->original = reinterpret_cast<void*>(s); before[d->target_rva] = s; s = reinterpret_cast<u64>(d->detour); o->id = static_cast<decltype(o->id)>(++nextHandle); hooked[o->id] = d->target_rva; return VISE_OK;
}
static vise_status_t VISE_CALL uh(void*, vise_handle_t h) { C(hooked.count(h.id)); const u64 r = hooked[h.id]; slots[fnAt[r]] = before[r]; before.erase(r); hooked.erase(h.id); return VISE_OK; }
static vise_status_t VISE_CALL nat(void*, u64 h, vise_native_ctx_v1* c) {
    const u32 k = static_cast<u32>(c->args[0]); u64& r = c->returns[0]; c->return_count = 1; int n = 0;
    switch (h) {
    case 0x2E5B68EBD9A750A6: r = rootOf(k); break;
    case 0x77CCC02E92A2AE4E: r = k == FL || k == CO; break;
    case 0x70CEED7D1368EFE5: r = k == FL ? FA : CA; break;
    case 0x4023EC4D016F5443: { u32* o = reinterpret_cast<u32*>(c->args[1]); o[0] = k; o[1] = 0xA9BF2F76; o[2] = 5; r = 1; break; }
    case 0x6D2FBEBBFE02252C: { Cost* q = cost(k); r = q ? q->v.n : 0; break; }
    case 0x8A50F6947A775EB4: case 0x49FBF18A3B499F38: case 0xF79734D90E203BC7: { u8* b = unlockByte(k); r = b && (*b & 0x0E) == 0x0E; break; }
    case 0xD790C2F4B1F419C5: r = sourceNode(k, static_cast<u32>(c->args[1]) == LOCK ? lockerSource : source) != 0; break;
    case 0x8BA6C1B45C849525: r = 0; break;
    case 0x5649534554585354: texts[k] = reinterpret_cast<const char*>(c->args[1]); r = 1; break;
    case 0x5649534549435354: visePrice[k] = static_cast<u32>(c->args[1]); r = 1; break;
    case 0x6471F11FF69D8A77: c->return_count = 2; c->returns[0] = 5; c->returns[1] = 6; break;
    case 0x770BD74372134FD0: r = own[static_cast<u32>(c->args[2]) == CO]; break;
    case 0xAA86B93EC62DDFCE: r = static_cast<u64>(ammoCount); break;
    case 0x1D895AB517F1AF41: r = static_cast<u64>(limit(k)); break;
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
    C(page(lockerNode).size() == (flare ? 10u : 9u) && lockerSource->n == (flare ? 10 : 9) && !onPage(lockerNode, FA) && !sourceNode(FA, lockerSource));
}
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
        checkGun(CO); checkGun(FL); checkLocker(true); checkAmmo(CA, 4, 20, 36); checkAmmo(FA, 1, 50, 18); C(flarePrice() == 375 && visePrice.size() == 1 && visePrice[CO] == 450);
        C(source->n == 95 && page(pistolNode).size() == 10 && page(ammoNode).size() == 11 && !texts[FA].empty() && !texts[CA].empty());
        for (int s = 0; s < 4; s++) {  // every mix of owned weapons
            own[0] = s & 1; own[1] = (s & 2) != 0; run(1);
            C(rootOf(FL) == (own[0] ? 0 : FL) && rootOf(CO) == (own[1] ? 0 : CO) && rootOf(PI) == 0xB4728725 && rootOf(W1) == 0xD01BFE8C);
            C(shopSeesOwned(0, FL) == own[0] && shopSeesOwned(1, CO) == own[1]);
        }
        const size_t lines = L.size(); run(20); C(L.size() == lines && source->n == 95);
        ammoCount = 7; run(1); C(has("Flare Gun: ammo 0 -> 7") == 1 && has("Coil Shocker: ammo 0 -> 7") == 1);
        menuDb(); run(3); checkGun(CO); checkGun(FL); checkLocker(true); C(source->n == 95 && page(ammoNode).size() == 11); drop(p); puts("ok defaults");
    }
    {   // game start: the item database comes before any tick, and a save right after it must meet the high limits
        world(); u64& db = at<u64>(0xABB75A0); u64 res[2] = {db, 0}; db = 0; cutFlare = cutCoil = 0; Plugin p = load(from, to, nullptr);
        const auto mount = [&](u64 loader) { commit(loader, 0xC58); return reinterpret_cast<bool (*)(u8*, u64*)>(G + 0x58A5DF0)(G + loader, res); };
        C(mount(0xABB75A8) && !db); db = res[0]; C(limit(FA) == 6 && limit(CA) == 12); db = 0;  // another database: hands off
        C(mount(0xABB6950) && db == res[0]); C(cutFlare == 18 && cutCoil == 36 && limit(RV) == 60);
        run(4); checkAmmo(CA, 4, 20, 36); checkAmmo(FA, 1, 50, 18); C(has("carry limit") == 4 && has("before the save") == 2 && has("stopped") == 0);
        C(mount(0xABB6950)); run(2); C(limit(FA) == 18 && limit(CA) == 36); drop(p); puts("ok early limit");
    }
    {   // an unexpected limit is left alone, early too
        world(); u64& db = at<u64>(0xABB75A0); u64 res[2] = {db, 0}; int n; limits(FA, n)[1].max = 7; db = 0; Plugin p = load(from, to, nullptr); commit(0xABB6950, 0xC58);
        reinterpret_cast<bool (*)(u8*, u64*)>(G + 0x58A5DF0)(G + 0xABB6950, res); C(cutFlare == 7 && cutCoil == 36); run(4); C(limit(FA) == 7 && has("carry limit left alone") == 1); checkGun(FL); drop(p); puts("ok odd limit");
    }
    {   // a different start of that function: the limits come with the first tick as before
        world(); G[0x58A5DF0] ^= 1; Plugin p = load(from, to, nullptr); run(4); C(limit(FA) == 18 && limit(CA) == 36 && has("cut down") == 1 && has("stopped") == 0); drop(p); puts("ok no early hook");
    }
    {   // a different weapon locker costs only the locker
        world(); *reinterpret_cast<u32*>(lockerNode) = 1; Plugin p = load(from, to, nullptr); run(10); checkGun(CO); checkGun(FL);
        C(has("weapon locker") == 1 && has("stopped") == 0 && !sourceNode(FL, lockerSource) && lockerSource->n == 9); drop(p); puts("ok other locker");
    }
    {   // settings of each weapon stay apart
        world(); Plugin p = load(from, to, "[coil_shocker]\r\nprice=500\r\nammo_pack=5\r\nammo_price=30\r\nammo_max=48\r\nammo_name=A\r\n[flare_gun]\r\nprice=999\r\nammo_pack=2\r\nammo_price=70\r\nammo_max=30\r\nammo_name=B\r\n"); run(4);
        checkAmmo(CA, 5, 30, 48); checkAmmo(FA, 2, 70, 30); C(flarePrice() == 999 && visePrice[CO] == 500 && texts[CA] == "A" && texts[FA] == "B"); drop(p); puts("ok settings");
    }
    for (int off = 0; off < 2; off++) {  // one weapon switched off: the game keeps its own data for it
        world(); Plugin p = load(from, to, off ? "[flare_gun]\r\nenabled=0\r\n" : "[coil_shocker]\r\nenabled=0\r\n"); run(4);
        untouched(off ? FL : CO, off ? FA : CA); checkGun(off ? CO : FL); checkLocker(!off); C(source->n == 93 && limit(off ? FA : CA) == (off ? 6 : 12)); own[0] = own[1] = true; run(1);
        C(shopSeesOwned(0, FL) == !off && shopSeesOwned(1, CO) == !!off); drop(p); printf("ok switched off %d\n", off);
    }
    {   // a changed game price drops only that weapon
        world(); reinterpret_cast<Cur*>(reinterpret_cast<Var*>(cost(FA)->v.ptr)->cur.ptr)->amount = 51; Plugin p = load(from, to, nullptr); run(4);
        C(has("Flare Gun left out") == 1 && has("stopped") == 0); untouched(FL, FA); checkGun(CO); checkAmmo(CA, 4, 20, 36); drop(p); puts("ok one left out");
    }
    for (int bad = 0; bad < 2; bad++) {  // hooks impossible: stop before changing anything
        world(); refuseInner = bad; if (!bad) G[0x3EA83F0] ^= 1; Plugin p = load(from, to, nullptr); run(4); if (!bad) G[0x3EA83F0] ^= 1;
        C(has("stopped") == 1 && hooked.empty() && source->n == 91 && limit(FA) == 6 && limit(CA) == 12); untouched(FL, FA); untouched(CO, CA); drop(p); printf("ok hooks refused %d\n", bad);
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
        C(hooked.empty() && source->n == 91 && limit(FA) == 6); untouched(FL, FA); untouched(CO, CA); drop(p); C(!hud);
        DeleteFileA((dir + "coil-shocker.asi").c_str()); DeleteFileA((dir + "flare-gun.asi").c_str());
        world(); Plugin q = load(from, to, nullptr); C(!hud); run(4); checkGun(FL); drop(q); puts("ok notice");  // clean folder: no notice
        HO = host();
    }
    puts("ALL OK");
}
