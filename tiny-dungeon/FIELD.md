# A walk through Tiny Dungeon

The first arch is tied shut with vines. Stand close and hold **Hit** to cut them. Walk through the mint arch, then walk to the chest. The five diamonds at the top right track each expedition. The fifth room holds a boss.

## Find the key and open the door

1. Defeat every wave. The last enemy drops a gold key above a gold ring. Walk over it. If it lands on you, you already have it.
2. The check beside the key means the door is open. Walk into the mint arch. Retry and reload start the room over.

![The key is checked and the arch is open](screenshots/open.png)

## Day rescue

- **Fern Hollow to Cloud Mill.** Hold the printed **B** on the RG40XX H or Z on the keyboard. Pick Moon Disc and move sideways to steer its return, or keep the fast Sun Blade. In Amber Forge let the Spring Hammer wind up and leap into a group. Chain the Spark Wand through up to three foes at Cloud Mill.
- **Bell Caves to Salt Bazaar.** Stay inside the mint rim of a ring or move beyond its outer edge. Dash across the gold crack in room three for a one-hit shield. Try a charm. Oak Heart adds two hearts, Swift Boots shortens dash recovery, Quick Glove speeds attacks and Wild Fang adds two damage at four hearts or less.
- **Frost Orchard to Wild Apiary.** Bait a charge to one edge. Move across a barrage and group fast bats for a sweep. A red exclamation mark above or beside your hood means a marked attack is about to hit your feet. Dash through the flash to avoid damage and immediately dash again.
- **Jade Engines to Star Harbor.** Save the center blast for reinforcements, dodge across a charge at Rose Belfry and bring the Pilot home. All twelve friends are safe. At sunset the empty beacon row appears. Watch for the moon and the name of the next world. Firefly Ferry starts automatically.

![The Pilot is safe and the next world is Firefly Ferry](screenshots/sunset.png)

**Floating powers are optional.** Walk into one during combat to use it. Taking one uses up the choice for that room. Blast stays available until it hits a foe. Quick Glove gives an extra speed boost while Fast is active.

## The Beacon Trail

Light one beacon per night expedition to bring back the sun. The lights fill in after each fifth exit. The counter above the arena shows which beacon you are seeking. The night trails revisit the twelve day locations. Expect an extra wave in regular rooms, flares and new boss attack patterns.

- **Firefly Ferry to Echo Spiral.** Purple tiles mark a lane that flares when its warning flashes. Look for an open side, a break in the ring or a safe path past a diagonal. Pick the burst for **Blast**, the bolt for **Fast** hits, the snowflake for **Ice** or the heart to **Heal** up to two hearts.
- **Lotus Lanterns to Inkwell Tower.** Try saving a power for the fourth wave. Keep moving when reinforcements arrive.
- **Honey Comet to Last Eclipse.** Watch for the Eclipse Moth’s expanding rings and sweeping lines of blasts. If the boss falls first, finish off the helpers. Take the key and walk through to sunrise at Star Harbor.

![Two optional floating powers on the Beacon Trail](screenshots/powers.png)

## Pacing and optional challenges

Allow around 15 minutes for day rescues and another 17 for the Beacon Trail in the automated route. The test player knows positions, skips reading time and uses ordinary controller and keyboard events. Human pacing is unmeasured. There are no timed gates or required replays. Earn a star by clearing all five rooms of a world without taking a hit. Dawn waits for you, even if you quit. **Play Again → Start Again** starts a new journey with your stars and secrets intact.

![All twelve beacons lit at dawn with Play Again available](screenshots/dawn.png)

## RG40XX H checklist

The provisional `.love` uses PortMaster's installed LÖVE 11.5 with LuaJIT FFI. The [KNULLI launcher](packaging/portmaster/Tiny%20Dungeon.sh) supplies the runtime and save paths. The device and firmware have not been inspected.

1. Press **Start** to see the printed button diagram. Check **B** for Hit and OK, **A** for Dash and Back. Swap A/B and check the prompts move with the actions. Try diagonals and menu choices with both the D-pad and the left stick.
2. Check 640×480 framing, the corners and the mint foot marker. To see the frame rate, press **R1** while paused, then resume. Repeat to hide it. The counter starts off each launch.
3. Try the opening, combat and a crowded night boss. Check for slow movement, dropped frames and audio gaps. The local `tinydungeon/log.txt` line beginning `Tiny Dungeon renderer` gives the graphics API, version, vendor and renderer. A software renderer such as llvmpipe is worth flagging. No data leaves the game.
4. Choose **Save + Exit**, relaunch and check the room and settings. KNULLI saves live under `tinydungeon/conf/love/tiny-dungeon/trails`. Keep both trail files together.

![Default RG40XX H controls in pause](screenshots/controls.png)
