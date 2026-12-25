<p align="center"><img src="docs/logo.png" alt="Gekido Collection" width="640"></p>

<p align="center"><b>Gekido: Urban Fighters (PlayStation) e Gekido Advance: Kintaro's Revenge (Game Boy Advance), nativi su Windows.</b><br>
I due picchiaduro a scorrimento dello studio italiano NAPS team, ricompilati staticamente, con un solo launcher, gli extra e il gioco online.<br>
Servono le tue copie: in questa repository e nelle release non ci sono dati né codice dei giochi.</p>

<p align="center"><a href="README.md">Read in English</a></p>

![Il launcher della collection](docs/screens/launcher.jpg)

| | |
|:-:|:-:|
| ![Gekido: Urban Fighters nella cornice TV](docs/screens/ps1.jpg) | ![La schermata del titolo](docs/screens/ps1_title.jpg) |
| ![Gekido Advance nella cornice console](docs/screens/gba.jpg) | ![La Storia, uno degli extra](docs/screens/history.jpg) |

<p align="center"><a href="https://www.paypal.com/donate?business=9AU7V4X7P2UEN&no_recurring=0&currency_code=EUR&item_name=To+support+more+projects+and+development+costs.+Anything+helps%2C+even+a+coffee%21+Thanks+from+the+bottom+of+my+heart%21"><img src="https://www.paypalobjects.com/en_US/IT/i/btn/btn_donateCC_LG.gif" alt="Donate with PayPal"></a><br>
<i>Ti piace? Sostieni lo sviluppo di questo e dei progetti futuri con una donazione, anche solo un caffè ☕ Grazie di cuore ❤️</i></p>

## Cos'è

I due giochi sono **ricompilati staticamente**: il loro codice macchina viene tradotto in C e compilato in un programma nativo per PC, senza emulatore. Il gioco PlayStation si basa su [PSXRecomp](https://github.com/mstan/psxrecomp), quello Game Boy Advance su [gbarecomp](https://github.com/mstan/gbarecomp), con il launcher [recomp-ui](https://github.com/mstan/recomp-ui).

La traduzione avviene **sul tuo PC, dal tuo disco e dal dump della tua cartuccia**: il setup scarica strumenti e sorgenti, ricompila i due giochi e li installa. Per questo la repository contiene solo il nostro codice e nessuna parte dei giochi.

## Cosa c'è

- **Un launcher per la collection** nello stile del logo originale: i due giochi, la tua immagine di copertina, stato, ultima partita, mod attive; tastiera, mouse o pad.
- **Gekido: Urban Fighters** (PAL, multilingua, SLES-01241)
  - fino a quattro giocatori sullo stesso PC e **gioco online (sperimentale)**: ospita una partita o unisciti, in LAN o via internet;
  - lingua preimpostata e salto dell'introduzione;
  - trucchi: lottatori segreti, tutte le modalità, energia, vite, continue e tempo infiniti;
  - una **cornice TV** anni '90 intorno all'immagine 4:3 (si può spegnere).
- **Gekido Advance: Kintaro's Revenge** (Europa)
  - modelli di colore, filtri HQx e scanline;
  - una **cornice console** con il gioco a 4x pixel-perfect (si può spegnere);
  - funziona con il BIOS GBA open source di Normmatt, che il setup può scaricare per te.
- **Omake**, come gli extra dei porting PlayStation giapponesi anni '90:
  - **Storia**: NAPS team, i due giochi, i Gekido mai usciti, i segreti per sbloccare tutto;
  - **Galleria**: le tue immagini delle tue copie (copertina, retro, disco), scelte nel setup;
  - **Jukebox**: le tracce audio CD del tuo disco.
- Interfaccia in **italiano e inglese**.

## Come giocare

1. Scarica l'[ultima release](../../releases) ed estraila.
2. Avvia **GekidoCollection-Setup.exe** e scegli:
   - il `.cue` del tuo disco di *Gekido: Urban Fighters* (BIN/CUE, l'edizione europea PAL SLES-01241, 7 tracce);
   - la ROM di *Gekido Advance: Kintaro's Revenge* (edizione europea);
   - un BIOS GBA: quello open source (pulsante **Scarica**) o il tuo originale;
   - se vuoi, una cartella con le tue immagini delle tue copie (foto o scansioni di copertina, retro e disco), per il launcher e la galleria.
   Puoi installare anche un solo gioco e aggiungere l'altro in seguito.
3. Crea o scegli la cartella dove installare (la collection va direttamente lì dentro, e potrai rinominarla o spostarla in seguito) e premi **INSTALLA**. La prima volta il setup scarica un MSYS2 portatile con gli strumenti di compilazione e ricompila i giochi: circa 3 GB e 30-60 minuti, a seconda del PC. Niente viene installato fuori dalla cartella che scegli.
4. Avvia la **Gekido Collection** dal collegamento sul desktop.

Per aggiornare o riparare usa **Aggiorna / ripara** nel launcher. Per disinstallare, cancella la cartella.

Il setup verifica i tuoi file con dump noti (Redump per il disco). Le copertine sono facoltative e solo tue: foto o scansioni delle tue copie, da una cartella che scegli nel setup. Non viene scaricato altro.

## Gioco online

Il gioco online è **sperimentale**. Ognuno gioca con la propria copia originale, installata con la stessa versione della Gekido Collection: le build fatte dallo stesso disco con la stessa versione si riconoscono tra loro, non serve condividere file. Il netplay PlayStation è quello di PSXRecomp, con il suo server lobby.

## La repository

| Cartella | |
|---|---|
| `setup/` | l'installer (SDL2) e `build_all.sh`, la compilazione che gira nell'MSYS2 portatile |
| `launcher/` | il launcher della collection e i suoi extra |
| `games/ps1/` | il progetto Gekido: Urban Fighters per PSXRecomp: configurazione, mod, patch |
| `games/gba/` | il progetto Gekido Advance per gbarecomp |
| `extras/` | i testi della Storia (nostri, con le fonti) |
| `art/` | logo, icone e cornici, fatti da zero (script inclusi) |

I motori sono sottomoduli git fissati alla versione con cui questa release è stata provata; il setup applica le nostre patch (`games/*/patches`) al momento della compilazione. `games/ps1/generated/` non è nella repository: è il gioco stesso, e il setup lo crea dal tuo disco.

Per compilare setup e launcher: `make windows` (mingw-w64, pacchetto SDL2 mingw), `make` su Linux.

## Crediti

- **NAPS team** (Fabio Capone, Domenico Barba) per Gekido e Gekido Advance.
- **PSXRecomp**, **gbarecomp** e **recomp-ui** di Matthew Stanley e collaboratori ([mstan](https://github.com/mstan), [RetroPortingToolKit](https://github.com/RetroPortingToolKit)).
- Il BIOS GBA open source di **Normmatt**, distribuito da [gdkGBA](https://github.com/jakibaki/gdkGBA).
- Font: Barlow, Teko, Russo One, Dela Gothic One (SIL Open Font License).

## Altri progetti dello stesso autore

* **[SSF2T DOS Edition Remastered](https://github.com/kingpinzero/SSF2T-DOS-Edition-Remastered)**: il dimenticato *Super Street Fighter II Turbo* per PC CD-ROM del 1995, nativo su Windows
* **[Pray for Death: Dead Again](https://github.com/kingpinzero/DEADAGAIN)**: il picchiaduro DOS del 1996, ricompilato staticamente per Windows e Linux
* **[Fightin' Spirit CD32 Remaster](https://github.com/kingpinzero/Fightin-Spirit-Perpetual-Craze)**: il picchiaduro italiano di culto di Light Shock, nativo su Windows e Linux
* **[TOTO: Prism Arts Rally Collection](https://github.com/kingpinzero/TOTO)**: *Rally de Africa* e *Rally de Europe* (PS1), ricompilati per Windows
* **[KZ Release Tracker](https://github.com/kingpinzero/kz-release-tracker)**: una piccola app per Windows che segue le ultime release dei progetti che ti interessano
* **[Dogana](https://github.com/kingpinzero/Dogana)**: una piccola app per Windows che controlla un file scaricato prima di aprirlo, con VirusTotal e i cataloghi No-Intro e Redump

## Licenza

Il nostro codice (setup, launcher, file dei progetti, patch, grafica) è sotto licenza MIT. I motori mantengono le loro licenze: PSXRecomp e gbarecomp sono sotto PolyForm Noncommercial License 1.0.0, recomp-ui sotto MIT. Gekido e Gekido Advance appartengono ai rispettivi proprietari; questo progetto non è affiliato con loro.
