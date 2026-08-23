# Sega-Game

A Sonic-style 2D side-scrolling platformer built with **C++** and **SFML**. The game features playable Sonic, Tails, and Knuckles, tile-based levels, enemies with projectiles, collectibles, audio, a menu/options system, and a leaderboard. Gameplay footage is included as `GamePlay Vedio.mp4`.

## Overview

The entire game lives in a single translation unit, `SegaGame.cpp` (~4k lines). Architecture is OOP-heavy:

- **Players** — abstract `Player` with subclasses `Sonic`, `Tails`, and `Knuckles`, created via `PlayerFactory` / character factories
- **Levels** — `Levels` / `CurrentLevel` with a char grid (walls, spikes, platforms, pits, breakables, crystals)
- **Enemies** — crawlers (`Motobug`, `CrabMeat`) and flyers (`BatBrain`, `BeeBot`, `EggStinger`) via `EnemyFactory`
- **Collectibles** — rings, lives, boosts, end-of-level markers via factories
- **Systems** — `HealthSystem`, `Menu`, `Scoreboard`, `GameTime`, and a top-level `Game` loop

Resolution defaults to **1200×900**. Assets are expected under a `Data/` directory (fonts, sprites, music, SFX).

## Features

- Three playable characters with distinct abilities:
  - **Sonic** — high max speed, temporary speed boost special, ball form when jumping or very fast
  - **Tails** — flight-oriented boost behavior
  - **Knuckles** — short punch window and temporary invincibility boost
- Multi-character follow: one controlled player; others trail using a position state buffer
- Gravity, acceleration/deceleration, jump, and tile collision (`w` walls, spikes, pits, etc.)
- Camera scroll via `cameraOffsetX`
- Enemies with HP, player collision (ball form can destroy some foes), and projectile types (`BeeBotProjectile`, `CrabMeatProjectile`)
- Collect rings, extra lives, speed boosts; complete levels via end markers
- Health with invincibility frames after damage
- Per-level time limit (~130s) and scoring
- Main menu: **Start Game**, **Options** (music/SFX toggles & volume), **Leaderboard**, **Exit**
- Level music tracks and SFX (jump, death, ring, hits, level complete)
- Gameplay demo video: `GamePlay Vedio.mp4`

## Tech stack

| Component | Technology |
|-----------|------------|
| Language | C++ |
| Graphics / window / audio | SFML (`Graphics`, `Audio`, `Window`) |
| Assets | PNG sprites, fonts (`NiseSegaSonic.ttf`), music/SFX under `Data/` |

## Project structure

```
Sega-Game/
├── SegaGame.cpp          # Full game source (classes + main)
└── GamePlay Vedio.mp4    # Gameplay demonstration video
```

**Important classes in `SegaGame.cpp`:** `Player`, `Sonic`/`Tails`/`Knuckles`, `HealthSystem`, `Animation`, `Menu`, `Scoreboard`, `GameTime`, `Levels`/`CurrentLevel`, collectible types, enemy hierarchy, `Game`, plus helpers `player_gravity`, `draw_player`, `display_level`.

## How to build / run

### Requirements

- C++17-capable compiler (MSVC, MinGW, or g++)
- SFML 2.x development libraries
- Asset folder `Data/` with sprites, fonts, and audio referenced in code (not always committed with the repo—ensure paths match loads such as `Data/sonic.png`, `Data/NiseSegaSonic.ttf`, etc.)

### Example (g++ / MinGW)

```bash
g++ -std=c++17 SegaGame.cpp -o SegaGame \
  -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio
./SegaGame
```

### Visual Studio

1. Create a C++ console/empty project.
2. Add `SegaGame.cpp`.
3. Configure SFML include/lib paths and link `sfml-graphics`, `sfml-window`, `sfml-system`, `sfml-audio`.
4. Place `Data/` next to the working directory / executable.
5. Build and run.

## Usage

1. Launch the game → main menu appears.
2. Use arrow keys / menu navigation to select **START GAME**, **OPTIONS**, **LEADERBOARD**, or **EXIT GAME**.
3. In-game: move/jump with keyboard controls wired in `Player::update` (direction and jump); use the character special ability when bound in the update loop.
4. Collect rings and boosts; avoid spikes/enemies or destroy them in ball form where supported.
5. Finish the level before the timer expires; scores can feed the leaderboard flow.

Watch `GamePlay Vedio.mp4` for expected gameplay feel and UI.

## How to extend / modify

- **New enemy** — subclass `Enemy` / `Crawler` / `Flyer`, register in `GameEnemyFactory`.
- **New collectible** — subclass `Collectibles`, extend `GameCollectiblesFactory`.
- **New level tiles** — extend the char grid semantics in `CurrentLevel` and drawing in `display_level`.
- **Balance** — tweak gravity, speeds, `levelTimeLimit`, enemy HP, and boost durations on the character classes.
- **Assets** — replace files under `Data/` while keeping load paths consistent.

## Author

**rohaan2802** — [https://github.com/rohaan2802](https://github.com/rohaan2802)
