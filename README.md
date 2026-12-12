# Musictify (Geode Mod)

A Spotify-style custom music player for **Geometry Dash** (Geode). Musictify plays music files you provide in the menu, loading screen, pause menu, and level-building canvas. It is an independent mod and is not affiliated with Spotify.

---

## Features
- **Automatic Menu Music:** The newest supported track starts when the Main Menu opens and continues through the level loading screen, stopping when gameplay begins.
- **Gameplay Audio:** Custom music stops when a level starts or resumes and starts again in the pause menu.
- **Menu & Pause Screen Controls:** Access the player from both the Main Menu and the in-level Pause Menu.
- **Create Mode:** A draggable, translucent music-note icon appears only on the active level-building canvas—not the level selection screen or gameplay levels. It opens the translucent player overlay, and its position is saved. Pausing a level starts the selected custom track when pause autoplay is enabled; Stop/Play can override it.
- **Ranked Playlist:** The player shows up to 100 tracks, ranked newest-first with **#1** at the top. Click any track to play it; the currently playing track glows green. The **Previous** button returns through your play history, while **Next Up** moves toward higher-ranked (newer) tracks.
- **Track Details:** Each playlist row has an information button beside its rank. Open it to see the track title, filename, format, file size, and playlist position.
- **Playback Controls:** The **Play/Stop** toggle is red when stopped and turns green during playback. **Previous**, **Next Up**, and **Add File** complete the control row.
- **Import Music:** **Add File** opens the system file picker and copies a selected `.mp3`, `.ogg`, `.wav`, or `.flac` into the mod's music folder.
- **Music Use Notice:** The **!** button opens a scrollable information panel with music-use guidance and supported file types.
- **Configurable Playback:** Geode settings control autoplay in the menu, pause screen, and editor, whether the editor button appears, and whether tracks loop. Autoplay and editor-button changes apply immediately. The mod requires the **Node IDs** dependency (`geode.node-ids`).

---

## Versioning
- **Major (`X.0.0`):** Large updates with many significant changes (for example, v2.0.0).
- **Minor (`X.Y.0`):** Smaller feature, usability, or branding updates (for example, v2.3.0).
- **Bugfix (`X.Y.Z`):** Fixes and maintenance only (for example, v2.2.1).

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
4. Supported formats are MP3, OGG, WAV, and FLAC. The newest track by file-added time starts automatically on the Main Menu and plays through the loading screen.
5. Tap a ranked track to play it. Use **Previous** to return through play history, **Next Up** to move toward newer tracks, and the red/green **Play/Stop** toggle to control playback. Music stops when gameplay starts or resumes.
