// On-screen censoring: blur or bars over nudists, dancers, women and Lucia, and a black screen. Whoever has no clothes on
// is made invisible until they have; Modesty 6 by Omar Raslan (MIT) does this too, and gave the idea.
//
// Idea and features based on Modesty 0.22 by KingofKFCJamal (github.com/KingofKFCJamal/Modesty-GTA6). The code below was
// written from scratch, because Modesty carries no licence: people come from worldGetAll, blur from ViceHook's drawBlur,
// and nudity is read from the clothes a person wears. Licence of this file: GPL-3.0-or-later.
#pragma once

namespace censor {
enum Style { NONE, BLUR, BARS };
static std::atomic<int> g_nude{BLUR}, g_women{BLUR}, g_lucia{BLUR};
static std::atomic<bool> g_untilDressed{true};  // women and Lucia: only while the loose clothes haven't arrived
static std::atomic<bool> g_hide{true};          // nobody unclothed is drawn at all
static std::atomic<bool> g_blackScenes{true};   // a cutscene with someone unclothed: black screen

static uint32_t (*pState)(uint32_t*);  // gameState, ViceHook 0.32+
static bool g_realBlur;                // real blur needs in_frame=1 in ViceHook.ini
static int g_cycle;                    // 0 as in the menu, 1 all blur, 2 off, 3 all bars
static bool g_cover;                   // black screen from the key

struct Person {
    Ped ped;
    bool woman = false, special = false, nude = false;
    bool hidden = false;  // made invisible by this mod
    int nudeReads = 0;   // readings in a row without clothes
    ULONGLONG next = 0;  // when to look at the clothes again
    int pelvis = -1, chest = -1;
};
static std::vector<Person> g_people;

// ---------- Who ----------
// Categories the game's table leaves unnamed, by what Kerosene's npc_kit_items.json files in them.
static constexpr uint32_t BODYSUIT = 0x908852AFu, CORSET = 0x96B79275u;
static constexpr uint32_t TOWEL = 0x93D8D754u;  // women's are bath towels; men's are nearly all neck towels, which cover nothing

static bool isNude(const std::vector<WornPiece>& w, bool woman) {
    static const std::vector<uint32_t> LOW = slots({"pants", "shorts", "skirts", "dress", "undies", "lingerie", "swimsuit",
                                                    "costume", "cycling", "coats", "fullbody"});
    static const std::vector<uint32_t> HIGH = slots({"tshirts", "shirts", "tanktops", "sweatshirts", "hoodies", "jackets",
                                                     "coats", "vests", "gilets", "dress", "bras", "lingerie", "swimsuit",
                                                     "costume", "cycling", "armortorso", "fullbody"});
    if (w.empty()) return false;  // still loading
    auto any = [&](const std::vector<uint32_t>& list) {
        return std::any_of(w.begin(), w.end(), [&](const WornPiece& x) { return has(list, x.category); });
    };
    bool low = any(LOW), high = any(HIGH);
    for (const WornPiece& x : w) {  // this mod's own pieces cover, whatever category they are in
        low = low || ourBottom(x.item);
        high = high || ourTop(x.item);
        const bool whole = x.category == BODYSUIT || (woman && x.category == TOWEL);
        low = low || whole;
        high = high || whole || x.category == CORSET;
    }
    return !low || (woman && !high);
}

static bool confirmedNude(Ped p) {
    return std::any_of(g_people.begin(), g_people.end(), [&](const Person& x) { return x.ped == p && x.nudeReads >= 2; });
}

// Takes someone out of the picture while they have nothing on. Nudists and dancers count from the first frame, before
// their clothes can be read. The player's own character is never hidden: that one gets a mask.
static void hideOrShow(Person& x, Ped me) {
    const Seen* s = find(x.ped);
    const bool bare = x.nude || (x.special && !(s && s->dressed));
    if (g_hide && g_cycle != 2 && bare && !(x.ped == me)) {
        if (ENTITY::IS_ENTITY_VISIBLE(x.ped)) ENTITY::SET_ENTITY_VISIBLE(x.ped, FALSE), x.hidden = true;
    } else if (x.hidden) {  // only whoever this mod hid
        ENTITY::SET_ENTITY_VISIBLE(x.ped, TRUE);
        x.hidden = false;
    }
}
static void showAll() {
    for (Person& x : g_people)
        if (x.hidden && ENTITY::DOES_ENTITY_EXIST(x.ped)) ENTITY::SET_ENTITY_VISIBLE(x.ped, TRUE), x.hidden = false;
}

static void refreshPeople(ULONGLONG now) {
    const std::vector<Ped> peds = allPeds();
    const Ped me = PLAYER::PLAYER_PED_ID();
    g_people.erase(std::remove_if(g_people.begin(), g_people.end(),
                                  [&](const Person& x) { return std::find(peds.begin(), peds.end(), x.ped) == peds.end(); }),
                   g_people.end());
    for (const Ped& p : peds) {
        auto it = std::find_if(g_people.begin(), g_people.end(), [&](const Person& x) { return x.ped == p; });
        if (it == g_people.end()) {
            if (!ENTITY::DOES_ENTITY_EXIST(p) || !PED::IS_PED_HUMAN(p)) continue;
            Person fresh;
            fresh.ped = p;
            fresh.woman = !PED::IS_PED_MALE(p);
            fresh.special = isNudeModel(p);
            fresh.pelvis = ENTITY::GET_ENTITY_BONE_INDEX_BY_NAME(p, static_cast<int>(joaat("skel_pelvis")));
            fresh.chest = ENTITY::GET_ENTITY_BONE_INDEX_BY_NAME(p, static_cast<int>(joaat("skel_spine3")));
            g_people.push_back(fresh);
            it = g_people.end() - 1;
        }
        if (now >= it->next) {
            const std::vector<WornPiece> w = worn(p);
            it->nude = isNude(w, it->woman);
            it->nudeReads = it->nude ? std::min(it->nudeReads + 1, 2) : 0;
            // Looks still loading, first readings and hidden people are looked at again soon.
            it->next = now + (w.empty() || it->nudeReads == 1 || it->hidden ? 150 : 700);
            Seen* s = find(p);
            auto on = [&](uint32_t item) {
                return !item || std::any_of(w.begin(), w.end(), [&](const WornPiece& x) { return x.item == item; });
            };
            if (s && s->dressed && !w.empty() && !(on(s->top) && on(s->bottom))) s->dressed = false;  // the game took them off
        }
        hideOrShow(*it, me);
    }
}

static int styleFor(const Person& x, Ped me) {
    if (g_cycle == 2) return NONE;
    int style = NONE;
    if (x.nude || x.special) style = g_nude;
    if (style == NONE && x.woman) {
        const bool mine = x.ped == me;
        style = mine ? g_lucia : g_women;
        const Seen* s = find(x.ped);
        if (style != NONE && g_untilDressed && g_enabled && s && s->dressed) style = NONE;
    }
    if (style != NONE && g_cycle == 1) style = BLUR;
    if (style != NONE && g_cycle == 3) style = BARS;
    return style;
}

// ---------- Where on screen ----------
struct Camera {
    Vector3 eye, right, up, front;
    float focal = 0, aspect = 16.0f / 9.0f;
};
static float dot(const Vector3& a, const Vector3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static Vector3 vec(float x, float y, float z) {
    Vector3 v;
    v.x = x, v.y = y, v.z = z;
    return v;
}
static Vector3 minus(const Vector3& a, const Vector3& b) { return vec(a.x - b.x, a.y - b.y, a.z - b.z); }

static Camera readCamera(HWND window) {
    Camera c;
    c.eye = CAM::GET_FINAL_RENDERED_CAM_COORD();
    const Vector3 r = CAM::GET_FINAL_RENDERED_CAM_ROT(2);  // x pitch, y roll, z heading; in radians in this game
    const float fov = CAM::GET_FINAL_RENDERED_CAM_FOV();
    if (fov > 1 && fov < 170) c.focal = 0.5f / std::tan(fov * 0.5f * 3.14159265f / 180.0f);
    const float cx = std::cos(r.x), sx = std::sin(r.x), cy = std::cos(r.y), sy = std::sin(r.y), cz = std::cos(r.z), sz = std::sin(r.z);
    c.front = vec(-sz * cx, cz * cx, sx);
    const Vector3 side = vec(cz, sz, 0), top = vec(sz * sx, -cz * sx, cx);
    c.right = vec(side.x * cy - top.x * sy, side.y * cy - top.y * sy, side.z * cy - top.z * sy);
    c.up = vec(top.x * cy + side.x * sy, top.y * cy + side.y * sy, top.z * cy + side.z * sy);
    RECT rc{};
    if (window && GetClientRect(window, &rc) && rc.bottom > 0 && rc.right > 0)
        c.aspect = static_cast<float>(rc.right) / static_cast<float>(rc.bottom);
    return c;
}

struct Box {
    float l = 2, t = 2, r = -2, b = -2;
    // Adds a ball of radius "metres" around the point. False when the point is behind the camera.
    bool add(const Camera& c, const Vector3& at, float metres) {
        const Vector3 d = minus(at, c.eye);
        const float depth = dot(d, c.front);
        if (depth < -metres || c.focal <= 0) return false;
        const float z = std::max(depth, 0.15f);
        const float x = 0.5f + dot(d, c.right) * c.focal / (z * c.aspect), y = 0.5f - dot(d, c.up) * c.focal / z;
        const float ry = metres * c.focal / z, rx = ry / c.aspect;
        l = std::min(l, x - rx), r = std::max(r, x + rx), t = std::min(t, y - ry), b = std::max(b, y + ry);
        return true;
    }
    bool clip() {
        l = std::clamp(l, 0.0f, 1.0f), r = std::clamp(r, 0.0f, 1.0f), t = std::clamp(t, 0.0f, 1.0f), b = std::clamp(b, 0.0f, 1.0f);
        return r - l > 0.001f && b - t > 0.001f;
    }
};

static void body(const Person& x, Vector3& hip, Vector3& chest) {
    const Vector3 at = ENTITY::GET_ENTITY_COORDS(x.ped, FALSE);
    hip = at, chest = at, chest.z += 0.40f;
    if (x.pelvis < 0 || x.chest < 0) return;
    const Vector3 h = ENTITY::GET_WORLD_POSITION_OF_ENTITY_BONE(x.ped, x.pelvis);
    const Vector3 c = ENTITY::GET_WORLD_POSITION_OF_ENTITY_BONE(x.ped, x.chest);
    const Vector3 torso = minus(c, h), away = minus(h, at);
    const float size = dot(torso, torso);
    if (size > 0.01f && size < 0.8f && dot(away, away) < 9.0f) hip = h, chest = c;  // only if the skeleton makes sense
}

static void solid(Box box) {
    if (box.clip()) drawRect(box.l, box.t, box.r - box.l, box.b - box.t, 0x101014FFu);
}
static bool draw(const Camera& c, const Person& x, int style) {
    Vector3 hip, chest;
    body(x, hip, chest);
    Box all;
    const bool a = all.add(c, hip, 0.42f), b = all.add(c, chest, 0.42f);
    if ((!a && !b) || !all.clip()) return false;
    if (style == BARS) {
        Box low, high;
        if (low.add(c, hip, 0.26f)) solid(low);
        if (x.woman && high.add(c, chest, 0.24f)) solid(high);
    } else if (g_realBlur) {
        drawBlur(all.l, all.t, all.r - all.l, all.b - all.t, std::clamp((all.b - all.t) * 0.25f, 0.03f, 0.2f), 0x80808030u);
    } else {
        drawRect(all.l, all.t, all.r - all.l, all.b - all.t, 0x6B6B70FFu);  // no real blur available: a plain panel
    }
    return true;
}

// ---------- Keys ----------
// The key for a character on the player's own layout: on ABNT2, for one, [ and ] sit elsewhere.
static int keyOf(wchar_t c, int fallback) {
    const SHORT k = VkKeyScanW(c);
    return k == -1 ? fallback : (k & 0xFF);
}
static bool down(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

static bool readIniBlur() {
    wchar_t path[MAX_PATH]{};
    if (!GetModuleFileNameW(GetModuleHandleW(L"ViceHook.dll"), path, MAX_PATH)) return false;
    std::wstring file(path);
    file = file.substr(0, file.find_last_of(L"\\/") + 1) + L"ViceHook.ini";
    return GetPrivateProfileIntW(L"overlay", L"in_frame", 0, file.c_str()) != 0;
}

static void script() {
    const int cycleKey = keyOf(L'[', VK_OEM_4), coverKey = keyOf(L']', VK_OEM_6);
    load(pState, "gameState");
    g_realBlur = readIniBlur();
    while (!PLAYER::PLAYER_PED_ID().valid() || !g_ready) WAIT(500);
    if (!g_realBlur) logLine("[HayaVI] no in_frame=1 in ViceHook.ini: blur becomes a plain grey panel");

    bool cycleWas = false, coverWas = false, sceneBlack = false, sceneShown = false;
    ULONGLONG coverSince = 0, nextList = 0, hideUntil = 0;
    HWND window = nullptr;
    for (;;) {
        WAIT(0);
        const ULONGLONG now = GetTickCount64();
        const HWND front = GetForegroundWindow();
        DWORD pid = 0;
        if (front) GetWindowThreadProcessId(front, &pid);
        const bool focused = pid == GetCurrentProcessId();
        if (focused) window = front;

        const uint32_t state = pState ? pState(nullptr) : 0;
        const bool scene = (state & 128u) != 0;  // VH_STATE_CUTSCENE

        const bool cycle = focused && down(cycleKey), cover = focused && down(coverKey);
        if (cycle && !cycleWas) {
            g_cycle = (g_cycle + 1) % 4;
            static const char* const NAMES[] = {"Censor: as set in the menu", "Censor: all blur", "Censor: off", "Censor: all bars"};
            notice(NAMES[g_cycle]);
        }
        cycleWas = cycle;
        // A tap switches the black screen on or off; holding keeps it only while the key is down.
        if (cover && !coverWas) {
            if (sceneBlack && !g_cover) sceneBlack = false, sceneShown = true;  // show this scene
            else g_cover = !g_cover;
            coverSince = now;
        }
        if (!cover && coverWas && now - coverSince > 400) g_cover = false;
        coverWas = cover;

        // The game stops scripts in the pause menu: stop drawing first, so nothing stays stuck on screen.
        VhPad pad{};
        if ((focused && down(VK_ESCAPE)) || (getPadState(&pad) && (pad.buttons & 0x0030)) || (state & (8u | 16u | 32u))) hideUntil = now + 250;
        if (now < hideUntil) continue;

        if (!scene || !g_blackScenes) sceneBlack = false;
        if (!scene) sceneShown = false;
        if (now >= nextList) refreshPeople(now), nextList = now + 50;
        if (g_cover || sceneBlack) {
            drawRect(0, 0, 1, 1, 0x000000FFu);
            continue;
        }

        const Camera camera = readCamera(window);
        const Ped me = PLAYER::PLAYER_PED_ID();
        int drawn = 0;
        for (const Person& x : g_people) {
            const int style = styleFor(x, me);
            const bool blackens = scene && g_blackScenes && !sceneShown && g_cycle != 2 && x.nudeReads >= 2;  // a look still loading can read as nude once
            if (((style == NONE || x.hidden) && !blackens) || drawn >= 64 || !ENTITY::DOES_ENTITY_EXIST(x.ped)) continue;
            const Vector3 d = minus(ENTITY::GET_ENTITY_COORDS(x.ped, FALSE), camera.eye);
            const float far2 = dot(d, d);
            if (far2 > 80.0f * 80.0f || (!x.hidden && ENTITY::IS_ENTITY_OCCLUDED(x.ped))) continue;
            if (blackens && far2 < 15.0f * 15.0f) {
                sceneBlack = true;  // until the scene ends
                drawRect(0, 0, 1, 1, 0x000000FFu);
                break;
            }
            if (style != NONE && !x.hidden && draw(camera, x, style)) ++drawn;
        }
    }
}
}  // namespace censor
