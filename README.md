# Sega-Game

Sonic-style **2D side-scroller** in **C++ / SFML**: playable **Sonic, Tails, Knuckles**, tile levels, enemies with projectiles, rings/lives/boosts, audio, menu/options, leaderboard. Gameplay capture: `GamePlay Vedio.mp4`.

**Source:** single translation unit `SegaGame.cpp` (~4k lines) · [rohaan2802](https://github.com/rohaan2802)

---

## Table of contents

1. [Architecture](#architecture)
2. [Characters](#characters)
3. [World and tiles](#world-and-tiles)
4. [Enemies and combat](#enemies-and-combat)
5. [Systems](#systems)
6. [Build](#build)
7. [Play](#play)
8. [Assets](#assets)

---

## Architecture

OOP factories + a top-level `Game` loop. Resolution **1200×900**. Assets under `Data/` (PNG, `NiseSegaSonic.ttf`, music/SFX).

| Layer | Types |
|-------|--------|
| Players | Abstract `Player` → `Sonic`, `Tails`, `Knuckles` via `PlayerFactory` / character factories |
| Levels | `Levels` / `CurrentLevel` char grid |
| Enemies | `Crawler` / `Flyer` via `EnemyFactory` / `GameEnemyFactory` |
| Collectibles | Factories for rings, lives, boosts, end markers |
| UI / meta | `Menu`, `Scoreboard`, `GameTime`, `HealthSystem`, `Animation` |
| Helpers | `player_gravity`, `draw_player`, `display_level`, `cameraOffsetX` |

---

## Characters

| Character | Distinguishing behavior |
|-----------|-------------------------|
| **Sonic** | High max speed, temporary **speed boost** special, **ball form** when jumping or very fast |
| **Tails** | Flight-oriented boost |
| **Knuckles** | Short **punch** window, temporary **invincibility** boost |

**Followers:** one character is controlled; others trail using a **position state buffer**. Ball form can destroy some enemies on contact.

---

## World and tiles

Char grid semantics (extend in `CurrentLevel` + `display_level`):

- Walls, spikes, platforms, pits, breakables, crystals  
- Typical wall marker **`w`** in collision  
- Gravity, accel/decel, jump, tile collision  
- Camera scroll: `cameraOffsetX`  
- Per-level timer ~**130 s**

---

## Enemies and combat

| Kind | Examples |
|------|----------|
| Crawlers | `Motobug`, `CrabMeat` (+ `CrabMeatProjectile`) |
| Flyers | `BatBrain`, `BeeBot`, `EggStinger` (+ `BeeBotProjectile`) |

HP, player collision, projectiles. Invincibility frames after damage (`HealthSystem`).

Collect: rings, extra lives, speed boosts; finish via **end-of-level markers**.

---

## Systems

**Menu:** Start Game · Options (music/SFX toggles & volume) · Leaderboard · Exit  

**Audio:** per-level music; SFX jump, death, ring, hits, level complete.

**Scoring:** time + rings/combat feed `Scoreboard`.

---

## Build

C++17 + **SFML 2.x** (`graphics`, `window`, `system`, `audio`).

```bash
g++ -std=c++17 SegaGame.cpp -o SegaGame \
  -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio
./SegaGame
```

Visual Studio: add `SegaGame.cpp`, SFML include/lib, working directory next to `Data/`.

---

## Play

1. Menu → Start / Options / Leaderboard / Exit (arrows + confirm as wired in `Menu`).  
2. Move/jump in `Player::update`; special ability on the bound key.  
3. Rings, avoid spikes; ball-form some enemies.  
4. Finish before the timer. Watch `GamePlay Vedio.mp4` for intended feel.

---

## Assets

Loads such as `Data/sonic.png`, `Data/NiseSegaSonic.ttf` — keep filenames. `Data/` is not always in git.

**Extend:** new enemy subclass + factory; new collectible; new tile chars; tune gravity/speeds/`levelTimeLimit`/HP.

---

## Author

**rohaan2802** · [https://github.com/rohaan2802](https://github.com/rohaan2802)
