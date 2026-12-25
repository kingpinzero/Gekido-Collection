<p align="center"><img src="docs/logo.png" alt="Gekido Collection" width="640"></p>

<p align="center"><b>Gekido: Urban Fighters (PlayStation) and Gekido Advance: Kintaro's Revenge (Game Boy Advance), native on Windows.</b><br>
The two beat 'em ups by Italian studio NAPS team, statically recompiled, with one launcher, extras and online play.<br>
Bring your own copies: no game data or game code is in this repository or in the releases.</p>

<p align="center"><a href="README.it.md">Leggi in italiano</a></p>

![The collection launcher](docs/screens/launcher.jpg)

| | |
|:-:|:-:|
| ![Gekido: Urban Fighters in the TV frame](docs/screens/ps1.jpg) | ![The title screen](docs/screens/ps1_title.jpg) |
| ![Gekido Advance in the console frame](docs/screens/gba.jpg) | ![History, one of the extras](docs/screens/history.jpg) |

<p align="center"><a href="https://www.paypal.com/donate?business=9AU7V4X7P2UEN&no_recurring=0&currency_code=EUR&item_name=To+support+more+projects+and+development+costs.+Anything+helps%2C+even+a+coffee%21+Thanks+from+the+bottom+of+my+heart%21"><img src="https://www.paypalobjects.com/en_US/IT/i/btn/btn_donateCC_LG.gif" alt="Donate with PayPal"></a><br>
<i>Enjoying it? Support the development of this and future projects with a donation, even just a coffee ☕ Thank you from the bottom of my heart ❤️</i></p>

## What it is

Both games are **statically recompiled**: their machine code is translated to C and compiled into a native PC program, no emulator. The PlayStation game is built on [PSXRecomp](https://github.com/mstan/psxrecomp), the Game Boy Advance one on [gbarecomp](https://github.com/mstan/gbarecomp), with the [recomp-ui](https://github.com/mstan/recomp-ui) launcher.

The translation is made **on your PC, from your own disc and cartridge dump**: the setup downloads the tools and the sources, recompiles the two games and installs them. That is why this repository holds only our code and no part of the games.

## Features

- **One collection launcher** in the style of the original logo: both games, your own cover picture, status, last played, active mods; keyboard, mouse or pad.
- **Gekido: Urban Fighters** (PAL, multi-language, SLES-01241)
  - up to four players on one PC, and **online play (experimental)**: host a match or join one, over LAN or the internet;
  - preset language and skip intro;
  - cheats: secret fighters, all modes, infinite energy, lives, continues and time;
  - a 90s **TV frame** around the 4:3 picture (can be switched off).
- **Gekido Advance: Kintaro's Revenge** (Europe)
  - colour models, HQx and scanline filters;
  - a **console frame** with the game at a pixel-perfect 4x (can be switched off);
  - runs on the open-source GBA BIOS by Normmatt, which the setup can download for you.
- **Omake**, like the extras of the 90s Japanese PlayStation ports:
  - **History**: NAPS team, the two games, the Gekido that never came out, the unlock secrets;
  - **Gallery**: your own pictures of your copies (cover, back, disc), picked in the setup;
  - **Jukebox**: the CD audio tracks of your disc.
- **English and Italian** interface.

## How to play

1. Download the [latest release](../../releases) and unpack it.
2. Run **GekidoCollection-Setup.exe** and pick:
   - the `.cue` of your *Gekido: Urban Fighters* disc (BIN/CUE, the European PAL release SLES-01241, 7 tracks);
   - your *Gekido Advance: Kintaro's Revenge* ROM (European release);
   - a GBA BIOS: the open-source one (**Download** button) or your original one;
   - optionally, a folder with your own pictures of your copies (photos or scans of cover, back and disc), for the launcher and the gallery.
   You can install just one of the two games and add the other later.
3. Create or pick the folder to install in (the collection goes right inside it, and you can rename or move it later) and press **INSTALL**. The first time the setup downloads a portable MSYS2 with the build tools and recompiles the games: about 3 GB and 30-60 minutes, depending on the PC. Nothing is installed outside the folder you choose.
4. Start the **Gekido Collection** from the desktop shortcut.

To update or repair, use **Update / repair** in the launcher. To uninstall, delete the folder.

The setup checks your files against known good dumps (Redump for the disc). Covers are optional and only your own: photos or scans of your copies, from a folder you pick in the setup. Nothing else is downloaded.

## Online play

Online play is **experimental**. Everyone plays with their own original copy, installed with the same version of the Gekido Collection: builds made from the same disc with the same version agree with each other, no files need to be shared. The PlayStation netplay comes from PSXRecomp, with its lobby server.

## Repository

| Folder | |
|---|---|
| `setup/` | the installer (SDL2) and `build_all.sh`, the build run in the portable MSYS2 |
| `launcher/` | the collection launcher and its extras |
| `games/ps1/` | the Gekido: Urban Fighters project for PSXRecomp: configuration, mods, patches |
| `games/gba/` | the Gekido Advance project for gbarecomp |
| `extras/` | the History texts (ours, with sources) |
| `art/` | logo, icons and frames, made from scratch (scripts included) |

The engines are git submodules pinned to the version this release was tested with; the setup applies our patches (`games/*/patches`) to them at build time. `games/ps1/generated/` is not tracked: it is the game itself, and the setup makes it from your disc.

Building the setup and the launcher: `make windows` (mingw-w64, SDL2 mingw package), `make` on Linux.

## Credits

- **NAPS team** (Fabio Capone, Domenico Barba) for Gekido and Gekido Advance.
- **PSXRecomp**, **gbarecomp** and **recomp-ui** by Matthew Stanley and contributors ([mstan](https://github.com/mstan), [RetroPortingToolKit](https://github.com/RetroPortingToolKit)).
- The open-source GBA BIOS by **Normmatt**, as distributed by [gdkGBA](https://github.com/jakibaki/gdkGBA).
- Fonts: Barlow, Teko, Russo One, Dela Gothic One (SIL Open Font License).

## More projects by the same author

* **[SSF2T DOS Edition Remastered](https://github.com/kingpinzero/SSF2T-DOS-Edition-Remastered)**: the forgotten 1995 PC CD-ROM *Super Street Fighter II Turbo*, native on Windows
* **[Pray for Death: Dead Again](https://github.com/kingpinzero/DEADAGAIN)**: the 1996 DOS fighting game, statically recompiled for Windows and Linux
* **[Fightin' Spirit CD32 Remaster](https://github.com/kingpinzero/Fightin-Spirit-Perpetual-Craze)**: Light Shock's Italian cult fighter, native on Windows and Linux
* **[TOTO: Prism Arts Rally Collection](https://github.com/kingpinzero/TOTO)**: *Rally de Africa* and *Rally de Europe* (PS1), recompiled for Windows
* **[KZ Release Tracker](https://github.com/kingpinzero/kz-release-tracker)**: a tiny Windows app that follows the latest releases of the projects you care about
* **[Dogana](https://github.com/kingpinzero/Dogana)**: a tiny Windows app that checks a downloaded file before you open it, with VirusTotal and the No-Intro and Redump catalogues

## License

Our code (setup, launcher, project files, patches, art) is under the MIT License. The engines keep their own licenses: PSXRecomp and gbarecomp are under the PolyForm Noncommercial License 1.0.0, recomp-ui under MIT. Gekido and Gekido Advance belong to their owners; this project is not affiliated with them.
