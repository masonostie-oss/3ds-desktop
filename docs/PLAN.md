# Build plan (draft, 2027-01-01)

A proposal by Claude for Mason to change. Nothing here is tested on hardware.

## Layers
1. **Platform** (3DS only, libctru): screens, input, audio, files, network, camera.
2. **System**: drawing (citro2d), windows, top menu bar, bottom-screen deck (keyboard, trackpad, Spaces), settings, safe saves, notifications.
3. **App interface**: every app plugs in the same way; no app special cases in the system. Each app declares its window, menus, bottom-screen controls, file types it opens, and actions PopPol may call.
4. **Apps**: Files, Notebook, Theater, Arcade, Code, Web, Paint, Music, utilities.
5. **PopPol**: uses app actions; conversation, web lookup, game mode.
6. **PC tools**: OWL Converter (video and other formats), story and art packing.

## Order
| Step | Builds | Done when |
|---|---|---|
| 0. Hardware tests | screens, 3D, touch, memory, video, HTTPS | numbers measured on the XL |
| 1. Shell | windows, menu bar, keyboard, Spaces | two windows usable |
| 2. Core apps | Files, Notebook, zip | daily file work works |
| 3. Play and media | Arcade, Theater, OWL Converter | a converted video plays |
| 4. PopPol | actions, multi-turn, web lookup | follow-ups like "zip those" work |
| 5. Extras | Code, Web, Paint, Music | |
| 6. PopPol adventure | game mode | one short world can be finished |

## PopPol adventure (game mode)
- PopPol is the dungeon master in a choose-your-own-adventure that can run on and on.
- The **game engine** owns the facts: world map from a seed, inventory, health, dice, quests, final boss, save file. PopPol only narrates them, so the story cannot forget or contradict the world.
- Inspiration: Voxel X's lands, creatures and items, in place of Minecraft's.
- Pictures: made on the PC and packed as small images; not generated on the 3DS.
- Text first from hand-written pieces; a tiny story model only if hardware tests allow.

## Web answers
Mason would like AI-style search answers. Needs a search service that returns them to a simple client: which one, its cost, its key handling and HTTPS on the 3DS are all unchecked. Always show the source; AI answers can be wrong. Fall back to normal results.

## Feeling connected to DSi Desktop (proposed)
- **Family look and sound:** same Ostie Works theme, startup tunes, pointers and PopPol face, drawn a generation up.
- **Same habits:** menus, Spaces, Trash and file folders work the way they do on DSi.
- **Send between them over Wi-Fi:** DSi Desktop already has File Transfer (a small web server on the DSi). The 3DS can be a client of it, so this needs little or no new DSi code.
- **Carry yourself over:** import notes, Spaces and PopPol's facts and owner files.

## Voxel X
- Multiplayer does **not** exist yet. The change log plans two-player co-op for 5.0 "Signal".
- The DSi build should run on the 3DS through TWiLight Menu++ (untested here).
- A native 3DS version, or DSi-to-3DS co-op, is a Voxel X project question, not decided.

## OWL Converter lives in Studio X (Mason's idea, 2027-01-01)
- A Convert tab in Studio-X.exe instead of a separate converter .exe: drop files in, pick the SD card.
- Covers Theater video, adventure-mode pictures and story files.
- Video conversion would likely use ffmpeg, bundled or alongside (check its license terms before shipping).
- Possible later: Studio X previews the 3DS desktop. It would need a new 3DS stand-in layer; today it stands in for a DSi.
