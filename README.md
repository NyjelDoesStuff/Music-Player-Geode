# Custom Music Player (Geode Mod)

A custom music player mod for **Geometry Dash** (Geode) that lets you play your own downloaded `.mp3`, `.ogg`, or `.wav` tracks in the menus and pause screen, while automatically stopping during active gameplay.

---

## Features
- **Menu & Pause Screen Playback:** Access the player from both the Main Menu and the in-level Pause Menu.
- **Gameplay Auto-Stop:** Custom music automatically stops when you start or unpause a level so you can hear the level's actual song.
- **Simple Controls:** Includes **Prev**, **Next**, **Stop** (restores default GD music), and **Reload** buttons to refresh newly added songs without restarting the game.

---

## Requirements
- **Geometry Dash** (v2.2091) with **Geode** installed.
- **Node IDs** mod (`geode.node-ids`) installed in Geode.

---

## How to Install
1. Download the `.geode` file from the **[Releases](https://github.com/NyjelDoesStuff/Music-Player-Geode/releases)** page.
2. Open Geometry Dash via Geode, go to **Geode Settings** (gear icon), and tap **Install Mod From File**.
3. Select `nyjeldoesstuff.menu_music_player.geode` and restart the game.

*(Alternatively, move `nyjeldoesstuff.menu_music_player.geode` manually into `Android/media/com.geode.launcher/game/geode/mods/` on Android.)*

---

## How to Add Your Own Music
1. Launch Geometry Dash once with the mod installed so it automatically creates the music folder.
2. Open your file manager (such as **ZArchiver** on Android) and go to:
   - **Android:** `Android/media/com.geode.launcher/game/geode/config/custom.menu_music_player/music/`
   - **PC (Windows):** `%localappdata%\GeometryDash\geode\config\custom.menu_music_player\music\`
3. Copy or move your `.mp3` files into that `music` folder.
4. In-game, tap the **Music Note button** on the right side of the Main Menu (or left side of the Pause Menu).
5. Tap **Reload** if the game was already open, then tap any song title to start playing!
