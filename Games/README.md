# Games for the Nesso N1

Four small games for the Arduino Nesso N1 (240x135 landscape screen, KEY1 and KEY2, BMI270 IMU). Each draws into an off-screen `LGFX_Sprite` and pushes it once per frame, so nothing flickers. Board: `esp32:esp32:arduino_nesso_n1` (core 4.0.0), library `Arduino_Nesso_N1`. No other libraries are needed.

| Game | Controls | Origin |
|---|---|---|
| [`DinoGame`](DinoGame/) | KEY1 or KEY2 jumps | Clone of Chrome's offline T-Rex game, with Chrome's own sprites |
| [`Asteroids`](Asteroids/) | Tilt rotates, KEY1 thrust, KEY2 fire | Inspired by a forum project share; written from scratch |
| [`Snake`](Snake/) | Tilt to steer, KEY1 recalibrates and restarts | Derived from a forum thread; written from scratch |
| [`SolarSystem`](SolarSystem/) | none (animation) | Derived from a forum thread; written from scratch |

The tilt games calibrate against the pose you hold during a start countdown, so they work at any resting angle. Hold the board the way you'll play, and keep it still for the 2 s after the countdown.

## DinoGame

KEY1 or KEY2 jumps over the cactus. Score is 10 per cactus and the game speeds up every 100 points. Best score is kept until reset. Any key restarts after a crash.

- It started as a port of a Raspberry Pi Pico 2 Rust example (80x160 ST7735S, one button, a 16x16 hand-drawn dino). The sprites were then replaced with Chrome's: the 44x43 dino frames (two running, one standing for the jump, one crashed) and the small cactus are cut from Chromium's 1x offline sprite sheet. Chromium's source is BSD-licensed; the sheet is `components/neterror/resources/images/default_100_percent/offline/100-offline-sprite.png`, and the game logic is `offline.js` in that folder.
- Fixed-point physics (positions x100) at about 60 steps per second, independent of draw time. Gravity and jump force are tuned for this screen (apex about 70 px), not copied from Chrome. The gap after each cactus is random. Collision boxes are inset, 7x5 px on the dino and 3 px on the cactus.
- Not included: large cactus, pterodactyl, clouds, day/night cycle. The large cactus is 50 px tall and can't be cleared at the slow starting speed.

## Asteroids

Inspired by the "Nesso N1 project share" forum thread ([link](https://forum.arduino.cc/t/nesso-n1-project-share/1417536)). The thread has no code, so this is a fresh implementation, including its two feature requests: an engine flame while thrusting, and spawn invulnerability that lasts until no asteroid is near the spawn point.

| Input | Action |
|---|---|
| Tilt left / right | Rotate the ship |
| KEY1 | Thrust |
| KEY2 | Fire |
| KEY1 + KEY2 together | Recalibrate |
| Any key on the game-over screen | New game |

Large, medium and small rocks score 20, 50 and 100. The screen wraps around. Three lives, and a new level when the rocks are gone. After a hit the ship waits at least 45 frames, then respawns at the centre only when no rock is close or heading there, and blinks protected for about 3 seconds. No sound: the thread mentions a brownout when using `tone()` on the Nesso.

## Snake

Derived from the snake game in the "My first rendez-vous with Arduino Nesso N1 running AI code" forum thread ([link](https://forum.arduino.cc/t/my-first-rendez-vous-with-arduino-nesso-n1-running-ai-code/1426773)); the code is new. Tilt the board toward where the snake should go. It follows whichever axis is tilted more (0.2 g dead zone) and can't reverse into its own neck. It speeds up with each food. Wall or self hit ends the game; it restarts after 3 s or on KEY1. The axis mapping is the same as the bubble in `../BMI270/IMUAdvanced`.

## SolarSystem

From the same forum thread as Snake. An animated solar system with real orbital periods, so Pluto takes about 248 Earth years per orbit (the thread noted the first version had Pluto's timing wrong). One Earth year is 6 s of real time, so Pluto barely moves. Orbits are ellipses stretched to the landscape screen, drawn as faint rings with 3-letter labels and Saturn's ring. Angles come from `millis()`, so speed doesn't depend on frame time. The first version in the thread flickered because it cleared the whole screen each frame; this one draws into a 63 KB sprite and pushes it once.

## Status

`DinoGame`, `Snake` and `SolarSystem` were played or watched on the board. `Asteroids` was flashed and runs, but its tuning (rotation speed, difficulty) has not been checked by playing a full game.
