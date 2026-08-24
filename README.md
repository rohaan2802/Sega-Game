# Sega-Game

Sonic-style **2D side-scroller** in a single C++ translation unit (`SegaGame.cpp`, ~4 000 lines). Graphics, window, and audio come from **SFML** (`<SFML/Graphics.hpp>`, `<SFML/Audio.hpp>`, `<SFML/Window.hpp>`). Window title is `"Sonic the Hedgehog-OOP"`, size **`screen_x = 1200`**, **`screen_y = 900`**, `Style::Close`, VSync on, **60 FPS** cap. A gameplay capture is committed as `GamePlay Vedio.mp4` (filename spelling as on GitHub).

**Course / author:** OOP game project · Mohammad Rohaan · roll **22I-2327**  
**Sources:** `SegaGame.cpp`, `GamePlay Vedio.mp4`  
[https://github.com/rohaan2802](https://github.com/rohaan2802)

---

## Table of contents

1. [What it is](#what-it-is)
2. [Architecture](#architecture)
3. [File-by-file](#file-by-file)
4. [Game loop](#game-loop)
5. [Players and factories](#players-and-factories)
6. [Tiles, levels, collectibles](#tiles-levels-collectibles)
7. [Enemies](#enemies)
8. [Menu, score, audio](#menu-score-audio)
9. [I/O](#io)
10. [Build and run](#build-and-run)
11. [Known limitations](#known-limitations)
12. [Author](#author)

---

## What it is

`main` constructs `Game game` and calls `game.run()`. The first time, `playIntro()` tries 122 frames under `introScreen/frame (n).png` plus `introMusic.ogg`, 50 ms per frame, scaled to 1200×900. Then menu music plays. The player can **Start**, open **Options**, view **Leaderboard**, or **Exit**. In-level you control one of **Sonic / Tails / Knuckles**; the other two trail via a **20-slot `PlayerState` ring buffer**. Collect rings (`'r'`), extra HP (`'l'`), boosts (`'u'`), reach end marker `'z'` **after all rings**, within `GameTime` (per-level limits 120 / 170 / 210 / 300 s). Shared `HealthSystem` starts at **3 / 3** with **1.0 s** invincibility after `takeDamage()`.

---

## Architecture

OOP factories plus free helpers at the bottom of the file. Global `sf::RenderWindow* g_window_ptr`. Tile size used in physics is **64 px**.

| Layer | Types |
|-------|--------|
| Meta | `PlayerState`, `HealthSystem`, `Animation`, `GameTime`, `Menu`, `Scoreboard` |
| Players | Abstract `Player` → `Sonic`, `Tails`, `Knuckles`; `PlayerFactory` → `SonicFactory`, `TailsFactory`, `KnucklesFactory` |
| World | Abstract `Levels`; `CurrentLevel` (`char** lvl`, height × width) |
| Items | `Collectibles` → `Ring`, `Life`, `Boost`, `EndLevel`; `GameCollectiblesFactory` |
| Enemies | `Enemy` → `Crawler` / `Flyer` → `Motobug`, `CrabMeat`, `BatBrain`, `BeeBot`, `EggStinger`; projectiles `BeeBotProjectile`, `CrabMeatProjectile`; `GameEnemyFactory` |
| Loop | `Game` (`run`, `loadLevel`, camera, audio, followers) |
| Helpers | `player_gravity`, `draw_player`, `display_level`, `getTileAt` |

`Player` **aggregates** `Levels* currentLevel`, `HealthSystem* sharedHealth`, and `Game* gameInstance`.

---

## File-by-file

| Path | Role |
|------|------|
| `SegaGame.cpp` | All classes, `main`, helpers |
| `GamePlay Vedio.mp4` | Recorded playthrough |
| `.gitattributes` | Git attributes |

Runtime assets live under **`Data/`** (PNG, OGG, WAV, `NiseSegaSonic.ttf`) and **`level1.txt` … `level4.txt`** in the working directory. Those files are **not** in `TREE.txt`; missing loads print `cout` errors and may leave blank sprites.

---

## Game loop

`Game::run()`:

1. Optional intro; `menuMusic.play()`.
2. `pollEvent`: Close; **Escape** closes unless leaderboard (then back to menu) or options (skipped); **Z** cycles `controlledIdx % 3`; **A** `useSpecialAbility()`; **P** toggles `isPaused`.
3. If `showMenu`, `menu.handleInput` + Enter/click: index 0 start, 1 options (handled inside `Menu`), 2 leaderboard, 3 exit.
4. Else: `updateHealth`, `gameTime.update(dt)`, time-up → menu and reset HP; `updateCamera`; assign `currentLevel` to all three players.
5. Draw: repeating background (`cameraOffsetX * 0.5f` parallax), `display_level` (camera-aware), collectibles, players (drawn at `x - cameraOffsetX`), HUD HP / `Time:` / `SCORE:`.
6. Leader `Player::update()` only for `controlledIdx`; followers copy delayed `stateBuffer` with delays `(f+1)*8` frames and `spaceOffset (f+1)*20`.
7. Collect AABB vs `cell_size`; rings `addScore(10)`; `'z'` needs `allRingsCollected()` then `addScore(600)` and `loadLevel(n+1)` or menu after level 4.

`updateCamera` centers the leader, clamped to `[0, levelWidthPx - 1200]`.

---

## Players and factories

Base defaults: `gravity = 1.0f`, `jumpStrength = -24.0f`, `maxSpeed = 7.0f`, `terminalVelocity = 20.0f`, size **80×80**, `acceleration = 0.2f`, `deceleration = 0.4f`, `baseSpeed = 4.0f`. `Player::update`: Left/Right accelerate; Space jump on ground (`playJumpSound`); `checkBallForm`; gravity; **X then Y** tile tests via `getTileAt`. Solid for walls: `'w'` and `'b'`. Platforms `'p'` only when falling onto them. Spikes `'s'` on land → `takeDamage()`. Pit `'x'` under the feet → `startScoreInput()`. Ground clamp `y >= 13 * 64 - height`. Left clamp `x >= 0`; right clamp to level width.

`setPlayerPhysicsForLevel`:

| Level | Accel | Decel | Gravity | Sonic / Tails / Knuckles maxSpeed | Jump |
|-------|-------|-------|---------|-------------------------------------|------|
| 1 | 0.2 | 0.4 | 1.0 | 18 / 10 / 12 | −24 |
| 2 | 0.35 | 0.18 | 1.0 | 18 / 10 / 12 | −24 |
| 3 | 0.12 | 0.25 | 0.45 | 10 / 6 / 7 | −16 |
| 4 | 0.2 | 0.4 | 1.0 | 18 / 10 / 12 | −24 |

| Character | Assets | Special | Ball form | Boost (`applyBoost`) |
|-----------|--------|---------|-----------|----------------------|
| **Sonic** | `Data/sonic.png`, `sonic_ball.png`, `sonic_run.png` (6 frames 40×40 @ 0.1 s) | 2 s `maxSpeed = originalSpeed * 2` | Off-ground **or** `\|vx\| > 16` | +4 maxSpeed for 15 s |
| **Tails** | `tails.png`, `tails_ball.png`, `tails_runs.png` (10 frames) | Hold **A**: `velocityY = -8`, `maxFlightTime = 7` s | Off-ground | +4 s flight for 15 s |
| **Knuckles** | `knuckles.png`, `knuckles_ball.png`, `knuckles_run.png` (12 frames @ 0.2 s) | 0.2 s punch window (`abilityActive`) | Off-ground | `invincible` 15 s; `takeDamage` skipped |

**A is overloaded:** `Game::run` fires `useSpecialAbility` on KeyPressed A; Tails also treats **held** A as flight in `Tails::update`. Run anim flips with `lastDirection`. Ball form colliding with an enemy calls `takeDamage(1)` on the enemy instead of hurting the player (`Enemy::checkCollisionWithPlayer`).

Spawn: Sonic `(100,100)`, Tails `(140,100)`, Knuckles `(180,100)`.

---

## Tiles, levels, collectibles

`CurrentLevel::loadFromFile("level" + n + ".txt")` maps characters:

| Char | Meaning |
|------|---------|
| `e` | Empty (`'\0'` in grid) |
| `w` | Wall |
| `s` | Spike |
| `p` | Platform |
| `b` | Breakable (Knuckles punch + `breakBlockAt`) |
| `c` / `i` | Crystal / inverted crystal (drawn, kept in grid) |
| `x` | Pit (not drawn in `display_level`) |
| `r` `l` `u` `z` | Ring (10 pts type `'r'`), life `'l'`, boost `'u'`, end `'z'` — sprites only, grid cleared |
| `M` `B` `T` `C` `S` | Motobug, BatBrain, BeeBot, CrabMeat, EggStinger — spawned, grid cleared |

Grid sizes in `loadLevel`: L1 **200×14**, L2 **250×14**, L3 **300×14**, L4 **20×14**, `cell_size = 64`. Caps: **128** collectibles, **32** enemies. Motobug Y is snapped down onto the first `'w'` below.

`getTileAt` out of bounds returns **`'s'`** (spike), not empty — comment in code says “default to empty” but the value is `'s'`.

Free function `player_gravity` tests only `'w'` under the hitbox; **`Player::update` does not call it** (legacy helper). `CurrentLevel::display` draws tiles **without** camera offset; the live camera path is `display_level(...)`.

---

## Enemies

| Type | Base | HP (ctor) | Behavior (as coded) |
|------|------|-----------|---------------------|
| `Motobug` | Crawler | 2 | Patrol 250 px / follow within 800; speed 150; `motobug_anim.png` |
| `CrabMeat` | Crawler | 4 | Patrol ±160; shoot every **3 s** if in range 800; 4 projectiles |
| `BatBrain` | Flyer | 3 | Horizontal follow, detection 400, min 100 / max 300; bounce 0.8 s |
| `BeeBot` | Flyer | 5 | Patrol ±192, speed 120; shoot every **5 s**; 8 projectiles; uses `bat_anim.png` |
| `EggStinger` | Flyer | 15 | State machine, moveSpeed 200, attackInterval 10 s, maxY 800 |

Obstacle tiles for enemies: `'w'`, `'b'`, `'p'`, `'s'`. Hit SFX: `Data/motobug_hit.wav`, `batbrain_hit.wav`, `beebot_hit.wav`, `eggstinger_hit.wav`. `crabMeatHitSoundBuffer` is **declared and assigned to a `Sound`** but **no `loadFromFile`** appears next to the other hit buffers.

---

## Menu, score, audio

**Menu** (`MAX_MENU_ITEMS = 4`): `START GAME`, `OPTIONS`, `LEADERBOARD`, `EXIT GAME`. Font `Data/NiseSegaSonic.ttf` (fallback `arial.ttf`). Background `Data/menu_background1.png`. Up/Down, Enter, Escape, mouse hover (200×30 box). Options: Music ON/OFF, volume ±10 (`+`/`=` and `-`/`Dash`), Sound ON/OFF, sound volume. **Enter on Leaderboard inside `Menu::handleInput` is a TODO** (`// TODO: Implement leaderboard display`); `Game::run` still opens `showLeaderboard` when index is 2.

**Scoreboard:** `Highscores.txt`, max **10** rows (name 31 chars, score, level), bubble sort descending, top 3 yellow. `isHighScore` if count < 10 or score beats last. After death, `startScoreInput(totalScore, currentLevelNumber)`; Enter saves; **`window.close()`** after name entry.

**Music:** `Data/menu_music.ogg`, `level1_music.ogg` … `level4_music.ogg`, all `setLoop(true)`. **SFX:** `jump.wav`, `death.ogg`, `ring.wav`, `life.wav`, `boost.wav`, `level_complete.wav`, volumes 70.

HUD: `HealthSystem` `"HP: c/m"` at (20,20); timer at (20,50); score at (20,80).

---

## I/O

| File | Use |
|------|-----|
| `levelN.txt` | ASCII level |
| `Highscores.txt` | `name score level` lines (`ifstream` / `ofstream`) |
| `Data/*` | Textures, font, music, WAV/OGG |
| `introScreen/frame (i).png` | Intro only |
| stdout | Debug (`Ring collected`, enemy create, Game Over, …) |

No network. Name input via `Event::TextEntered` (ASCII `< 128`).

---

## Build and run

C++17 + SFML 2.x (graphics, window, system, audio):

```bash
g++ -std=c++17 SegaGame.cpp -o SegaGame \
  -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio
./SegaGame
```

Working directory must contain `Data/`, `level1.txt`–`level4.txt`, and optionally intro frames. Visual Studio: add `SegaGame.cpp`, SFML include/lib, copy DLLs, set working directory. Watch `GamePlay Vedio.mp4` for intended feel.

**In-game keys:** Left/Right move, Space jump, **Z** switch character, **A** special (and Tails fly), **P** pause, Escape quit/back.

### Level textures and music (constructor + `loadLevel`)

`Game()` loads `Data/background1.png` … `background4.png`, per-level wall/platform/breakable (`level1_wall.png`, `level1_platform.png`, `level1_breakable.png`, and the same pattern for 2–4), plus shared `brick1.png` / `spike.png` / `brick2.png` / `pit.png` / `brick3.png`, `ring.png`, `life.png`, `boost.png`, `crystal.png`, `inverted_crystal.png`, `end.png`, enemy stills (`bat_brain.png`, `bee_bot.png`, `motobug.png`, `crab_meat.png`, `egg_stinger.png`), and `projectileL.png` / `projectileR.png` (projectile textures load **after** `loadLevel(1)` in the constructor — first level may miss projectile art until those loads finish). Tile `TextureRect`s are **64×64** except crystals **94×64**.

`playLevelMusic(n)` stops all five `Music` objects then plays the matching OGG. `playMenuMusic` stops levels and plays `menu_music.ogg`. Jump/death helpers: `playJumpSound` / `playDeathSound` (used from `Player::update` / `takeDamage`).

Follower buffer: `FOLLOW_DELAY = 20`, `stateBuffer[20]`. Uncontrolled characters are **not** run through `Player::update`; they only receive delayed `setPosition` / velocities.

---

## Known limitations

| Item | Detail |
|------|--------|
| `Data/` not in git TREE | Executable needs a local asset pack |
| Leaderboard TODO in `Menu` | Game-level index 2 still works |
| `getTileAt` OOB → `'s'` | Out-of-map treated as spike |
| `player_gravity` unused by `Player::update` | Duplicate physics |
| Tails **A** vs ability key | Same key |
| Score save closes the window | Must relaunch |
| Level 4 width 20 | Short boss-sized map |
| `hasBoost = true` when **drawing** `'u'` | Flag set even before collection |
| `strcpy_s` | MSVC-oriented Scoreboard |
| Intro 122 frames | Heavy if those PNGs exist |

---

## Author

**Mohammad Rohaan** · roll **22I-2327** · [rohaan2802](https://github.com/rohaan2802)
