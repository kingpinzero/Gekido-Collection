# Setup: idee da studiare (non ancora realizzate)

Annotate il 19/12/2026 su richiesta di Daniele. Solo studio, niente codice per ora.

## 1. Riconoscere gli strumenti già installati

Cosa si può cercare:
- **Un MSYS2 già presente**: `C:\msys64` (percorso standard), la voce "MSYS2" nel registro
  (Uninstall), oppure `bash.exe`/`pacman.exe` nel PATH.
- **L'MSYS2 portatile di un'installazione precedente**: in `_build\msys64` (già fatto).
- **Sorgenti e cache di compilazione** in `_build` (già riusati con AGGIORNA).

Opzioni per un MSYS2 di sistema:
- A. **Usarlo direttamente.** Risparmia circa 1 GB di download, ma `pacman -Syu` aggiorna
  l'MSYS2 dell'utente e ci installa pacchetti: va chiesto in modo esplicito.
- B. **Riusare solo la sua cache dei pacchetti** (`var\cache\pacman\pkg`), copiandola
  nell'MSYS2 portatile. Non tocca niente dell'utente e si scarica molto meno.
  Probabilmente è la scelta migliore come predefinita.

Note:
- git, cmake e python "nativi" di Windows servono a poco: la build gira dentro MSYS2
  MINGW64, e mischiarli è fonte di errori.
- Utile in ogni caso: un controllo iniziale dello **spazio libero** (circa 3 GB) e della
  **connessione**, prima di partire.

## 2. Contatore e tempo stimato

- **Tempo trascorso**: sempre visibile, facile.
- **Avanzamento dentro le fasi**, dai messaggi che gli strumenti stampano già:
  - pacman: `(k/n)` durante download e installazione;
  - cmake/ninja: `[123/456]`, che è un ottimo indicatore per le compilazioni;
  - generate: numero di funzioni o file scritti.
- **Peso delle fasi**: le fasi durano tempi molto diversi (MSYS2 e la compilazione del
  PS1 sono le più lunghe). Si usano pesi misurati sulle mie prove e sulle tue.
- **Stima**: tempo trascorso diviso per l'avanzamento pesato, smussata, mostrata solo
  dopo un paio di minuti e arrotondata ("circa 25 minuti").
- **Seconda volta**: si salvano le durate reali in `_build\installed.ok`, così con
  AGGIORNA la stima è tarata sul PC dell'utente.

## 3. Riga sotto la barra (idea di Daniele)

Oggi sotto la barra scorre l'ultima riga del log: non serve, per quello c'è "Dettagli".
Al suo posto:
- durante l'installazione: tempo trascorso e tempo stimato (es. "12:40 trascorsi - circa 18 minuti alla fine");
- in caso di errore: il messaggio d'errore (come ora);
- il log completo resta solo in "Dettagli" e in `_build\logs\setup.log`.

## Stato (19/12, pomeriggio)
- Fatto: riga sotto la barra con tempo trascorsi/stima; barra proporzionale al tempo
  (contatori di ninja e pacman, @@RANGE dallo script); durate reali salvate in
  _build\timings.txt; controllo dello spazio libero (4 GB prima installazione, 1,5 GB
  aggiornamento); riuso dei pacchetti di un MSYS2 gia' installato (solo copia).

# To-do Collection
- Border automatico per i due giochi (nessuno usa il widescreen). Da decidere il
  contenuto: stile SSF2T / Pray for Death / Fightin' Spirit con info (trucchi,
  segreti, combo) oppure generico (TV anni '90 per il PS1, "console" per il GBA).
  -> Deciso (Daniele): GENERICO. PS1: TV CRT anni '90; GBA: cornice "console"
     generica, coerente con l'icona (nessun marchio). Caricato in automatico.

# Extra = "omake gallery" (decisione Daniele, 19/12)
Come negli omake dei porting PSX giapponesi anni '90 (SNK in particolare):
- Storia: Gekido: Urban Fighters, Gekido Advance e il team di sviluppo (NAPS team).
  Testi nostri, da fonti verificate (ricerca prima di scrivere).
- Galleria: immagini estratte dal disco/ROM dell'utente durante il setup.
- Jukebox: tracce audio CD del disco PS1 (6 su 7) + quanto estraibile dalla ROM GBA.
- Tutto generato sul PC dell'utente dal setup (fase extra); niente nel pacchetto.
- Nel launcher: Galleria / Jukebox / Storia attivi (spenti solo se installato senza extra).

# Launcher della collection (approvato 19/12)
- Schede con info (verificato, ultima partita, mod attive): tenute.
- PS1: "Ospita partita" / "Unisciti" con avviso (sperimentale; ognuno il proprio disco
  e la stessa versione della Collection). Identita' di esecuzione verificata uguale
  tra build Windows e Linux (a4bf2b55...): non serve condividere la cartella.
