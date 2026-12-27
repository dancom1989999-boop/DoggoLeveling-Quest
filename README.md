# DoggoLeveling for Quest (standalone) 1.26.1 - test version

For Attack on Quest 0.5.0 on the headset itself:
- Levels, XP, coins, 20 perks, challenges and 181 awards for your titan kills
- Shop: boomerang, thunder spears, 14 custom blades, 14 custom capes, 25 pets, 109 handles and grips
- Two bosses for the host of a server: the Frost Titan and the Mountain Titan, at a fixed place on every map
- Gym with basketball, paintball map and flag arena
- Games: wave survival, horde, size rounds, boss rush, tag, hide and seek, capture the flag, blade fights, dodgeball, paintball
- Races with your own checkpoints
- Sounds

It has the same number as the PC mod with the same games, because players check each other's version. Quest and PC players with 1.26.0 can play together
if they are in the same room.

Not the same as on PC: no flames and sparks around the blades, no titan rain, and the game's own spawner goes on during waves.

## Download
**[Download libdoggoleveling.so](../../raw/main/libdoggoleveling.so)** (version 1.26.1, test version)

## The leaderboard
Kills with the boomerang, the thunder spears or fighting perks do **not** count for the leaderboard. All other kills do.
This works with Treyo's LeaderboardRedirector 1.0.0 and with the game's own total. The Settings page shows if your kills count right now.
With a leaderboard mod it doesn't know, the weapons and fighting perks stay off.
Once you have used any of them, kill streaks and clear times are not sent anymore, because those can't be split.

## Install
1. Install Attack on Quest with [AoQ-Modloader](https://github.com/TreyoDev/AoQ-Modloader/releases/tag/v1.4.0) 1.4.0 or newer. Follow its own steps, and back up your game data first.
2. Start the game once and allow storage access. Close it.
3. Copy `libdoggoleveling.so` to `DCIM/AoQMods/mods/` on the headset, with SideQuest or a USB cable.
4. Start the game.

## Use
- Hold **X** (left controller) for about a second, or press **both sticks** in: open or close the menu
- Or in the loader's own menu: *Mods*, *Configure Mods*, *DoggoLeveling*, switch on **OpenMenu**. There you can also choose another button for the menu,
  and how loud the sounds are
- **Left stick**: left and right for the pages, up and down for the lines. You stand still while the menu is open
- Tap **X**: choose. In Pets, Blades, Capes, Handles and Grips it buys it, uses it, or takes it off
- Boomerang: hold **left stick click** and press **Y**. Thunder spears: hold **left stick click** and press **X**. You can change both in Settings

- Gym: hold a **grip** button near a ball, let go to throw it. Paintball: **right trigger** shoots, **right grip** reloads

A mod that uses the X button too (Levi Grip, for example) reacts at the same time.

## Your save
`DCIM/AoQMods/DoggoLeveling/progress.txt`. It has the same format as `BepInEx/config/DoggoLeveling/progress.txt` of the PC mod, so you can
copy it from one to the other while the game is closed. Keep a copy of the old one.

## If it doesn't work
Send `DCIM/AoQMods/DoggoLeveling/log.txt`. It says what was found and what wasn't, if the X button was seen, and if the menu opened.
No such file: the loader did not start the mod. The loader 1.4.0 is made for the plain game version 0.5.0, not for 0.5.0h. If the game crashes, also send the newest file in `DCIM/AoQMods/logs/`.
To remove the mod, delete `libdoggoleveling.so`.

## Build it yourself
`ndk-build NDK_PROJECT_PATH=. APP_BUILD_SCRIPT=./jni/Android.mk NDK_APPLICATION_MK=./jni/Application.mk`

The files in `tools` make the models, handle patterns and awards from the PC mod.

## Credits
`inlineHook`, `relocate` and `modapi.h` come from AoQ-Modloader by TreyoDev, a fork of beatsaber-hook by jakibaki.
The hook code is Android-Inline-Hook by ele7enxxh.
