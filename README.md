<p align="center">
  <img src="assets/haya-vi-logo.svg" alt="Haya VI logo" width="480">
</p>

<p align="center"><b>Play GTA VI's story without the nudity.</b><br>
Offline story mode · GPL-3.0-or-later<br>
Author: <a href="https://github.com/natandiasm">natandiasm</a> · Co-author: Claude</p>

<p align="center">
  <a href="https://github.com/natandiasm/Haya-VI/releases/latest"><img src="https://img.shields.io/github/v/release/natandiasm/Haya-VI?label=release" alt="Latest release"></a>
  <a href="https://github.com/natandiasm/Haya-VI/actions/workflows/build.yml"><img src="https://github.com/natandiasm/Haya-VI/actions/workflows/build.yml/badge.svg" alt="Build status"></a>
</p>

Haya VI hides anyone unclothed until they have clothes on, gives women, Lucia included, loose, long clothes and tones down body proportions. Every part can be switched off on its own.

**It is for anyone who would rather not see nudity**: people of any faith or none, parents, families sharing a living room, and streamers. *Haya* is an Arabic word for modesty; the name is where the idea started, not a limit on who it is for.

> **Status: not tested in the game yet.** It compiles with MinGW and Visual C++ 2022 and passed simulator checks. See [What has been checked](#what-has-been-checked).

**Contents:** [Requirements and downloads](#requirements-and-downloads) · [Install](#install) · [What it changes](#what-it-changes) · [What it doesn't change](#what-it-doesnt-change) · [Suggested settings](#suggested-settings) · [Options and keys](#options-and-keys) · [Known limits](#known-limits-and-points-to-review) · [Build](#build) · [Credits](#credits)

## Requirements and downloads

| You need | Version | What for | Download | Repository |
|---|---|---|---|---|
| **Haya VI** | Latest | This mod | [Latest release](https://github.com/natandiasm/Haya-VI/releases/latest) | [natandiasm/Haya-VI](https://github.com/natandiasm/Haya-VI) |
| **ViceHook** | 0.32 or newer | Loads the mod | [Latest release](https://github.com/0x000NULL/vicehook/releases/latest): `ViceHook-<version>-windows-x64.zip` | [0x000NULL/vicehook](https://github.com/0x000NULL/vicehook) |
| **Kerosene** | 0.13.5 or newer | The menu | ViceHook's installer can get it for you, or [kerosene.gg/download](https://kerosene.gg/download/) | [ACDevkit/Kerosene](https://github.com/ACDevkit/Kerosene) |

You also need GTA VI, Xbox Series build 1.0.2.1, on PC through a compatibility layer. Offline story mode only.

## Install

1. Back up your save. Run the game once, then close it.
2. Unzip ViceHook and run its `install.bat`. When it asks for a menu, press Enter for **Kerosene**: it downloads that too.
3. Copy `HayaVI.asi` to the mods folder, the one that holds `ViceHook.dll`.
4. In `ViceHook.ini`, set `in_frame=1` under `[overlay]`. Without it, blur becomes a plain grey panel.
5. Remove Modesty if you use it: the keys and masks would overlap.

If you install Kerosene from its own zip, check the ViceHook version afterwards: Kerosene 0.14.5 comes with ViceHook 0.29.2, which has no automatic black screen.

To uninstall, delete `HayaVI.asi` and restart the game.

Switching **Enabled** off gives bodies their original proportions back. Clothes already changed stay until the game dresses that person again.

## What it changes

### At a glance

| | Women | Lucia, while you play as her | Men |
|---|---|---|---|
| Clothes | Replaced | Replaced (optional) | Only given to men who have none |
| Body proportions | Reduced | Reduced (optional) | Not changed |
| Invisible | While unclothed | Never: blurred instead | While unclothed |
| Blur or bars | When unclothed, and until the new clothes arrive | Same | When unclothed |
| Black screen in cutscenes | When unclothed | When unclothed | When unclothed |

Nudists, club dancers and adult actors, women and men, are invisible from the moment they appear until they are dressed, underwear or not, and stay censored after that. They are recognised by a list of 25 character models.

### Clothes

| Part | By default | Alternative |
|---|---|---|
| Top | Loose hoodie, closed, long sleeves, **hood up** | Loose long-sleeved shirt or sweatshirt, head uncovered |
| Bottom | Long, loose skirt | Long, loose trousers |

The skirts are the longest ones without a slim cut found in the clothes the game's pedestrians wear. The long skirts in Lucia's own wardrobe all have a split, so they are not used.

Pedestrian clothes may fail to load. If so, women get a sweatshirt, wide trousers and, with the hood on, a headscarf from the game's wardrobe catalogue.

- **Comes off:** the old top, trousers, shorts, skirt or dress. With the hood on, also hats, bandanas and hair accessories.
- **Stays on:** shoes, jewellery, glasses, bags, underwear and everything else.
- An old piece only comes off once its replacement is on, so the mod never undresses anyone.
- The same woman keeps the same clothes, picked from 47 pieces the game already has, plus 13 backups.
- **Uniforms and gear are kept:** women wearing badges, body armour, holsters, helmets or parachutes keep their clothes if those include a top and full trousers. Costumes are kept too.
- **Unclothed men** get a long-sleeved top and trousers. Other men are left alone.
- If the game takes the new clothes off, they are put on again. After five failures the mod waits 30 seconds before trying again.

### Body proportions

Reduces the size and roundness of the bust, cleavage, hip width, butt size, chest, hip, butt and thigh fat, and hip, butt and thigh muscle. The strength goes from 0 (as in the game) to 100% and starts at **100%**. Height, head and face don't change.

### Censoring on screen

- **Invisible while unclothed:** nobody without clothes is drawn, except the character you play, who is blurred. They are still there: they can move, talk and be bumped into.
- **Blur or bars** over the chest and hips, up to 80 m away. Set separately for nudity and dancers, for other women, and for Lucia.
- **Black screen in cutscenes** when someone unclothed is within 15 m of the camera. It lasts until the scene ends, and a key shows the scene if you want it back.
- **Manual black screen** on a key, for any other moment.

## What it doesn't change

- **Game files:** none are modified. The mod is one `.asi` file.
- **Men's bodies, and the clothes of men who have some.**
- **Sound:** dialogue, music and sound effects still play, including during a black screen.
- **Anything that isn't a person:** posters, billboards, statues, and screens inside the game.
- **Other content:** violence, language and suggestive scenes where people keep their clothes on.

It lowers what you see, but it can't promise that nothing gets through. Read the [known limits](#known-limits-and-points-to-review) before playing with children around; the game's own age rating still applies.

## Suggested settings

| You want | Set |
|---|---|
| Only to avoid nudity, with everyone else as in the game | **Enabled** off (nobody is dressed, so unclothed people stay invisible), **Censor: women** and **Censor: Lucia** to None. Keep **Hide anyone unclothed** and the black screen on |
| Modest clothes, without covering the head | **Cover the head (hood)** off |
| The fullest coverage | Leave the defaults, and turn **Censor only until dressed** off to blur every woman at all times |

## Options and keys

Options are in the Kerosene menu, under **Addons > Haya VI**. It opens with F4 on larp and Vodka, F5 on Nerr, F6 on darner and F7 on VIctory. Kerosene keeps them between sessions.

| Option | Starts as | What it does |
|---|---|---|
| Enabled | On | Clothes and body proportions. Censoring has its own options below |
| Cover the head (hood) | On | Hoodie with the hood up. Off: a loose long-sleeved shirt |
| Loose trousers instead of a skirt | Off | Trousers instead of a long skirt |
| Include my character | On | Also applies the clothes and proportions to Lucia while you play as her |
| Hide anyone unclothed | On | Nobody without clothes is drawn until they have some. Off: only blur or bars |
| Black screen in scenes with nudity | On | Black screen until the cutscene ends |
| Censor only until dressed | On | Women and Lucia are censored only until the new clothes arrive. Off: always |
| Censor: nudity and dancers | Blur | None, Blur or Bars |
| Censor: women | Blur | None, Blur or Bars |
| Censor: Lucia | Blur | None, Blur or Bars |
| Reduce proportions | 100% | 0 to 100%, in steps of 10 |

| Key | Action |
|---|---|
| `[` | Cycles censoring: as set in the menu, all blur, off, all bars |
| `]` | Black screen. Tap to switch it on or off, or hold to keep it only while pressed. During an automatic black screen, it shows the scene |

**Off** on the `[` key also stops the automatic black screen and shows people who were hidden.

Kerosene keeps saved options, so someone updating from 0.2.0 may still have proportions at 60%.

## Known limits and points to review

- With **Enabled** off, women are never marked as dressed, so **Censor: women** covers them all the time unless set to None.
- Sound is not cut during a black screen.
- Sex scenes with clothes or underwear on don't trigger the black screen.
- Nudity can still show for a moment. New people are looked for every 0.05 s, but someone who undresses in front of you is only noticed at the next check, up to 0.7 s later.
- Someone important to a mission can be invisible if they are unclothed and can't be dressed. Turn **Hide anyone unclothed** off if that gets in the way.
- Nobody has seen yet how these pieces and the reduced proportions look in the game, including whether a body shows through the new clothes.
- Pressing Esc, Start or Back stops all drawing for 250 ms, the black screen included. This avoids a mask stuck over the pause menu.
- Cutscene detection relies on ViceHook's `VH_STATE_CUTSCENE`, which its own author had not yet seen working in the game.
- `isNude()` goes by clothing categories. The unnamed categories for bodysuits, corsets and bath towels are included; another unnamed one, or sports tops and leggings filed with the base body, can still cause a false positive, which now makes that person invisible until dressed. `fullbody` always counts as covered. The black screen needs two readings in a row.
- `readCamera()` and `Box::add()` assume camera rotation in radians and a vertical field of view.
- Clothing keys are built by hand in `wear()`: item, pack, gender and level-of-detail mask.

## Build

Windows, Visual Studio 2022 with C++, and CMake 3.21 or newer. The SDK headers and library are in `sdk/`.

```
build.cmd
```

This builds `build\Release\HayaVI.asi` and runs a short simulator test. It copies nothing to the game. `install.ps1` does that, and keeps a backup of an older copy.

## Releases

In **Actions > Release > Run workflow**, pick how the version goes up: `patch` (0.1.0 to 0.1.1, fixes), `minor` (0.1.0 to 0.2.0, new features) or `major` (0.1.0 to 1.0.0). The workflow updates the `VERSION` file, builds and tests the mod, and only then commits the new version to `main`, tags it and publishes the release. The menu shows the same version.

Every push to `main` and every pull request is also built and tested, without publishing anything.

## Code map

| File | What it does |
|---|---|
| `src/plugin.cpp` | Entry points, clothes, proportions and menus |
| `src/censor.h` | Masks, nudity check, black screen and keys. Included by `plugin.cpp` |
| `src/pieces.h` | Clothing pieces and their backups, as `{item, pack}` |
| `src/nude_models.h` | Nudist, dancer and adult actor models |
| `VERSION` | The mod's version, the only place it is written |

Two scripts run side by side as fibers on the game's script thread. `scriptMain` dresses people and may wait several seconds for an asset. `censor::script` draws every frame. They share `g_seen`, so no reference into it may be kept across a wait.

## What has been checked

- Compiles with MinGW-w64 (GCC 13). `build.cmd` passes on Windows with Visual Studio 2022 (GitHub Actions), with `/W4 /WX` and no warnings.
- Checked in ViceHook's simulator, with fake people added to it: hiding and showing unclothed people, dressing women and unclothed men, backup pieces, trying again after failures, uniforms, removing old pieces, reducing and restoring proportions, mask position, black screen and pausing. That fake world is not in this repository; `build.cmd` only checks loading and the "ViceHook too old" notice.
- **Not checked:** anything in the real game, and the `[` and `]` keys.

## Credits

- **[natandiasm](https://github.com/natandiasm):** author.
- **Claude (Anthropic):** co-author.
- **[Modesty](https://github.com/KingofKFCJamal/Modesty-GTA6) by KingofKFCJamal:** the idea, groups, modes and keys of the censoring. The code here was written from scratch, because Modesty has no licence.
- **[Modesty 6](https://github.com/Omar-Raslan-16006931/Modesty6) by Omar Raslan (MIT):** the idea of keeping someone invisible until dressed. No code was copied.
- **gta6-mod-team (vilaherba-design):** mod template and build scripts, GPL-3.0-or-later.
- **[Kerosene](https://github.com/ACDevkit/Kerosene) (ACDevkit):** clothing data, model names and key format, MIT.
- **[ViceHook](https://github.com/0x000NULL/vicehook) (Ethan Aldrich):** script hook and SDK, MIT.
- **KLVS and Z-ROX, and the [Modmee Character Editor](https://github.com/Modmee/modmee-character-editor):** body controls. **SixNG by holdmysocks:** their names.

## Licence

GPL-3.0-or-later ([LICENSE](LICENSE)). Third-party material keeps its own licence ([THIRD_PARTY.md](THIRD_PARTY.md)).

Not affiliated with Rockstar Games or Take-Two. No game files are included.
