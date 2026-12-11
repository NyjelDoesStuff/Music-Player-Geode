# Musictify (Geode Mod)

A Spotify-style custom music player for **Geometry Dash** (Geode). Musictify plays music files you provide in the menu, loading screen, pause menu, and Create mode. It is an independent mod and is not affiliated with Spotify.

---

## Features
- **Automatic Menu Music:** The first supported track alphabetically starts when the Main Menu opens and loops through the loading screen.
- **Gameplay Audio:** Custom music stops when a level starts or resumes and starts again in the pause menu.
- **Menu & Pause Screen Controls:** Access the player from both the Main Menu and the in-level Pause Menu.
- **Create Mode:** A draggable music-note icon opens a translucent player overlay; its position is saved. Pausing a level automatically starts the selected custom track, and Stop/Play can override it.
- **Playback Controls:** The player has **Stop/Play**, **Prev**, **Next**, and **Add File** buttons in that order. Stop pauses custom playback; Play resumes the selected track.
- **Import Music:** **Add File** opens the system file picker and copies a selected `.mp3`, `.ogg`, or `.wav` into the mod's music folder.
- **Music Use Notice:** The **!** button explains supported formats, local file handling, gameplay behavior, and the need to use music you have permission to play.
- **Configurable Playback:** Geode settings control autoplay in the menu, pause screen, and editor, whether the editor button appears, and whether tracks loop. Autoplay and editor-button changes apply immediately.

---

## Versioning
- **Major (`X.0.0`):** Large updates with many significant changes.
- **Minor (`X.Y.0`):** Smaller feature, usability, or branding updates.
- **Bugfix (`X.Y.Z`):** Fixes and maintenance only.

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
   - **Android:** `Android/media/com.geode.launcher/game/geode/config/nyjeldoesstuff.menu_music_player/music/`
   - **PC (Windows):** `%localappdata%\GeometryDash\geode\config\nyjeldoesstuff.menu_music_player\music\`
3. Either copy music files into that `music` folder or use the player's **Add File** button to import them.
4. The first track (alphabetically) starts automatically on the Main Menu and plays through the loading screen.
5. Tap the **Music Note button** to browse tracks and use the **Stop/Play**, **Prev**, **Next**, and **Add File** controls. Music stops when gameplay starts or resumes.
