# Project Platformer

A vertical 2D dungeon platformer: dive down a trap-filled shaft full of spikes,
bats and skeletons, using dashes and shurikens to reach the bottom alive.
Inspired by Downwell and Spelunky.

## Authors

- Pol Martín — [polmrtn](https://github.com/polmrtn)
- Nicolás Núñez — [Daegaz](https://github.com/Daegaz) (Alpha only; left the course on 30 November 2026)

Repository: https://github.com/polmrtn/2D-Platformer

## How to play

Reach the bottom of the dungeon. One hit kills you; you respawn at the last
checkpoint you activated.

| Key | Action |
| --- | --- |
| A / D | Move left / right |
| Space | Jump |
| Space (mid-air) | Double jump |
| Left Shift | Dash in the direction you face (one per jump) |
| Down arrow (mid-air) | Dive attack: kills enemies below you and bounces you up |
| Up / Left / Right arrows | Throw a shuriken |
| Esc | Quit |

## Debug keys

| Key | Function |
| --- | --- |
| H | Show / hide the help menu listing the keys |
| F5 | Save the game |
| F6 | Load the game |
| F9 | Show colliders, enemy perception range and enemy paths |
| F10 | God mode: fly with W/A/S/D, no gravity, cannot be killed |
| F11 | Enable / disable the 30 fps cap |

## Implemented features

### Beta (Assignment 2)

- **Vertical level** made in Tiled: 32 × 180 tiles, more than two minutes long,
  with spike traps, narrow shafts, platforms and enemies.
- **Two enemy types, each in its own class** (`Bat` and `Skeleton`, both derived
  from a common `Enemy` class that inherits from `Entity`), created, updated,
  drawn and cleaned up through the `EntityManager`.
  - **Bat (flying)**: reaches the player directly, avoiding walls and spikes.
  - **Skeleton (walking)**: walks on platforms and drops down to lower ones to
    reach the player; it never climbs.
- **A\* pathfinding** (Manhattan heuristic) on the map's `Navigation` layer, so
  editing the map in Tiled changes where enemies can go. Paths are recalculated
  every 0.25 s while chasing and drawn with F9.
- **Perception range**: enemies patrol until the player comes close, chase, and
  return to patrolling when the player escapes. If the player cannot be reached
  (for example, a skeleton below a higher platform), the enemy keeps patrolling.
- **Enemies can be destroyed** with shurikens or the dive attack, with a death
  animation and a sound. Touching an enemy otherwise kills the player.
- **Enemy spawn points come from the map** (object layer `Enemies`, the enemy
  type is the object's class in Tiled). Enemies do not collide with each other.
- **Checkpoints** placed in the map: touching one lights it up, plays a sound,
  saves the game and becomes the new respawn point.
- **Save / load** (F5 / F6) to `savegame.xml`, next to the executable: player
  position, ammo, last checkpoint, activated checkpoints and, for every enemy,
  its Tiled id, position and whether it is dead.
- **Player movement for a vertical game**: maximum fall speed, lighter gravity
  when falling than when rising, and a camera that shows more of what is below.
- **HUD**: shuriken counter in the top-right corner.
- **New sound effects**: dash, dive, shuriken, enemy death and checkpoint.

### Alpha (Assignment 1)

- **Player** as an entity managed by the `EntityManager`, with Box2D physics
  normalised with delta time and each action in its own function.
- **Animations** defined in Tiled and loaded from `.tsx` files. The sprite faces
  the direction of travel.
- **Camera** with a dead zone that stops at the map edges.
- **Death and respawn**: spikes kill the player.
- **Colliders created at load time** from the collision layer, with platform,
  damage and void types; the size and side of spike colliders are set in Tiled.
- **Data from files**: paths and parameters are read from `config.xml`.
- **Engine**: stable 60 fps with vsync off; the window title shows FPS, average
  FPS, last-frame ms and vsync state.
- **Looping music** and sound effects.

## Extra: combat skills with a cooldown

A combat system that rewards fighting:

- **Dive attack** (Down arrow, mid-air) with a cooldown (`downCooldown` in
  `config.xml`). The ninja flashes white when it is ready again.
- **Killing an enemy with the dive** bounces the player up and resets both the
  dive cooldown and the side dash, so several enemies can be chained in one fall.
- **Shurikens with limited ammo** (6 by default), refilled every time an enemy
  dies, and shown in the HUD.
- **Side dash** (Left Shift), one per jump, to reach far platforms.

All values (speeds, durations, cooldown, ammo, flash time) are set in
`config.xml`.

## Asset credits

See `Assets/CREDITS.txt` for the full list and licences.

- Tileset: "Game Tileset" by Askariot — https://askariot.itch.io/game-tileset
- Character: "2D Complete Platformer Character Pack" by Ariel Oliveira —
  https://oarielg.itch.io/2d-complete-platformer-character-pack
- Music and sound effects: OpenGameArt (see `Assets/CREDITS.txt`)
- Enemies, checkpoint, shuriken and the new player sprites: made by Pol Martín
