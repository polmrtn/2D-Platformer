# [Project Platformer]

A 2D dungeon platformer: cross a trap-filled dungeon full of spikes and pits without dying.

## Authors

- [Pol Martín] — [polmrtn]
- [Nicolás Núñez] — [Daegaz]

Repository: https://github.com/polmrtn/2D-Platformer

## How to play

| Key | Action |
| --- | --- |
| A / D | Move left / right |
| Space | Jump |
| Space (mid-air) | Double jump |
| Esc | Quit |

## Debug keys

| Key | Function |
| --- | --- |
| H | Show / hide the help menu listing the keys |
| F9 | Visualise colliders and logic (Box2D) |
| F10 | God mode: fly with W/A/S/D, no gravity, cannot be killed |
| F11 | Enable / disable the 30 fps cap |

## Implemented features

- **Player** as an entity managed by the `EntityManager`, with Box2D physics
  normalised with delta time and each action in its own function (`Move()`,
  `Jump()`, ...).
- **Animations** idle, walk, jump and death, defined in Tiled and loaded from
  the `.tsx` file. The sprite faces the direction of travel.
- **Camera** that follows the player horizontally and vertically (with a dead
  zone) and stops at the map edges.
- **Death and respawn**: spikes and pits kill the player, who respawns at the
  spawn point defined in the map.
- **Map made in Tiled** (`.tmx`), with background, platform, decoration,
  collision and spawn layers.
- **Colliders created at load time** from the collision layer, with three types:
  platform, damage and void. The size and side of the spike colliders are also
  defined in Tiled.
- **Data from files**: paths, player parameters, camera, music and sound
  effects are read from `config.xml`.
- **Engine**: stable 60 fps with vsync off; the window title shows FPS, average
  FPS, last-frame ms and vsync state.
- **Looping music** and sound effects (jump, double jump, death).

## Extra

- **Double jump**: the player can jump once more in mid-air. The number of jumps
  and the strength of the second jump are set in `config.xml` (`maxJumps`,
  `doubleJumpSpeed`).

## Asset credits

See the licence files in the `Assets/` folder.

- Tileset: "Game Tileset" by Askariot — https://askariot.itch.io/game-tileset
- Character: "2D Complete Platformer Character Pack" by Ariel Oliveira —
  https://oarielg.itch.io/2d-complete-platformer-character-pack
- Music and Sound effects: All taken from - https://opengameart.org/