// Haya VI: loose and long clothes, a hood, toned-down proportions and on-screen censoring for GTA VI
// (offline story mode, game build 1.0.2.1).
//
// Uses only pieces the game already has (pieces.h) and the game's own body controls. Nobody is ever left undressed:
// an old piece only comes off once the new one is on, and whoever has no clothes stays invisible until they have.
//
// Needs ViceHook 0.29.2+ (pedWornEquip), 0.32+ for the automatic black screen, and Kerosene 0.13.5+ for the menu.
// Licence: GPL-3.0-or-later. Credits: mod template by gta6-mod-team; piece data and key format from Kerosene (ACDevkit);
// body controls by KLVS and Z-ROX, through the Modmee Character Editor, with names from SixNG (holdmysocks); censoring
// based on Modesty by KingofKFCJamal (see censor.h). Author: natandiasm. Co-author: Claude.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include "natives.h"
#include "kerosene_addon.h"
#include "nude_models.h"
#include "pieces.h"

#define MOD_ID "hayavi.mod"
#define MOD_NAME "Haya VI"
#ifndef MOD_VERSION  // CMakeLists.txt sets it from the VERSION file
#define MOD_VERSION "dev"
#endif

static HMODULE g_module;
static bool g_ready;  // ViceHook has every function needed and the game has loaded
static std::atomic<const KeroseneApiV1*> g_kerosene{nullptr};

// The menus only change these values; the script loop, which is allowed to wait, does the work.
static std::atomic<bool> g_enabled{true}, g_hood{true}, g_trousers{false}, g_includeMe{true};
static std::atomic<int> g_reduce{100};     // how much body proportions are reduced, 0 to 100
static std::atomic<bool> g_changed{false};  // an option changed: dress everyone again

// ---------- Newer ViceHook functions, looked up by name (the bundled SDK is older) ----------
struct WornPiece { uint32_t item, category; };
struct WornKey { uint32_t item, category; uint8_t key[12]; uint32_t hasKey; };
struct BodyControl { uint32_t id; float value; };
static int (*pWorn)(Ped, WornPiece*, int);
static int (*pWornKeys)(Ped, WornKey*, int);
static BOOL (*pEquip)(Ped, const uint8_t*);
static BOOL (*pRemove)(Ped, uint32_t);
static int (*pBody)(Ped, BodyControl*, int);
static BOOL (*pBodySet)(Ped, uint32_t, float);

template <class F> static bool load(F& f, const char* name) {
    const HMODULE vh = GetModuleHandleA("ViceHook.dll");
    const FARPROC p = vh ? GetProcAddress(vh, name) : nullptr;
    static_assert(sizeof f == sizeof p, "function pointer");
    std::memcpy(&f, &p, sizeof f);
    return p != nullptr;
}

static void notice(const std::string& text) {
    logLine(("[HayaVI] " + text).c_str());
    const KeroseneApiV1* k = g_kerosene;
    if (k) k->notify(k->context, text.c_str());
    else showNotification(text.c_str());
}

static bool isWoman(Ped p) {
    return p.valid() && ENTITY::DOES_ENTITY_EXIST(p) && PED::IS_PED_HUMAN(p) && !PED::IS_PED_MALE(p);
}

static std::vector<Ped> allPeds() {
    std::vector<Ped> peds(1024);
    const int n = worldGetAll(VH_WORLD_PEDS, peds.data(), 1024);
    peds.resize(static_cast<size_t>(std::clamp(n, 0, 1024)));
    return peds;
}

static uint32_t joaat(const std::string& s) {
    uint32_t h = 0;
    for (const char c : s) h += static_cast<uint8_t>(c), h += h << 10, h ^= h >> 6;
    h += h << 3, h ^= h >> 11;
    return h + (h << 15);
}
// Category ids, with the "alt" and "proxy" variants the game uses for the same part of the body.
static std::vector<uint32_t> slots(std::initializer_list<const char*> names) {
    std::vector<uint32_t> ids;
    for (const char* n : names)
        for (const char* pre : {"", "alt", "proxy"}) ids.push_back(joaat(std::string(pre) + n));
    return ids;
}
static bool has(const std::vector<uint32_t>& v, uint32_t x) { return std::find(v.begin(), v.end(), x) != v.end(); }

// Nudists, dancers and adult actors, by model.
static bool isNudeModel(Ped p) {
    const uint64_t model = vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, p);  // GET_ENTITY_MODEL with all 64 bits
    return std::find(std::begin(NUDE_MODELS), std::end(NUDE_MODELS), model) != std::end(NUDE_MODELS);
}

namespace censor { static bool confirmedNude(Ped p); }  // censor.h

// ---------- Every woman, and every unclothed man, seen so far ----------
struct Seen {
    Ped ped;
    bool dressed = false;
    bool changed = false;  // the game changed the clothes while dress() was waiting
    int tries = 0;         // failures in a row
    uint32_t attempt = 0;  // moves on to other pieces after a failure
    ULONGLONG retryAt = 0;
    uint32_t top = 0, bottom = 0;   // what this mod put on; 0 when their own clothes were kept
    std::vector<BodyControl> body;  // the original body, read once
    bool bodyRead = false;
};
static std::vector<Seen> g_seen;
static Seen* find(Ped p) {
    for (Seen& s : g_seen)
        if (s.ped == p) return &s;
    return nullptr;
}

// ---------- Clothes ----------
static std::vector<WornPiece> worn(Ped p) {
    std::vector<WornPiece> w(96);
    const int n = pWorn(p, w.data(), static_cast<int>(w.size()));
    w.resize(static_cast<size_t>(std::clamp(n, 0, 96)));
    return w;
}

// The body's gender comes from a piece she already wears (the high 4 bits of byte 8 of its key).
static int bodyNibble(Ped p) {
    std::vector<WornKey> keys(96);
    const int n = std::min(pWornKeys(p, keys.data(), 96), 96);
    for (int i = 0; i < n; ++i)
        if (keys[i].hasKey) return keys[i].key[8] >> 4;
    return -1;
}

// Pieces the game didn't load in time. Each one costs up to 6 s, so they are left alone for a while,
// and the whole list with them once a few have failed.
static std::map<uint64_t, ULONGLONG> g_slow;
static constexpr ULONGLONG SLOW_AFTER = 3000, SLOW_FOR = 180000;

// Puts on a piece from the list; if the chosen one doesn't load, tries one more. Returns the item worn, or 0.
template <size_t N> static uint32_t wear(Ped p, const Piece (&list)[N], uint32_t pick, int nibble) {
    const auto resting = [](const Piece& x) {
        const auto slow = g_slow.find((static_cast<uint64_t>(x.pack) << 32) | x.item);
        return slow != g_slow.end() && GetTickCount64() < slow->second;
    };
    if (std::count_if(std::begin(list), std::end(list), resting) >= 3) return 0;
    int left = 2;
    for (uint32_t i = 0; i < N && left > 0; ++i) {
        const Piece& piece = list[(pick % N + i) % N];
        if (resting(piece)) continue;
        const ULONGLONG start = GetTickCount64();
        --left;
        uint8_t key[12] = {};
        std::memcpy(key, &piece.item, 4);
        std::memcpy(key + 4, &piece.pack, 4);
        key[8] = static_cast<uint8_t>((nibble << 4) | 1);
        key[9] = 0x04;
        key[10] = 0x0F;
        key[11] = 0xFF;
        if (pEquip(p, key)) return piece.item;
        if (!ENTITY::DOES_ENTITY_EXIST(p)) return 0;
        const ULONGLONG end = GetTickCount64();
        if (end - start >= SLOW_AFTER) g_slow[(static_cast<uint64_t>(piece.pack) << 32) | piece.item] = end + SLOW_FOR;
    }
    return 0;
}

template <size_t N> static bool in(const Piece (&list)[N], uint32_t item) {
    return std::any_of(std::begin(list), std::end(list), [&](const Piece& x) { return x.item == item; });
}
static bool ourTop(uint32_t i) { return in(HOODS, i) || in(SHIRTS, i) || in(BACKUP_TOPS, i) || in(MEN_TOPS, i); }
static bool ourBottom(uint32_t i) { return in(SKIRTS, i) || in(PANTS, i) || in(BACKUP_BOTTOMS, i) || in(MEN_BOTTOMS, i); }

struct Outfit {
    bool done = false;
    uint32_t top = 0, bottom = 0;  // 0 when their own clothes were kept
};

// Police, medics and so on keep their clothes, but only if those really cover: a holster over a bikini doesn't count.
static bool coveringUniform(const std::vector<WornPiece>& w) {
    static const std::vector<uint32_t> GEAR = slots({"badges", "armortorso", "holstersleg", "holstersshoulder", "helmets", "parachutes"});
    static const std::vector<uint32_t> COSTUME = slots({"costume"}), SUIT = slots({"fullbody"});
    static const std::vector<uint32_t> TOP = slots({"tshirts", "shirts", "sweatshirts", "hoodies", "jackets", "coats"});
    static const std::vector<uint32_t> LEGS = slots({"pants"});
    auto any = [&](const std::vector<uint32_t>& list) {
        return std::any_of(w.begin(), w.end(), [&](const WornPiece& x) { return has(list, x.category); });
    };
    return any(COSTUME) || (any(GEAR) && (any(SUIT) || (any(TOP) && any(LEGS))));
}

static Outfit dress(Ped p, bool woman, uint32_t attempt) {
    static const std::vector<uint32_t> TOP =
        slots({"tshirts", "shirts", "tanktops", "sweatshirts", "hoodies", "jackets", "coats", "vests", "gilets"});
    static const std::vector<uint32_t> BOTTOM = slots({"pants", "shorts", "skirts"});
    static const std::vector<uint32_t> WHOLE = slots({"dress"});
    static const std::vector<uint32_t> HEAD = slots({"hats", "bandanas", "hairaccessories"});

    Outfit o;
    const std::vector<WornPiece> before = worn(p);
    if (before.empty()) return o;  // still loading
    if (woman && !isNudeModel(p) && coveringUniform(before)) {
        o.done = true;
        return o;
    }

    const int nibble = bodyNibble(p);
    if (nibble < 0) return o;
    const uint64_t mix = (p.a ^ (p.b * 0x9E3779B97F4A7C15ull)) * 0xD6E8FEB86659FD93ull;
    const uint32_t pick = static_cast<uint32_t>(mix >> 40) + attempt * 2;  // the same person always gets the same clothes
    const bool hood = woman && g_hood;
    uint32_t scarf = 0;
    if (woman) {
        o.bottom = g_trousers ? wear(p, PANTS, pick, nibble) : wear(p, SKIRTS, pick, nibble);
        if (!o.bottom) o.bottom = wear(p, BACKUP_BOTTOMS, pick, nibble);
        o.top = hood ? wear(p, HOODS, pick / 16 + attempt * 2, nibble) : wear(p, SHIRTS, pick / 16 + attempt * 2, nibble);
        if (!o.top) {
            o.top = wear(p, BACKUP_TOPS, pick / 16 + attempt * 2, nibble);
            if (o.top && hood) scarf = wear(p, SCARVES, pick, nibble);
        }
    } else {
        o.bottom = wear(p, MEN_BOTTOMS, pick, nibble);
        o.top = wear(p, MEN_TOPS, pick / 16 + attempt * 2, nibble);
    }

    for (const WornPiece& w : worn(p)) {
        if (w.item == o.top || w.item == o.bottom || w.item == scarf) continue;
        const bool isTop = has(TOP, w.category) || ourTop(w.item);
        const bool isBottom = has(BOTTOM, w.category) || ourBottom(w.item);
        const bool off = (o.top && isTop) || (o.bottom && isBottom) ||
                         (o.top && o.bottom && has(WHOLE, w.category)) || (o.top && hood && has(HEAD, w.category));
        if (off) pRemove(p, w.item);
    }
    o.done = o.top && o.bottom;
    return o;
}

// ---------- Proportions ----------
// "more" raises and "less" lowers the same measure; without a "less", "more" itself goes down, as far as
// "floor". Height, head and face don't change, so adults still look like adults.
struct Shape { uint32_t more, less; float floor = 0; };
static const Shape SHAPES[] = {
    {0xFBC18785u, 0x47164EB7u},  // chest fat
    {0x377B0101u, 0x48F90678u},  // breast size
    {0x8A7D0C78u, 0xB2EFCB7Fu},  // breast roundness
    {0xF9DC7B4Cu, 0xC7717EDFu},  // cleavage
    {0x6C83D62Bu, 0, -0.5f},     // hip width
    {0x0978BF99u, 0x596B89F1u},  // hip fat
    {0x5A502AE2u, 0, -0.5f},     // butt size
    {0xB65F7951u, 0x1D70BFC2u},  // butt fat
    {0x525A6395u, 0x7636CA63u},  // thigh fat
    {0xFC1AAED3u, 0},            // hip muscle
    {0x2267FEEBu, 0},            // butt muscle
    {0x9E37DC2Eu, 0},            // thigh muscle
};

static void shape(Seen& s) {
    std::vector<BodyControl> now(256);
    const int n = std::clamp(pBody(s.ped, now.data(), 256), 0, 256);
    if (!n) return;
    now.resize(static_cast<size_t>(n));
    if (!s.bodyRead) s.body = now, s.bodyRead = true;
    const float amount = static_cast<float>(g_reduce) / 100.0f;
    auto value = [](const std::vector<BodyControl>& list, uint32_t id) -> const BodyControl* {
        for (const BodyControl& c : list)
            if (c.id == id) return &c;
        return nullptr;
    };
    auto put = [&](uint32_t id, float to) {
        const BodyControl* c = value(now, id);
        if (c && std::fabs(c->value - to) > 0.01f) pBodySet(s.ped, id, to);
    };
    for (const Shape& sh : SHAPES) {
        const BodyControl* more = value(s.body, sh.more);
        const BodyControl* less = sh.less ? value(s.body, sh.less) : nullptr;
        if (less) {
            if (more) put(sh.more, more->value * (1.0f - amount));
            put(sh.less, std::min(1.0f, less->value + amount));
        } else if (more) {
            put(sh.more, more->value + (std::min(sh.floor, more->value) - more->value) * amount);
        }
    }
}

static void restoreBody(const Seen& s) {
    if (!s.bodyRead || !ENTITY::DOES_ENTITY_EXIST(s.ped)) return;
    for (const Shape& sh : SHAPES)
        for (const BodyControl& c : s.body)
            if (c.id == sh.more || (sh.less && c.id == sh.less)) pBodySet(s.ped, c.id, c.value);
}
// Gives the original bodies back when the mod is switched off or reloaded (otherwise the next load would take the reduced
// body for the original one and reduce it again). Doesn't wait, so it can run as an unload handler.
static void restoreBodies() {
    for (const Seen& s : g_seen) restoreBody(s);
    g_seen.clear();
}

// ---------- Loop ----------
static constexpr int MAX_TRIES = 5;
static constexpr ULONGLONG RETRY_AFTER = 30000;

struct Job {
    Ped ped;
    bool woman = false, bare = false;
    float distance = 0;
};

static void pass() {
    const std::vector<Ped> peds = allPeds();
    g_seen.erase(std::remove_if(g_seen.begin(), g_seen.end(),
                                [&](const Seen& s) { return std::find(peds.begin(), peds.end(), s.ped) == peds.end(); }),
                 g_seen.end());

    const Ped me = PLAYER::PLAYER_PED_ID();
    const Vector3 a = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    std::vector<Job> jobs;
    for (const Ped& p : peds) {
        Job j;
        j.ped = p;
        j.woman = isWoman(p);
        if (p == me && (!j.woman || !g_includeMe)) {  // Lucia gets her own body back when she is left out
            const auto mine = std::find_if(g_seen.begin(), g_seen.end(), [&](const Seen& s) { return s.ped == me; });
            if (mine != g_seen.end()) restoreBody(*mine), g_seen.erase(mine);
            continue;
        }
        if (!j.woman && (!ENTITY::DOES_ENTITY_EXIST(p) || !PED::IS_PED_HUMAN(p))) continue;
        j.bare = censor::confirmedNude(p) || isNudeModel(p);
        if (!j.woman && !j.bare) continue;  // men are only dressed when they have no clothes
        const Vector3 b = ENTITY::GET_ENTITY_COORDS(p, FALSE);
        j.distance = (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z);
        jobs.push_back(j);
    }
    // Whoever has no clothes goes first, then the nearest.
    std::sort(jobs.begin(), jobs.end(), [](const Job& x, const Job& y) { return x.bare != y.bare ? x.bare : x.distance < y.distance; });

    // Every body first: that doesn't wait, and dressing can take several seconds.
    for (const Job& j : jobs) {
        if (!find(j.ped)) {
            Seen fresh;
            fresh.ped = j.ped;
            g_seen.push_back(fresh);
        }
        if (j.woman) shape(*find(j.ped));
    }

    int dressedNow = 0;
    for (const Job& j : jobs) {
        if (!g_enabled || g_changed || dressedNow >= 8) return;  // at most 8 a pass, so whoever comes close goes first
        Seen* s = find(j.ped);
        if (!s || s->dressed || !ENTITY::DOES_ENTITY_EXIST(j.ped)) continue;
        if (s->tries >= MAX_TRIES && GetTickCount64() < s->retryAt) continue;
        s->changed = false;
        ++dressedNow;
        const Outfit o = dress(j.ped, j.woman, s->attempt);  // waits for the game: the list may change meanwhile
        if (Seen* again = find(j.ped)) {
            again->top = o.top, again->bottom = o.bottom;
            again->dressed = o.done && !again->changed;  // changed meanwhile: look again on the next pass
            if (o.done) {
                again->tries = 0;
            } else {
                ++again->attempt;
                if (++again->tries >= MAX_TRIES) again->retryAt = GetTickCount64() + RETRY_AFTER;
            }
        }
        WAIT(0);
    }
}

// The game changed someone's clothes (mission, cutscene, wardrobe): back in the queue. Waiting isn't allowed here.
static void onPedDressed(const char*, const char*, void*) {
    Ped peds[256];
    const int n = std::min(pedsDressed(peds, 256), 256);
    for (int i = 0; i < n; ++i)
        if (Seen* s = find(peds[i])) s->dressed = false, s->changed = true;
}

#include "censor.h"

static void undoAll() {  // unload handler: doesn't wait
    censor::showAll();
    restoreBodies();
}

// ---------- Menu ----------
struct Toggle { const char* name; const char* help; std::atomic<bool>* value; };
static const Toggle TOGGLES[] = {
    {"Enabled", "Loose, long clothes for every woman.", &g_enabled},
    {"Cover the head (hood)", "Loose hoodie with the hood up. Off: a loose long-sleeved shirt.", &g_hood},
    {"Loose trousers instead of a skirt", "Off: a long skirt.", &g_trousers},
    {"Include my character", "Applies to Lucia while you play as her.", &g_includeMe},
    {"Hide anyone unclothed", "Invisible until their clothes are on. Off: only blur or bars.", &censor::g_hide},
    {"Black screen in scenes with nudity", "Until the scene ends. The ] key shows the scene.", &censor::g_blackScenes},
    {"Censor only until dressed", "Women and Lucia. Off: always censored.", &censor::g_untilDressed},
};
struct Choice { const char* name; const char* help; std::atomic<int>* value; };
static const Choice CHOICES[] = {
    {"Censor: nudity and dancers", "Nudists, club dancers and anyone without clothes.", &censor::g_nude},
    {"Censor: women", "All other women.", &censor::g_women},
    {"Censor: Lucia", "Your own character.", &censor::g_lucia},
};
static const char* const STYLES[] = {"None", "Blur", "Bars"};
static const char* const REDUCE = "Reduce proportions (%)";
static const char* const REDUCE_HELP = "Bust, hips, butt and thighs. 0 leaves them as in the game.";

static void KEROSENE_CALL onToggleK(void* t, int32_t on) {
    std::atomic<bool>* value = static_cast<const Toggle*>(t)->value;
    *value = on != 0;
    if (value != &censor::g_hide && value != &censor::g_blackScenes && value != &censor::g_untilDressed) g_changed = true;  // clothing options only
}
static void KEROSENE_CALL onReduceK(void*, int32_t v) { g_reduce = std::clamp(static_cast<int>(v), 0, 100); }
static void KEROSENE_CALL onChoiceK(void* c, int32_t v) { *static_cast<const Choice*>(c)->value = std::clamp(static_cast<int>(v), 0, 2); }
static void onChoiceV(int, int, int v, void* c) { onChoiceK(c, v); }
static void onToggleV(int, int, int on, void* t) { onToggleK(t, on); }
static void onReduceV(int, int, int v, void*) { onReduceK(nullptr, v); }

KEROSENE_ADDON_MANIFEST(MOD_ID, MOD_NAME, MOD_VERSION, 3);

extern "C" {
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    out->abi_major = KEROSENE_ADDON_ABI_MAJOR;
    out->abi_minor = 3;
    snprintf(out->id, sizeof out->id, "%s", MOD_ID);
    snprintf(out->name, sizeof out->name, "%s", MOD_NAME);
    snprintf(out->version, sizeof out->version, "%s", MOD_VERSION);
    return KEROSENE_OK;
}

KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* api) {
    if (api->abi_major != KEROSENE_ADDON_ABI_MAJOR || !KEROSENE_API_HAS(api, notify)) return KEROSENE_UNSUPPORTED_ABI;
    void* c = api->context;
    const KeroMenu page = api->menu_create(c, MOD_NAME);
    const bool saves = KEROSENE_API_HAS(api, item_set_saved);  // options are kept between sessions
    for (const Toggle& t : TOGGLES) {
        const KeroItem row = api->add_toggle(c, page, t.name, t.help, t.value->load(), onToggleK, const_cast<Toggle*>(&t));
        if (saves && row) api->item_set_saved(c, row, 1);
    }
    for (const Choice& o : CHOICES) {
        const KeroItem row = api->add_list(c, page, o.name, o.help, STYLES, 3, o.value->load(), onChoiceK, const_cast<Choice*>(&o));
        if (saves && row) api->item_set_saved(c, row, 1);
    }
    const KeroItem row = api->add_int(c, page, "Reduce proportions", REDUCE_HELP, g_reduce, 0, 100, 10, "%d%%", onReduceK, nullptr);
    if (saves && row) api->item_set_saved(c, row, 1);
    g_kerosene = api;
    return KEROSENE_OK;
}

KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown(void) { g_kerosene = nullptr; }
}

static void addMenu() {
    const int page = menuPageAdd(g_module, MOD_NAME);
    for (const Toggle& t : TOGGLES) {
        VhMenuItem row{};
        row.size = sizeof row;
        row.kind = VH_ITEM_TOGGLE;
        row.label = t.name;
        row.value = t.value->load();
        row.callback = onToggleV;
        row.ctx = const_cast<Toggle*>(&t);
        menuItemAdd(page, &row);
    }
    for (const Choice& o : CHOICES) {
        VhMenuItem row{};
        row.size = sizeof row;
        row.kind = VH_ITEM_CHOICE;
        row.label = o.name;
        row.options = "None\nBlur\nBars";
        row.value = o.value->load();
        row.callback = onChoiceV;
        row.ctx = const_cast<Choice*>(&o);
        menuItemAdd(page, &row);
    }
    VhMenuItem row{};
    row.size = sizeof row;
    row.kind = VH_ITEM_SLIDER;
    row.label = REDUCE;
    row.value = g_reduce;
    row.max = 100;
    row.step = 10;
    row.callback = onReduceV;
    menuItemAdd(page, &row);
}

static void scriptMain() {
    addMenu();
    const bool ready = load(pWorn, "pedWorn") && load(pWornKeys, "pedWornKeys") && load(pEquip, "pedWornEquip") &&
                       load(pRemove, "pedWornRemove") && load(pBody, "pedBody") && load(pBodySet, "pedBodySet");
    while (!PLAYER::PLAYER_PED_ID().valid()) WAIT(500);
    if (!ready) {
        notice("Haya VI needs ViceHook 0.29.2 or newer.");
        for (;;) WAIT(1000);
    }
    g_ready = true;
    eventSubscribe(g_module, "ped_dressed", onPedDressed, nullptr);
    pedsDressed(nullptr, 0);  // the first call starts the watching
    notice("Haya VI is on. Options in F4 > Addons.");
    bool on = false;
    for (;;) {
        if (g_changed.exchange(false))
            for (Seen& s : g_seen) s.dressed = false, s.tries = 0, s.attempt = 0;
        if (on && !g_enabled) restoreBodies();
        on = g_enabled;
        if (on) pass();
        WAIT(300);
    }
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        unloadHandlerRegister(module, undoAll);
        scriptRegister(module, scriptMain);
        scriptRegisterAdditionalThread(module, censor::script);  // censoring draws every frame, without waiting for clothes
    } else if (reason == DLL_PROCESS_DETACH) {
        scriptUnregister(module);
    }
    return TRUE;
}
