# Splitshift

![Splitshift title screen on a classroom computer at sunset](docs/splitshift-cover.png)

**Eight sectors. Sixty seconds each. One asteroid per room.**

Fly between bouncing asteroids and fire lines across the arena to split it into smaller rooms. A finished wall can trap an asteroid. A half-finished one can disappear in an instant.

**[Download Splitshift for ModRetro Chromatic or Game Boy Color](cartridge/splitshift.gbc?raw=true)**

To play on a computer, open the downloaded `splitshift.gbc` file in a Game Boy Color emulator and choose **Play → Easy**.

![Classic gameplay in Sectors 1 and 2. An asteroid breaks the first shot. A vertical cut clears Sector 1, then two cuts earn a perfect clear in Sector 2.](docs/gameplay.gif)

## The game I couldn't find

In fourth grade, after I finished my tests, I’d get to play games online on one of our classroom computers. There was one I kept going back to.

Years later, I couldn’t remember its name or what website it was on. I could still picture a little cursor-shaped ship and remember watching a rock bounce, waiting for just enough time to get a line across the screen. I never found the game again.

So I asked Codex to interview me about how it worked. Could I keep moving after I fired? What happened if an asteroid hit a line that was still growing? Some answers came back to me. For the rest, I tried different rules until they felt right.

That’s how I ended up playing my own version of that classroom memory on a cartridge.

## How to play

| Button | Action |
| --- | --- |
| D-pad | Fly in any direction, even through finished walls |
| A | Fire a horizontal line |
| B | Fire a vertical line |
| Start | Pause, continue, restart the sector or return home |

A line grows both ways from the spot where you fired. You can fly away immediately, but you have to wait for the line to finish or break before firing again.

**Watch the longer end.** Each end stops at the first wall it reaches. Until both ends land, an asteroid can break the entire line, even by touching the end that’s already reached a wall. Once the wall is solid, asteroids bounce off it.

A hit to your ship stuns you. The clock keeps ticking and any line you fired keeps growing. When the stun ends, you have one second to get away without taking another hit. You can move and fire during that second.

Clear the sector by giving every asteroid its own room. Empty rooms are fine. If time runs out, you retry the same sector with a fresh layout. You can also restart from the pause menu.

## Campaign and Quick Play

Start **Easy** with two asteroids. Each sector adds one more, all the way up to nine in Sector 8. The starting speed stays the same throughout the campaign.

Your first Easy campaign clear opens two options.

- **Hard** makes asteroids move and lines grow 25% faster in every sector. A hit stuns you for four seconds instead of three.
- **Quick Play** lets you jump straight to any sector. Press **Select** on the sector picker to switch difficulty. After a clear, press **A** to try a fresh layout or **B** to pick another sector.

## Going for a perfect clear

Finish a sector without getting stunned or losing a line to earn a star. There are **16 stars** to collect, eight on each difficulty. Campaign and Quick Play share your sector records across all themes.

![Ion Veil in Quick Play. One vertical cut and two horizontal cuts isolate four asteroids in Sector 3, earning a star and a new best time.](docs/ion-veil.gif)

*Sector 3 in Ion Veil. One cut down the middle, then one across each side.*

At the end of a campaign, press **Select** to see your time, personal best, stuns and perfect sectors. Failed attempts and restarts count toward your run time. Pauses and menus don’t.

## Eight themes, five to unlock

Open **Themes** on the home screen, browse with **Left** and **Right**, and press **A** to equip a theme for the whole run. Locked themes show a hint.

- Clear Easy with each starting theme — **Classic**, **Ion Veil** and **Solar Forge** — to earn three different themes.
- Clear Easy with **Pond** to unlock another.
- Clear Hard with **any theme** to earn the fifth.

Only full campaigns unlock themes. Your equipped theme, unlocks, stars and records are saved on your cartridge or emulator.

## Making Splitshift

I built Splitshift with help from OpenAI Codex and ModRetro’s Chromatic development tools, then playtested it on my Chromatic. If you remember the classroom game, I’d still love to know what it was called.

[Release instructions for maintainers](docs/releasing.md)

## Future plans

- More themes
- Remix mode, with a different power-up and drawback in each sector
