# A walk through Tiny Dungeon

Walk through glowing arches. The five diamonds at the top right track each expedition. Defeat every wave, finish the floor seals, take the key where the last enemy fell and walk into the arch. The fifth room holds a boss. Save between rooms or restart the current one at any time.

## Day rescue

- **Fern Hollow to Cloud Mill.** Hold Z on the keyboard or A on a default pad. Pick Moon Disc and move sideways to steer its return, or keep the fast Sun Blade. In Amber Forge let the Spring Hammer wind up and leap into a group. Chain the Spark Wand through up to three foes at Cloud Mill.
- **Bell Caves to Salt Bazaar.** Stay inside the mint rim of a ring or move beyond its outer edge. Dash across the gold crack in room three for a one-hit shield. Try a charm. Oak Heart adds two hearts, Swift Boots shortens dash recovery, Quick Glove speeds attacks and Wild Fang adds two damage at four hearts or less.
- **Frost Orchard to Wild Apiary.** Bait a charge to one edge. Move across a barrage and group fast bats for a sweep. A red exclamation mark above or beside your hood means a marked attack is about to hit your feet. Dash through the flash to avoid damage and immediately dash again.
- **Jade Engines to Star Harbor.** Save the center blast for reinforcements, dodge across a charge at Rose Belfry and bring the Pilot home. All twelve friends are safe. Camp now shows an empty row of beacon lights.

Step on numbers in order, catch drifting stars, attack on plus signs and dash across double arrows. The next number appears above enemies. Purple pillars are breakable enemies. **Each seal collected while foes remain refills your dash.** Finish a set during a regular fight for four seconds of fast attacks. Quick Glove gives a small extra speed boost during both early seals and RUSH. Waiting until after combat is safer but gives up the bonus.

## The Beacon Trail

Light one beacon per night expedition to bring back the sun. Camp tracks the lights. The counter above the arena shows which beacon you are seeking. The night trails revisit the twelve day locations. Their last waves, seals, flare patterns and boss wards change how you cross them.

- **Firefly Ferry to Echo Spiral.** Purple tiles mark a lane that flares when its warning flashes. Look for an open side, a break in the ring or a safe path past a diagonal. A dash across one shrine uses up both. Pick BOOM for a nearby group, RUSH to attack faster, ICE to freeze the fight or HEAL to recover up to two hearts.
- **Lotus Lanterns to Inkwell Tower.** Compare a shrine now with saving it for the fourth wave. A boss with a mint ward is protected. Its helpers are still vulnerable. Light the marked seals to break the ward and freeze the fight for two seconds.
- **Honey Comet to Last Eclipse.** Watch for a different seal challenge on each guardian. At the twelfth beacon, break the Eclipse Moth's first ward with dashes. When the second ward appears, follow the numbers. Finish the fight, take the key and walk through to sunrise at Star Harbor.

## Pacing and optional challenges

Allow around 15 minutes for day rescues and another 18 for the Beacon Trail in the automated route. The test player knows positions, skips reading time and uses ordinary controller and keyboard events. Human pacing is unmeasured. There are no timed gates or required replays. Secrets, no-hit stars and revisiting trails with left or right at camp are optional.

## RG40XX H checklist

The device and firmware have not been inspected. The provisional `.love` is a game payload for LÖVE 11.5 with LuaJIT FFI. It contains no engine, firmware installer or PortMaster launcher.

1. Identify the installed firmware, runtime architecture and available launch mechanism. Check for the LÖVE 11.5 runtime, FFI and writable save storage first.
2. On compatible custom firmware, check the launcher's SDL mapping and exit chord. Confirm screen-relative diagonals, dash, A/B order, Start and button swap in pause. Printed face labels may differ from SDL.
3. Check 640×480 framing, corner text, overlap and the mint foot marker. Watch a crowded night fight for dropped frames, audio underruns and legibility.
4. Save, exit to the frontend, relaunch and confirm the same room and settings. Check the LÖVE identity directory `tiny-dungeon/trails` under that firmware's save root. Back up before any storage or suspend testing.
