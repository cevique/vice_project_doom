# VICE: Project Doom (C++ / SFML)

> **A 2D side-scrolling action-platformer inspired by *Vice: Project Doom*, built purely in C++ as a Semester 1 University Programming Fundamentals Project — strictly without `structs`, user-defined `classes`, STL containers, or `std::string`.**

---

<div align="center">

<a href="https://git.io/typing-svg"><img src="https://readme-typing-svg.demolab.com?font=Courier+New&weight=900&pause=1000&color=D4AF37&center=true&vCenter=true&width=435&lines=VICE+Project+Doom;SFML+and+Cpp;BATTLER+PARRI+HASSU;Programming+Fundamentals" alt="Typing SVG" /></a>

</div>

## Table of Contents

- [Overview](#overview)
- [Engineering Constraints & Tech Stack](#engineering-constraints--tech-stack)
- [Key Features](#key-features)
- [Levels & Stages (5 Levels · 23 Stages)](#levels--stages-5-levels--23-stages)
- [Enemy Roster (12 Enemy Types · 82 Placed + Dynamic Waves)](#enemy-roster-12-enemy-types--82-placed--dynamic-waves)
- [Controls](#controls)
- [Power-Ups & Arsenal](#power-ups--arsenal)
- [Cheat Codes & Helper Ally](#cheat-codes--helper-ally)
- [Project Structure](#project-structure)
- [Build & Run](#build--run)
- [Contributors](#contributors)

---

## Overview

**VICE: Project Doom** is a multi-level 2D action-platformer developed in **C++** using **SFML** (`Graphics`, `Window`, `Audio`) for rendering, input polling, and background music. Running at a fixed `60` steps/sec on an `1152x896` window (`14x18` tile grid at `64x64` px per tile) with a 4-column arcade HUD, the game takes the player across urban construction rooftops, industrial docks, subterranean caverns, dense jungles, a training arena, and a hazard-filled bio-tech laboratory.

What makes this project unique is **how it was built**: under strict Semester 1 Programming Fundamentals constraints, the entire `10,000+` line game engine in [`main.cpp`](main.cpp) operates without any OOP (`struct`/`class`) abstractions or Standard Template Library data structures — relying instead on raw pointers, multi-dimensional dynamic arrays, parallel-array entity management, and null-terminated C-style strings.

---

## Engineering Constraints & Tech Stack

This project intentionally restricts itself to foundational C++ concepts taught up through **Pointers & Dynamic Memory Allocation**:

- **Language:** Pure C++ (with **SFML** for windowing, sprites/textures, fonts, keyboard polling, and audio)
- **Headers Used:** `<iostream>`, `<fstream>`, `<cmath>`, `<cstdlib>`, `<ctime>`, `<SFML/Graphics.hpp>`, `<SFML/Audio.hpp>`, `<SFML/Window.hpp>`
- **No `structs` or User-Defined `classes`:** All game entities (players, enemies, projectiles, falling tiles, helper ally, HUD state) are modeled using **parallel arrays** and **pointer tables**
- **No STL Containers:** No `std::vector`, `std::list`, `std::map`, or `<algorithm>` — only fixed-size arrays and manually resized/managed dynamic memory (`new`, `new[]`, `delete`, `delete[]`)
- **No C++ `std::string`:** Strictly **C-style null-terminated `char[]` strings** with custom helpers (`copyCString`, `sanitizePlayerName`, `cheatCodeEquals`, `hudAppendStr`, `hudAppendInt`)
- **Dynamic Memory & Multi-Level Pointers:**
  - `char** lvl` dynamically allocated `14x18` tile map grid
  - `int**`, `float**`, `bool**`, `Sprite**`, `Text**` pointer arrays for runtime-spawned Phase 2 enemies and projectiles
  - Heap-allocated **AI Helper Ally** (`float*`, `int*`, `bool*`, `Sprite*`) spawned and freed on demand

---

## Key Features

- **Responsive Player Movement & Physics:**
  - Smooth horizontal running, gravity, variable-platform collision, and pit/void fall handling
  - **Jumping & Mid-Air Double Jump** (powered by rechargeable Double Jump energy)
  - **Crouching & Crouch-Walking** with dynamically adjusted hitboxes
  - **Ladder Climbing** (`L` tiles) with top-ledge stepping and mid-climb combat
  - **Swinging Vine Physics** (`V` tiles) with horizontal momentum, climb-up/down, and jump-detach
  - **One-Way Platforms** (chains, shipping containers, tree stumps), **Crumbling Falling Blocks** (`B`), **Destructible Cavern Walls** (`D`), and **Regrowing Breakable Vines** (`X`)
- **Sprite Animations:**
  - Player idle, 4-frame run, jump, crouch, 4-frame crouch-walk, and hurt/knockback frames with invulnerability flicker
  - Context-sensitive 4-frame sword slash and throw animations (standing, crouching, jumping)
  - Ladder climb (3-frame), ladder attack (4-frame), ladder shoot (2-frame), and ladder throw (4-frame) animations
  - Animated scrolling waterfalls and multi-frame enemy state animations
- **Save / Load & Persistent Leaderboard:**
  - Full mid-run **Save State (`S`)** and **Quick Load (`L`)** serialized to `Data/savestate.txt`
  - Top-score **Leaderboard** persisted to `Data/leaderboard.txt` with custom player callsign entry
- **Interactive Pause Menu & Debug Tools:**
  - In-game Pause Menu (`P`) with Save/Load integration and an interactive Cheat Code terminal
  - Live **Hitbox Visualizer (`H`)** rendering color-coded debug hitboxes for the player, sword arc, projectiles, and enemies

---

## Levels & Stages (5 Levels · 23 Stages)

| Menu Option | Level | Stages (Screens) | Environment & Mechanics |
| :---: | :--- | :---: | :--- |
| `[1]` | **Level 1 — Construction Site** | **6** | Night-city girders, crumbling breakable blocks, ladders, and early platforming |
| `[2]` | **Level 2 — Ricardo Port** | **5** | Steel harbor platforms, one-way shipping containers & hanging chains, ranged ambushes |
| `[3]` | **Level 3 — Cavern & Jungle** | **6** | **Part 1 (Stages 1–3):** Rock caverns, animated waterfalls, destructible rock walls<br>**Part 2 (Stages 4–6):** Jungle riverbanks, underwater tiles, swinging & regrowing vines |
| `[4]` | **Level 0 — Training (Phase 2)** | **2** | Practice arena with enemy-clear progression gates introducing Phase 2 enemies |
| `[5]` | **Level X — Bio-Tech Lab (Phase 2)** | **4** | Feeder pipes, animated waterfalls, directional water currents, conveyor belts, alternating electric barriers, and endless dynamic wave spawning |

---

## Enemy Roster (12 Enemy Types · 82 Placed + Dynamic Waves)

The game features **12 distinct enemy types** across two phases, totaling **82 pre-placed enemy instances** across Levels 1–3 and Level 0, plus **escalating dynamic wave spawns** (up to `24` active dynamic enemies at once) in **Level X**:

### Phase 1 Enemies (7 Types · 77 Placed Instances)

| # | Enemy Type | Placed Count | Behavior & Abilities |
| :-: | :--- | :---: | :--- |
| 1 | **Crawler** | `4` | Ground patroller pacing between patrol bounds; `60%` chance to drop Magnum Ammo on defeat |
| 2 | **Jumper (Jiangshi)** | `10` | Alternates between crouching and leaping toward the player |
| 3 | **Insect (Bird)** | `13` | Swooping aerial enemy following oscillating dive-and-rise trajectories |
| 4 | **Green Shooter** | `4` | Faces the player and fires horizontal energy bolts on a timed interval |
| 5 | **Leopard** | `20` | High-speed sprinter (`320` px/s) capable of leaping across platform gaps |
| 6 | **Tribal Warrior** | `16` | Patrols slowly (`60` px/s) and switches to a fast chase (`280` px/s) inside detection range |
| 7 | **Fish** | `10` | Emerges from water chasms, hovers at peak height, and bursts falling snow projectiles |

### Phase 2 Enemies (5 Types · 5 Placed in Level 0 + Dynamic Waves in Level X)

| # | Enemy Type | Level 0 Placed | Level X Spawning | Behavior & Abilities |
| :-: | :--- | :---: | :---: | :--- |
| 8 | **Brute** (`BR`) | `2` | Dynamic Waves | Heavy ranged trooper (`1.6s` fire interval) |
| 9 | **Jack** (`JA`) | `1` | Dynamic Waves | Tactical ranged adversary (`2.4s` fire interval) |
| 10 | **Orb** (`OB`) | `0` | Dynamic Waves | Tall (`64x128`), `3 HP` floating orb unit with 4-frame animation firing orb projectiles |
| 11 | **Rat** (`SR`) | `1` | Dynamic Waves | Fast sewer/lab enemy (`1.8s` fire interval) |
| 12 | **Leaper** (`PL`) | `1` | Dynamic Waves | Agile jumping lab enemy (`2.0s` fire interval) |

> **Per-Level Placed Breakdown:** Level 1 (`15`) · Level 2 (`22`) · Level 3 (`40`) · Level 0 (`5`) = **82 pre-placed enemies** (+ continuous dynamic spawns in Level X).

---

## Controls

| Key(s) | Action |
| :--- | :--- |
| `A` / `D` or `Left` / `Right` | Move left / right (or swing on vines) |
| `W` / `Up` / `Space` | Jump, Mid-Air Double Jump, or climb up ladders/vines |
| `Down` / `C` / `Left Shift` | Crouch / Crouch-walk / Climb down ladders/vines |
| `G` | Attack (Sword slash, fire Blue Shotgun, or throw Grenade) |
| `T` | Cycle weapon (`Sword` → `Magnum` → `Grenade`) |
| `P` | Toggle Pause Menu |
| `S` | Save current game state (`Data/savestate.txt`) |
| `L` | Quick-load saved game state |
| `R` | Respawn after losing all HP |
| `H` | Toggle debug hitbox overlay |
| `Esc` | Close Pause Menu / Exit game |

---

## Power-Ups & Arsenal

### Weapons
1. **Sword:** Fast melee slash with standing, crouching, jumping, and ladder-attack animations; breaks destructible rock walls and vines.
2. **Magnum (Blue Shotgun):** High-velocity energy shot (`20` starting ammo).
3. **Grenade:** Arcing explosive projectile affected by gravity (`3` starting ammo).

### Pickups
- **Ammo Drop** *(dropped by Crawlers)*: Grants `+5` Magnum ammo or an `8s` **2x Magnum Damage Boost**.
- **Meat**: Restores `+100 HP` (with carryover HP buffer) and grants `4s` of **75% Damage Reduction**.
- **Clock**: Activates `7s` of **Time Dilation**, slowing enemy movement and enemy projectiles to `0.5x` speed.
- **Double Jump Energy**: Grants `+50` Double Jump energy (max `100`; each mid-air jump consumes `25`).

---

## Cheat Codes & Helper Ally

Press **`P`** to open the Pause Menu, select **Enter Cheat Code**, and type any of the following codes:

| Code | Effect |
| :--- | :--- |
| `IDDQD` / `GOD` | Toggle invincibility |
| `AMMO` | Toggle unlimited Magnum & Grenade ammo |
| `IDKFA` | Unlimited ammo + full HP + ammo refill |
| `NOGRAV` / `FLY` | Toggle 4-way flight (no gravity) |
| `HELPER` / `ALLY` | Spawn/dismiss a dynamically allocated **AI Helper Ally** that tracks the player and auto-fires at the nearest enemy |
| `HEAL` | Restore player HP to full |
| `BUFF` | Activate all power-up buffs (`8s`) and fill Double Jump energy (`100`) |
| `SCORE` | Add `+500` to player score |

---

## Project Structure

```text
Code/
├── main.cpp              # Complete game engine, level maps, enemy AI, HUD, save/load, leaderboard
├── README.md             # Project documentation
├── .gitignore
└── Data/
    ├── *.png             # Player, enemy, projectile, tile, and power-up sprites
    ├── Backgrounds/      # Level background artwork (night_city.png, cicada.png)
    ├── Fonts/            # Arcade & UI fonts (vcr_osd_mono.ttf, poppins-bold.ttf)
    └── Music/            # Background music tracks (mus.ogg, level_0.ogg)
```

---

## Build & Run

### Prerequisites
- A C++ compiler (`g++`, `clang++`, or MSVC)
- **SFML 2.5+** (`sfml-graphics`, `sfml-window`, `sfml-system`, `sfml-audio`)

### Compiling with g++ (MinGW / Linux)
Run from the repository root so relative asset paths (`Data/...`) resolve properly:

```bash
g++ main.cpp -o vice_doom -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio
```

Then launch the executable from the same directory:

```bash
./vice_doom
```

*(On Windows with Visual Studio / MinGW, link against the SFML graphics, window, system, and audio libraries and ensure the SFML `.dll` files are next to the executable or on your `PATH`.)*

---

## Contributors

This project was created as a **University Semester Project (Programming Fundamentals)**.

| Name | GitHub | Role / Contributions |
| :--- | :--- | :--- |
| *Abdullah Sinan* | `@cevique` | *Cross-platform testing, Main Developer of Level Switching, HUD, Cheatcodes, with help in Enemy Functionalities and Save States* |
| *Syeda Anfal* | `@anfalcodes` | *Sprite Generation & Game Design, Main Developer of Enemy Functionalities* |
| *Hassan Awais* | `@developeriscool` | *Game Logic testing, Main Developer of Player Functionality, Level Logic, Animations* |

<p align="center">
  <a href="https://github.com/cevique">
    <img src="https://github.com/cevique.png"
         width="100px" alt="cevique"/>
  </a>
  <a href="https://github.com/anfalcodes">
    <img src="https://github.com/anfalcodes.png"
         width="100px" alt="anfalcodes"/>
  </a>
  <a href="https://github.com/developeriscool">
    <img src="https://github.com/developeriscool.png"
         width="100px" alt="AbdulRehman387"/>
  </a>
</p>

<h2 align="center">⚔️ THE FOUNDING PARTY ⚔️</h2>

<p align="center">
  <img src="https://img.shields.io/badge/✦-BATTLER-FFD700?style=for-the-badge&labelColor=151515" />
  <img src="https://img.shields.io/badge/✦-PARRI-FF69B4?style=for-the-badge&labelColor=151515" />
  <img src="https://img.shields.io/badge/✦-HASSU-32CD32?style=for-the-badge&labelColor=151515" />
</p>

<p align="center">
  <i>Three developers. One adventure. Endless commands.</i>
</p>

---

## ⭐ Support

If you like this project:

* ⭐ Star the repo
* 🔁 Share it with other students
* 🐛 Report issues
* 💡 Suggest features

---

### Sponsor / Buy Me a Coffee

If you'd like to support continued development:

[![Ko-fi](https://img.shields.io/badge/Ko--fi-Support%20Me-ff5e5b?style=flat-square&logo=ko-fi)](https://ko-fi.com/cevique)
[![GitHub Sponsors](https://img.shields.io/badge/GitHub%20Sponsors-Sponsor%20Me-ea4aaa?style=flat-square&logo=github-sponsors)](https://github.com/sponsors/cevique)

---

<div align="center">

Built with pressure and questionable life decisions 🥀

</div>
