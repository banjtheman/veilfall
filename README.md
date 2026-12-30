# Veilfall • The Last Bell

[**Play in the browser**](https://veilfall.banjtheman.chatgpt.site/) · [Development prompts](PROMPTS.md) · [Glitchless](https://github.com/glitchless-gg/glitchless) · [MIT license](LICENSE)

[![Kavi faces the golden Heron across Sunwell Lake](https://veilfall.banjtheman.chatgpt.site/veilfall-the-last-bell.jpg)](https://veilfall.banjtheman.chatgpt.site/)

In Veilfall, a bell remembers your sword swing. A golden double of Kavi repeats the cut from another angle **640 milliseconds later**. If the Heron has already taken off, the blade cuts through empty air.

I made this action RPG with Astra in Codex and Unreal Engine 5.9. The [playable game](https://veilfall.banjtheman.chatgpt.site/) runs in a desktop browser using WebAssembly and WebGPU. This repository shares selected C++ gameplay systems from the 2.0 update, the development prompts and a small runnable test. Building the complete game also requires the private project, terrain, rigs, assets and Unreal setup.

## Try the echo

Open the game in desktop Chrome with WebGPU, a keyboard and a mouse. Walk toward the bridge between the two heron statues. When the small spirit appears, left-click or press **J**. Wait for your double to strike before swinging again. Win the spar and press **I** to see Gilt Thread, a charm that heals Kavi on each echo hit.

You can also walk past the spirit and find Sena. When the Heron dives, press **Space** and attack in the air to come down with a heavy strike.

## What happens between the two hits

1. [Record the motion](Source/BellEcho.cpp). A ring buffer holds up to 48 poses, including the root, grip and blade. Contact frames bypass the normal sampling interval.
2. [Choose a flank](Source/BellEcho.cpp#L4). On the first clean hit, a finisher or a downstrike, the game looks for a clear place beside the opponent. The bridge has a steep bank and two stone plinths, so the spar can try eight angles.
3. [Replay the pose](Source/EchoPose.cpp). A second mesh reads the delayed motion, rotated around the original point of contact. The return stays in the world where the swing happened.
4. [Check contact again](Source/Trial.h). Range, direction, cover and the enemy's current vulnerability all matter. A real player hit takes priority if both attacks would land together. The echo cannot call another echo.

## Run the hit test without Unreal

Use a POSIX shell, sed and a C++17 compiler on macOS or Linux. From the repository root, run

```sh
./tests/check-echo.sh
```

The [runner](tests/check-echo.sh) compiles the actual `FBellReturn::Step` function and combat state from the shared files. The [fixture](tests/fixtures.hpp) supplies basic types. The [test](tests/echo.cpp) supplies ground, cover and damage responses. It checks a stationary target, retreat, flight, cover, defeat, restart and simultaneous contact at 15, 30, 60, 75, 120 and 240 simulation steps per second. It runs offline. These checks exercise game logic only. They do not measure rendering performance.

## Explore the code

| System | Files |
| --- | --- |
| Combat, guard breaks, spell costs and downstrikes | [Trial.h](Source/Trial.h), [Trial.cpp](Source/Trial.cpp), [BellArts.cpp](Source/BellArts.cpp) |
| Pose history, guide motion and effects | [BellEcho.h](Source/BellEcho.h), [BellEcho.cpp](Source/BellEcho.cpp), [EchoPose.cpp](Source/EchoPose.cpp), [EchoFX.inl](Source/EchoFX.inl) |
| Quests, the lake race and persistence in the browser and on disk | [BellJourney.h](Source/BellJourney.h), [BellJourney.cpp](Source/BellJourney.cpp), [JourneyWorld.cpp](Source/JourneyWorld.cpp) |
| Equipment, journal and world effects | [Journal.inl](Source/Journal.inl), [RelicFX.inl](Source/RelicFX.inl) |
| Unreal automation tests that run inside the full project | [EchoTests.cpp](Source/EchoTests.cpp), [JourneyTests.cpp](Source/JourneyTests.cpp) |

## Why the first fight is optional

I used [Glitchless](https://github.com/glitchless-gg/glitchless), the open-source game analytics tool I’m building, to check how far players got. In the original release, only 6 of the first 23 Windows sessions reached a fight. All six recorded a win. That left me wondering how many people would try the sword if they could do it before the walk and conversation with Sena.

The little spirit at the bridge is my experiment. [Approach](Source/BellJourney.cpp#L44) opens the flower. The player chooses whether to start combat. The game tracks the spar separately from the story hunt.

The [Glitchless Unreal plugin](https://github.com/glitchless-gg/glitchless/tree/main/unreal/Plugins/Glitchless) records [challenge starts and results](Source/Trial.cpp#L101), [downstrike attempts and hits](Source/Trial.cpp#L204), and [echo calls and outcomes](Source/EchoPose.cpp#L24). You can follow the event calls in the source without an account. This repository contains no player records or service credentials.

## License

The source, tests and written prompts in this repository are available under the [MIT License](LICENSE). The linked game, artwork, characters, music, voices and Unreal Engine are outside this release.
