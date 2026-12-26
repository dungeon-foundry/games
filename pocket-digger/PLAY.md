# Pocket Digger 1.1.2

Unzip the archive on an Apple silicon Mac running **macOS 26.0 or later**. Double-click **Pocket Digger 1.1.2.app** and press **Space** to crack the glint under your boots. Drag a corner to enlarge the window. Play offline, with no account or installer.

## Your first trip

Dig left and down to meet the bunny. Follow F for a fossil hat. Hold X for half a second to go home. Press Space for the atlas, choose a branch, then press Space twice to start its first dig. X from the shelf returns to your last tunnel.

| Action | Keyboard | Controller |
| --- | --- | --- |
| Move, dig or choose | Arrows or physical WASD positions | D-pad or left stick |
| Swing or select | Space or physical Z | A |
| Map or back | Tap physical X or Backspace | Tap B |
| Reveal or hide clues on the map | Space | A |
| Ride home from the field | Hold X or Backspace | Hold B |
| Pause and field guide | Esc or Return | Start |

Hold a direction to keep going. Hold Space to drill straight. A quick turn during a swing is remembered. Release and press again after a find. Vertical moves rig ladders for the miner. The safety line prevents falls. A starts on the bottom button and B on the right. Swap them in Pause.

Digging stays on one axis at a time. Center the stick between menu choices and after a find. On the RG40XX H, **B** (bottom) swings or selects and **A** (right) opens the map or rides home by default.

## Reading the tunnels

Glints turn into discoveries as you dig nearby. For help, open the map and press Space. This also turns on pointers in the mine. The marker with the white dot is you. G marks the gem, P a pal, and F a fossil. **Need P** means a rescue opens a required paw door. Fossils change your pals' hats. A night gem adds a crown.

- A boxed symbol marks a lock. A check mark shows an open gate or shortcut. Bump a lock for a clue. Pick upgrades open numbered seams.
- A pair of question marks gives you a choice. Cutting one tunnel seals the other crack. **Restart This Dig** restores the choice and resets the puzzles. All finds stay yours.
- T switches between ring and plus doors. Step off and back on to reverse it. Enter arrows in their direction. A spiral (@) takes you to its twin. Water puts out a flame. Return to S for another.

## Follow the flock

Each gem opens the next dig. Finish dig four in any two branches of each row. After the fourth row, ride home to hatch the egg. Each optional fifth dig has three stars and a constellation. You can leave these for later.

Fly through mesh in Sky Nest. Win the Sky Crown and go down from Sky Nest on the atlas to **Rain Orchard**. Follow the six regions of the Sunrise Trail. Your aim is to lead the flock home.

| Place | What to try |
| --- | --- |
| Rain Orchard | Carry one drop from R to each W. Watch the buds bloom. |
| Tidal Arch | Flip T to change bridges as well as doors. |
| Moon Quarry | Step on mirror M to swap forms. The miner fits X doors and the bird fits H mesh. Elsewhere you can swap in Pause after hatching. |
| Flock Isles | Take one chick U at a time to any nest N. |
| Lamp Sea | Carry fire from S to I. Step back onto a lit lamp for a fresh flame. |
| Dawn Ridge | Combine your skills. Ride home from Sunrise for the celebration. |

After the finale you can revisit any dig. A complete collection holds 101 gems, 101 friends and 101 prints.

## Saves and removal

Finds, travel and regular checkpoints save automatically. Use **Esc → Save and Exit** or close the window. If saving fails, check disk space and folder access, then retry. Esc returns to play. **Exit Without Saving** loses any progress since the last successful save.

Saves live in **~/Library/Application Support/Pocket Digger/Pocket Digger/**. In Finder, use Go → Go to Folder and paste that location. Quit before copying the whole folder for a backup. Moving the app keeps the same profile.

**Use 1.1.2 for your current adventure. Avoid downgrading.** Older versions can select an outdated save or create a separate trail. Quit and back up your folders before changing versions.

For a first upgrade from 1.0, place the old **Pocket Digger Saves** folder beside the new app. The game checks both that folder and Application Support. An intact flight checkpoint in either location takes priority over every legacy file, even one copied or played more recently. Within a set the highest intact checkpoint number wins. If two slots have the same number, the game uses the more recently modified file. If their times also match, it uses the first slot. Between separate profiles of the same version the most recently modified winner takes priority, with checkpoint numbers breaking ties.

To restore a legacy adventure intentionally, quit and back up both folders. Move the current saves in both locations aside, then put copies of dawn.sav and dusk.sav in **Pocket Digger Saves** beside the app. Keep the originals. The game imports old files only when it finds no valid flight checkpoint. New checkpoints rotate through flight-1.sav, flight-2.sav and flight-3.sav. Unreadable files and unknown versions stay untouched. If too few slots are writable, back up the entire folder and move the unreadable files aside while the game is closed.

To start over, quit and move both save folders aside. To remove the game, quit and delete the app, this guide and the downloaded zip. Keep or remove saves separately.

This local arm64 build is ad hoc signed and has no Apple notarization. macOS may check transferred copies. The bundled SDL3 notice is in Contents/Resources/SDL3-LICENSE.txt inside the app. Its library load ID and signature have been adjusted for this bundle.
