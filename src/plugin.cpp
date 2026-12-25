// Haya VI: loose and long clothes, a hood, toned-down proportions and on-screen censoring for GTA VI
// (offline story mode, game build 1.0.2.1).
//
// Uses only pieces the game already has (pieces.h) and the game's own body controls. Nobody is ever left undressed:
// an old piece only comes off once the new one is on.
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
static std::atomic<int> g_reduce{60};      // how much body proportions are reduced, 0 to 100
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

// ---------- Every woman seen so far ----------
struct Seen {
    Ped ped;
    bool dressed = false;
    bool changed = false;  // the game changed her clothes while dress() was waiting
    int tries = 0;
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

// Puts on a piece from the list; if the chosen one doesn't load, tries the next ones. Returns the item worn, or 0.
template <size_t N> static uint32_t wear(Ped p, const Piece (&list)[N], uint32_t pick, int nibble) {
    for (uint32_t i = 0; i < 3; ++i) {
        const Piece& piece = list[(pick + i) % N];
        uint8_t key[12] = {};
        std::memcpy(key, &piece.item, 4);
        std::memcpy(key + 4, &piece.pack, 4);
        key[8] = static_cast<uint8_t>((nibble << 4) | 1);
        key[9] = 0x04;
        key[10] = 0x0F;
        key[11] = 0xFF;
        if (pEquip(p, key)) return piece.item;
        if (!ENTITY::DOES_ENTITY_EXIST(p)) return 0;
    }
    return 0;
}

template <size_t N> static bool in(const Piece (&list)[N], uint32_t item) {
    return std::any_of(std::begin(list), std::end(list), [&](const Piece& x) { return x.item == item; });
}

static bool dress(Ped p) {
    static const std::vector<uint32_t> UNIFORM =
        slots({"badges", "armortorso", "holstersleg", "holstersshoulder", "helmets", "costume", "parachutes"});
    static const std::vector<uint32_t> TOP =
        slots({"tshirts", "shirts", "tanktops", "sweatshirts", "hoodies", "jackets", "coats", "vests", "gilets"});
    static const std::vector<uint32_t> BOTTOM = slots({"pants", "shorts", "skirts"});
    static const std::vector<uint32_t> WHOLE = slots({"dress"});
    static const std::vector<uint32_t> HEAD = slots({"hats", "bandanas", "hairaccessories"});

    const std::vector<WornPiece> before = worn(p);
    if (before.empty()) return false;  // still loading
    for (const WornPiece& w : before)
        if (has(UNIFORM, w.category)) return true;  // police, medics and so on: already covered

    const int nibble = bodyNibble(p);
    if (nibble < 0) return false;
    const uint64_t mix = (p.a ^ (p.b * 0x9E3779B97F4A7C15ull)) * 0xD6E8FEB86659FD93ull;
    const uint32_t pick = static_cast<uint32_t>(mix >> 40);  // the same woman always gets the same clothes
    const bool hood = g_hood;
    const uint32_t bottom = g_trousers ? wear(p, PANTS, pick, nibble) : wear(p, SKIRTS, pick, nibble);
    const uint32_t top = hood ? wear(p, HOODS, pick / 16, nibble) : wear(p, SHIRTS, pick / 16, nibble);

    for (const WornPiece& w : worn(p)) {
        if (w.item == top || w.item == bottom) continue;
        const bool isTop = has(TOP, w.category) || in(HOODS, w.item) || in(SHIRTS, w.item);
        const bool isBottom = has(BOTTOM, w.category) || in(SKIRTS, w.item) || in(PANTS, w.item);
        const bool off = (top && isTop) || (bottom && isBottom) ||
                         (top && bottom && has(WHOLE, w.category)) || (top && hood && has(HEAD, w.category));
        if (off) pRemove(p, w.item);
    }
    return top && bottom;
}

// ---------- Proportions ----------
// "more" raises and "less" lowers the same measure; without a "less", "more" itself goes down. Height and head don't change.
struct Shape { uint32_t more, less; };
static const Shape SHAPES[] = {
    {0x377B0101u, 0x48F90678u},  // breast size
    {0x8A7D0C78u, 0xB2EFCB7Fu},  // breast roundness
    {0xF9DC7B4Cu, 0xC7717EDFu},  // cleavage
    {0x6C83D62Bu, 0},            // hip width
    {0x0978BF99u, 0x596B89F1u},  // hip fat
    {0x5A502AE2u, 0},            // butt size
    {0xB65F7951u, 0x1D70BFC2u},  // butt fat
    {0x525A6395u, 0x7636CA63u},  // thigh fat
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
            put(sh.more, std::max(-0.5f, more->value - amount * 0.5f));
        }
    }
}

// Gives the original bodies back when the mod is switched off or reloaded (otherwise the next load would take the reduced
// body for the original one and reduce it again). Doesn't wait, so it can run as an unload handler.
static void restoreBodies() {
    for (const Seen& s : g_seen)
        if (s.bodyRead && ENTITY::DOES_ENTITY_EXIST(s.ped))
            for (const Shape& sh : SHAPES)
                for (const BodyControl& c : s.body)
                    if (c.id == sh.more || (sh.less && c.id == sh.less)) pBodySet(s.ped, c.id, c.value);
    g_seen.clear();
}

// ---------- Loop ----------
static void pass() {
    const std::vector<Ped> peds = allPeds();
    g_seen.erase(std::remove_if(g_seen.begin(), g_seen.end(),
                                [&](const Seen& s) { return std::find(peds.begin(), peds.end(), s.ped) == peds.end(); }),
                 g_seen.end());

    const Ped me = PLAYER::PLAYER_PED_ID();
    const Vector3 a = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    std::vector<std::pair<float, Ped>> women;
    for (const Ped& p : peds) {
        if (!isWoman(p) || (p == me && !g_includeMe)) continue;
        const Vector3 b = ENTITY::GET_ENTITY_COORDS(p, FALSE);
        women.push_back({(a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z), p});
    }
    std::sort(women.begin(), women.end(), [](const auto& x, const auto& y) { return x.first < y.first; });

    int dressedNow = 0;
    for (const auto& w : women) {  // nearest first
        if (!g_enabled || g_changed) return;
        if (!ENTITY::DOES_ENTITY_EXIST(w.second)) continue;
        if (!find(w.second)) {
            Seen fresh;
            fresh.ped = w.second;
            g_seen.push_back(fresh);
        }
        shape(*find(w.second));
        Seen* s = find(w.second);
        if (s->dressed || s->tries >= 5 || dressedNow >= 8) continue;  // at most 8 a pass, so whoever comes close goes first
        ++s->tries;
        s->changed = false;
        ++dressedNow;
        const bool ok = dress(w.second);  // waits for the game: the list may change meanwhile
        if (Seen* again = find(w.second)) {
            again->dressed = ok && !again->changed;  // changed meanwhile: check her again on the next pass
            if (ok) again->tries = 0;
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

// ---------- Menu ----------
struct Toggle { const char* name; const char* help; std::atomic<bool>* value; };
static const Toggle TOGGLES[] = {
    {"Enabled", "Loose, long clothes for every woman.", &g_enabled},
    {"Cover the head (hood)", "Loose hoodie with the hood up. Off: a loose long-sleeved shirt.", &g_hood},
    {"Loose trousers instead of a skirt", "Off: a long skirt.", &g_trousers},
    {"Include my character", "Applies to Lucia while you play as her.", &g_includeMe},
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
    if (value != &censor::g_blackScenes && value != &censor::g_untilDressed) g_changed = true;  // clothing options only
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
            for (Seen& s : g_seen) s.dressed = false, s.tries = 0;
        if (on && !g_enabled) restoreBodies();
        on = g_enabled;
        if (on) pass();
        WAIT(300);
    }
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        unloadHandlerRegister(module, restoreBodies);
        scriptRegister(module, scriptMain);
        scriptRegisterAdditionalThread(module, censor::script);  // censoring draws every frame, without waiting for clothes
    } else if (reason == DLL_PROCESS_DETACH) {
        scriptUnregister(module);
    }
    return TRUE;
}
