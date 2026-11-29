# Camera data

`Data/Camera/PlayerZoom.json` holds the player's zoom ladder and how the wheel moves along it. The game reads it at
start-up; a file that can't be read or is wrong stops the game with the problems.

```json
{
  "formatVersion": 1,
  "scaleSceneWithZoom": true,
  "wheelNeedsCtrl": true,
  "lockedAtStart": false,
  "levels": [ { "distance": 1000.0, "viewScale": 1.0 }, ... ]
}
```

| Field | Default | Meaning |
|---|---|---|
| `levels` | required | Exactly 8 rungs, from the closest to the farthest. Rung 3 (the fourth) is where the zoom starts and what F11 returns to. |
| `levels[].distance` | required | Distance from the hero in world units, above 0 and larger than the rung before. |
| `levels[].viewScale` | required | Factor of the far plane at that rung, above 0. |
| `scaleSceneWithZoom` | `false` | In the main scene the object and terrain culling and the fog follow `viewScale` too. Turn it on for a ladder that reaches further than the shipped one, so the ground reaches the screen edge. |
| `wheelNeedsCtrl` | `false` | The wheel zooms only while Ctrl is held (Default and Orbital cameras). |
| `lockedAtStart` | `true` | Whether the zoom starts locked; F10 toggles it. |

A longer zoom-out, for example, is the shipped file with the last three rungs at 1550 (1.12), 1750 (1.33) and 2000
(1.5) and `scaleSceneWithZoom` on.

There is no MuEditor window for this file yet; it is edited by hand.
