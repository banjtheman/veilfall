# Making Veilfall

[Play the game](https://veilfall.banjtheman.chatgpt.site/) · [Read the code](README.md) · [Glitchless](https://github.com/glitchless-gg/glitchless)

I built Veilfall over many sessions. The first section contains selected messages I sent to the agent, in order, with the original spelling. The second section condenses the design that emerged during iteration into prompts you can try on your own project.

## Original prompts

### Give the Heron an opening

> yea lets cook on the boss fight more, can we get the heron actually flying around the lake and diving at kavi, give it some more attacks and let us get in close and hit it too

### Let the player find the guardians

> yea lets cook on the other 3 enemies too, give them their own attacks and movement like we did with the heron, can we have them roaming around the lake so we can fight them while exploring

### Reward a well-timed jump

> yea can we jump in combat too? would be cool to jump over the herons attacks and come down with a heavy sword strike

### Give the player a choice at the bridge

> hmm combat imeddt is kidn ajarring b ut perhaps stage it a bit

## Condensed design prompts for remixing

### First Echo

> Open on the waterfalls. Let a small spirit unfold from a flower as the player approaches the bridge. Wait for the player to choose a spar before engaging the combat camera. Have a delayed copy of Kavi perform their real attack from another angle. Keep it possible to walk past the lesson, meet Sena and hunt the guardians in any order.

Follow [the approach](Source/BellJourney.cpp#L44), [the second contact](Source/BellEcho.cpp#L4) and [the pose playback](Source/EchoPose.cpp).

### Equipment

> Turn enemy victories into choices. Let the player equip one spell and one charm. Put story progress and optional challenges in the same menu and show how to get every locked item. Keep the existing boss arrival, dialogue and closing scene.

See [the journal](Source/Journal.inl) and [the spell rules](Source/BellArts.cpp).

### A reason to go around the lake

> Give the lake route a movement challenge and give the three quieter areas a reason to visit. Let the optional opponents teach three different guard breaks. Bring them together with the Heron after the ending.

See [the gates and lanterns](Source/BellJourney.cpp) and [the combat state](Source/Trial.cpp).

### Playtesting

> Check the full loop at 30 and 75 Hz with combat inputs, no forced wins, and a fresh save. Verify the packaged browser game at desktop and narrow widths.

The [Unreal tests](Source/JourneyTests.cpp) exercise the full project's systems. For a smaller experiment, run [the standalone echo test](tests/check-echo.sh) and change when the target retreats.
