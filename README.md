# Splitshift

![Splitshift title screen on a classroom computer at sunset](docs/splitshift-cover.png)

Fly between bouncing asteroids and cut the arena into smaller rooms. You've got 60 seconds to give every asteroid a room of its own. One well-timed cut can finish a sector. An asteroid clipping your line a moment too soon can undo the whole shot.

## Where it came from

In fourth grade, after I finished my work, I used to play a game online. Years later I could still picture the little cursor ship and remember watching a rock bounce, waiting for my chance to draw a line across the room. I could never find the game again. Splitshift is what I built for the Chromatic from that memory.

![Ion Veil gameplay shows growing and completed dividers in Sectors 1 and 2, with three hazards in Sector 2.](docs/gameplay.gif)

[Download Splitshift for ModRetro Chromatic or a Game Boy Color emulator](cartridge/splitshift.gbc)

## How to play

Choose **How to Play** on the Home Screen for a quick guide.

Use the **D-pad** to fly, **A** to fire a horizontal divider, and **B** to fire a vertical one. Each shot grows in both directions from the spot where you fired it. You can fly away while it grows. You get your next shot when the current one finishes or breaks.

Each end stops at the first wall it reaches. Until **both ends** reach a wall, the whole line is vulnerable. Even the half that got there first can break if an asteroid touches it. Once the divider is solid, asteroids bounce off it and your ship can fly straight through.

Hit an asteroid with your ship and you're stunned for three seconds on Easy or four on Hard. When the stun ends, you can move and fire immediately. Your ship is immune to another hit for one second. The clock keeps ticking and any divider you already fired keeps growing. Isolate every asteroid before time runs out to advance. Empty rooms are fine. If the timer runs out, you retry that sector with a fresh layout.

## Pick your difficulty

Each campaign has eight sectors. You begin with two asteroids and face one more in each new sector.

- **Easy** is available from the start. Asteroids keep their opening speed as their numbers increase.
- **Hard** unlocks after you finish Easy. In every sector, asteroids move 25% faster and both horizontal and vertical dividers grow 25% faster than on Easy. A ship hit stuns you for four seconds, followed by the same one-second recovery window.

Press **Start** to pause. Choose **Continue** to pick up in the middle of a shot, **Restart** to reset the current sector with a fresh layout and timer, or **Home Screen** to end the run. After clearing the Easy campaign, choose **Play → Quick Play** to jump to any single sector. Press **Select** on the sector picker to switch between Easy and Hard.

## Themes and unlocks

Open **Themes** from the Home Screen, use **Left** and **Right** to browse, and press **A** to equip an available theme. Your choice stays equipped for the whole run.

**Classic**, **Ion Veil**, and **Solar Forge** are available from the start. Clear the full **Easy** campaign to unlock a bonus theme and **Hard**. Equip that bonus theme and clear the full Hard campaign to unlock the final theme. Theme rewards are earned in Campaign play. Unlocks and your equipped theme are saved on your cartridge or emulator.

[Release instructions for maintainers](docs/releasing.md)

## Future plans

- More themes for the campaign.
- Remix mode, with a different power-up and drawback in each sector.
