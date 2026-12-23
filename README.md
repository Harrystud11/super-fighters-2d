# SUPER FIGHTERS 2D

An original 2D platform fighter for the **Nintendo DS** (DS Lite + R4 flashcard), written in C
with [devkitARM / libnds](https://devkitpro.org/). Everything in it is original: fighters, names,
art, music and sound are made for this game, drawn and generated in code. No Nintendo assets or
names are used.

- **4 fighters**: KAI (all-rounder), ZIP (speedster), RAZE (powerhouse), NOVA (zoner)
- **4 stages**: SKY TEMPLE, FLAT CORE, TWIN LIFTS, MAGMA PIT
- **1P vs CPU**, difficulty **1-10**, **1-5 stocks**
- Damage % rises with every hit and launches scale with it; knock your rival past the screen edge
  (blast zone) to take a stock. Last fighter with a stock wins.
- Buttons **and** touch screen. 60 fps, chiptune music + sound effects, pixel art in code.

## Download

**[Download superfighters2d.nds (v1.0)](https://github.com/Harrystud11/super-fighters-2d/releases/download/v1.0/superfighters2d.nds)**
- Release page: <https://github.com/Harrystud11/super-fighters-2d/releases/tag/v1.0>
- Size: about 460 KB. Built by GitHub Actions from this repository on every push.

### Put it on your DS Lite (R4)

1. Download `superfighters2d.nds`.
2. Copy it to the **root of the microSD card** inside your R4 (or to a games folder such as `/games/`).
3. Put the card into the R4, start the DS and press **A** on `superfighters2d.nds` in the R4 menu.

No extra files, no patching, no firmware changes. It runs on any DS / DS Lite / DSi / 3DS that can
start the R4 kernel.

## Controls

| Button | Action |
| --- | --- |
| D-pad | Move. Hold LEFT/RIGHT + A for a strong side attack, UP + A for an up attack. |
| A | Normal attack. |
| B | Character special move. |
| L / R | Jump. Press again in the air for a double jump (also your recovery). |
| X | Hold to shield. X + LEFT/RIGHT on the ground = dodge roll. |
| DOWN + L/R | Drop through a floating platform. |
| START | Pause / resume (pause menu: resume, restart match, quit to title). |
| Touch | On-screen buttons (move pad, A, B, jump, dodge) and status on the bottom screen. |

The game is fully playable with buttons only. The touch screen shows the same HUD as the top
screen plus buttons for the touch player, and it is not needed for normal play.

## How a match works

- Every hit adds damage % to the victim. Higher % means the next hit launches farther.
- Leave the screen through the left, right, top or bottom blast zone while launched and you lose
  a stock, then respawn above the stage with a moment of invulnerability.
- Launch resistance = character weight. Lighter fighters fly farther.
- You get a double jump and a special; both help you recover. Some specials also move you forward.
- Shield blocks attacks. A dodge roll makes you briefly invulnerable and moves you sideways.
- 1-5 stocks each (chosen before the fight). Lose all your stocks and the other fighter wins.
- After the match: **A** rematch, **X** change fighters, **B** main menu.

## Fighters

| Fighter | Role | Special | Style |
| --- | --- | --- | --- |
| **KAI** | All-rounder | **COMET DASH** - fast horizontal dash strike | Balanced speed, power and weight. Good first pick. |
| **ZIP** | Speedster | **CYCLONE SPIN** - spinning multi-hit that lifts in the air | Fastest runner and smallest, but flies far when hit. |
| **RAZE** | Powerhouse | **QUAKE SLAM** - leap up, slam down, shockwave on landing | Slow and heavy, big damage and knockback. |
| **NOVA** | Zoner | **STAR BEAM** - fires a long-range energy bolt | Floaty and light, controls space from far away. |

Speed / Power / Weight bars (1-10) are shown on the fighter select screen.

## Stages

| Stage | Layout | Notes |
| --- | --- | --- |
| **SKY TEMPLE** | Battlefield: one main platform + 3 floating platforms | Calm sunset shrine. Fair fight for any fighter. |
| **FLAT CORE** | One flat platform, no floating platforms | Simple stage, clean recoveries. |
| **TWIN LIFTS** | Main platform + 2 moving lifts + 1 top platform | The lifts travel on their own. Time your jumps. |
| **MAGMA PIT** | Main platform + 2 floating platforms, 2 fire vents | Fire geysers blast flame on the glowing spots. Stay off them (they hurt both fighters). |

## CPU difficulty (1-10)

Pick the level with LEFT / RIGHT on the difficulty screen. The bottom screen shows the six
skills the level changes.

| Level | Name | Level | Name |
| --- | --- | --- | --- |
| 1 | ROOKIE | 6 | SKILLED |
| 2 | BEGINNER | 7 | TOUGH |
| 3 | NOVICE | 8 | EXPERT |
| 4 | AMATEUR | 9 | ELITE |
| 5 | REGULAR | 10 | MASTER |

What changes with the level:

- **Reaction** - how often the CPU re-plans (frames between decisions: 26 at level 1 down to 5 at level 10).
- **Attack rate** - chance per decision to throw an attack (22% to 100%).
- **Dodging** - chance to shield or dodge roll when you attack at it (4% to 86%).
- **Recovery** - chance to jump / use its special to get back to the stage when launched off (18% to 100%).
- **DI** - chance to reduce knockback (0% to 96%).
- **Footwork** - how reliably it runs to the right position (55% to 100%).

How the CPU fights:

- It chases and attacks with a normal hit at close range, an up attack when you are above,
  a strong side attack when you are at mid range or near the edge, and its special at its own range
  (NOVA keeps a distance and fires STAR BEAM; RAZE only uses QUAKE SLAM where there is room).
- It turns to face you before it attacks, hops when you are more than a platform above it, and
  edge-guards from the stage instead of walking off.
- It avoids the fire vents on MAGMA PIT and moves around on moving lifts.
- When launched off stage it double jumps and uses its special to recover, and it steers away from
  the blast zones (DI).

## Build from source

Needs devkitPro with devkitARM (libnds) and `python3`.

```sh
export DEVKITPRO=/opt/devkitpro
export DEVKITARM=$DEVKITPRO/devkitARM
make            # produces superfighters2d.nds
make clean
```

The chiptune music and sound effects are generated from `tools/gen_audio.py` and the icon from
`tools/gen_icon.py`; the build runs them automatically when `source/music_data.c`,
`source/sfx_data.c` or `icon.bmp` are missing (`make audio` forces an audio regeneration).

The GitHub Actions workflow in `.github/workflows/build.yml` builds the ROM on every push and
attaches `superfighters2d.nds` to the `v1.0` release.

## Source layout

| File | Contents |
| --- | --- |
| `source/main.c` | State machine (title, fighter select, stage select, difficulty, match, results), input, touch, main loop |
| `source/match.c` | Attack tables, AI tuning tables, hit application, attacks and special moves, match init/update |
| `source/match_move.c` | Jumping, shield, dodge roll, hit boxes and the fighter simulation (movement, gravity, landing) |
| `source/match_hit.c` | Hit checks, projectiles, fire vents and blast-zone knockouts |
| `source/match_ai.c` | CPU opponent AI (recovery, approach, attack choice, dodging, DI) and player input |
| `source/match_draw.c` | Drawing fighters, projectiles and hit effects |
| `source/match_internal.h` | Shared declarations between the match modules |
| `source/chars.c` / `chars.h` | Fighter definitions (stats, colours, bios) and pixel-art sprite drawing |
| `source/stages.c` | Stage definitions, dynamic platforms, stage backgrounds |
| `source/draw_menu.c` | Title, fighter select, stage select and difficulty screens |
| `source/draw_hud.c` | Match HUD, touch controls, pause screen, results screen |
| `source/gfx.c` / `gfx.h` | Fast pixel primitives (rects, circles, gradients, text) |
| `source/font.c` | 5x7 pixel font |
| `source/audio.c` / `audio.h` | Music and SFX playback (sound on the ARM7) |
| `tools/gen_audio.py` | Generates the chiptune tracks and sound effects |
| `tools/gen_icon.py` | Generates `icon.bmp` |

## Notes

- The ROM is built for the ARM9 with the standard libnds ARM9/ARM7 split (sound runs on the ARM7).
- All visuals are drawn at 256x192, 60 fps (one full update + draw per frame).
- Tested in melonDS: title, all four fighter cards, all four stages, difficulty 1-10 and stocks
  1-5, matches on each stage, hit/KO/self-destruct stock loss, respawn, pause (resume, restart,
  quit), results (rematch, menu, change fighters), CPU KOs, fire vent hazard, NOVA projectiles and
  moving lifts.

## License

Homebrew, provided as-is for personal use on your own console. All code, art, music and names in
this repository were created for this project.
