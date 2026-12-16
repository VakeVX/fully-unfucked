# Fully Unfucked

**Fix per la missione duplicata Fully Catered (Servizio catering)**: salva le partite bloccate al Capitolo 4.

[English](README.md)

Ripara la missione della storia **Fully Catered** (Capitolo 4) quando viene **duplicata** e non si può più
completare, senza dover tornare a un salvataggio precedente.

**Sei nel posto giusto se:** Servizio catering compare due volte nell'elenco missioni · i camion del catering non
hanno il blip · spawnano due camion compenetrati · il gioco crasha al checkpoint della missione · la missione
resta su "riprova più tardi" · hai fatto Close Surveillance e Delivery Method prima di Fully Catered e ora la
storia non va avanti.

> Fix non ufficiale fatto da fan, solo per i salvataggi della storia della **build 1.0.2.1**. Non contiene file,
> codice, asset o chiavi del gioco. Finora è confermato su una sola partita: dopo il fix sono arrivate regolarmente
> Team Building, Headliners e VCIA Takedown, e la storia è andata avanti normalmente. Se funziona o non funziona
> anche per te, apri una issue. Prima di contribuire leggi [LEGAL.md](LEGAL.md).

## Sintomi

- Fully Catered compare **due volte** nell'elenco missioni.
- I camion del catering **non hanno il blip** sulla mappa.
- Toccando un camion non segnato ne compaiono **due compenetrati**.
- Il gioco **crasha** al checkpoint della missione, oppure la missione passa in "riprova più tardi".
- La missione è obbligatoria, quindi la storia non può andare avanti.

## Causa

Fully Catered ha più varianti, una per ogni missione da cui ci si può arrivare. Se giochi **sia Close Surveillance
sia Delivery Method** prima di Fully Catered, il flusso della storia attiva **due varianti contemporaneamente**
(`D9573744` e `BF3459D5`). Tutte e due registrano camion e checkpoint, ed entrano in conflitto.

Modificare il salvataggio offline non basta: quando il salvataggio viene caricato, il gioco riattiva la seconda
variante. Funziona invece chiudere una variante **dal vivo, in gioco**, come fa la fine di una missione. A quel
punto è la storia stessa a chiudere l'altra variante. I dettagli e i tentativi falliti sono in
[docs/how-it-works.md](docs/how-it-works.md).

## 1. Controlla il salvataggio (facoltativo, sola lettura)

`unfuck.py check` ti dice se un salvataggio ha il bug. Non scrive mai niente.

Ti servono:
- Python 3.9 o successivo.
- [Save Garage](https://github.com/NotHGM/save-garage), il cui motore legge i salvataggi, con le dipendenze
  del suo `requirements.txt` installate. Testato con il commit `d0767100`.
- Il file delle chiavi che usa Save Garage: il suo README spiega dove trovarlo. Questo repository non contiene
  chiavi né link a chiavi.

```
python unfuck.py --save-garage C:\tools\save-garage --keys C:\percorso\file-chiavi check "<cartella dei salvataggi>"
```

In alternativa puoi impostare le variabili d'ambiente `SAVE_GARAGE` e `SAVE_KEYS`. Il percorso può essere la
cartella dei salvataggi, una singola cartella `SARCnnnn~...` oppure la sua cartella `vN`.

Codici di uscita: 2 se almeno un salvataggio ha il duplicato, 0 se nessuno lo ha, 1 in caso di errore.

## 2. Il fix (in gioco)

Ti serve [ViceHook](https://github.com/0x000NULL/vicehook) **0.9.1** o successivo (testato con 0.9.1, commit
`baeb45c`). Il lavoro lo fanno i suoi comandi console `flow`.

1. **Fai un backup** di tutta la cartella dei salvataggi.
2. Carica il salvataggio rotto e resta in **free roam**. **Non avviare Fully Catered** e non avvicinarti ai camion.
3. Apri la console di ViceHook e scrivi:
   ```
   flow guid D9573744
   ```
   La riga deve finire con `result 0  listening 1 ...`. Se invece dice `not active`, fermati: il salvataggio è in
   uno stato diverso. Controllalo con `unfuck.py check` oppure apri una issue.
4. Esegui il fix:
   ```
   flow pass D9573744
   ```
5. Aspetta un paio di secondi, poi controlla:
   ```
   flow guid D9573744
   flow guid BF3459D5
   ```
   Tutte e due devono rispondere `is not active`.
6. **Salva su uno slot nuovo**, senza sovrascrivere il vecchio salvataggio.
7. Facoltativo: lancia `unfuck.py check` sul nuovo salvataggio. Deve dire `Fully Catered is done` e
   `Team Building is on offer`.

Da qui si va avanti normalmente: **Team Building**, poi **Headliners**, poi **VCIA Takedown**.

**Sul segno "(error)".** Dopo `flow pass`, ViceHook scrive
`not sent: Discovery bit and stats-bus messages (the content name hash is unknown)`. È previsto. Il pass è riuscito
se riporta che l'handler è tornato e ha messo in coda la porta `0x362E5B2F`. Manca soltanto il bit dell'elenco
missioni, che si sistema con il passo 3, facoltativo.

### Se la console di ViceHook non si apre: FlowFile

`FlowFile.asi`, nella cartella [flowfile/](flowfile/), è un piccolissimo plugin per ViceHook che esegue i comandi
`flow` leggendoli da un file di testo, al posto della console in overlay.

1. Compilalo con `flowfile\build.bat` da "x64 Native Tools Command Prompt for VS". In alternativa scarica
   `FlowFile.asi` da una release: la compila la CI da questo sorgente, insieme al suo SHA-256.
2. Mettilo accanto a `ViceHook.dll`, nella cartella mods che viene caricata, e avvia il gioco. In quella cartella
   compare `flowout.txt`, che deve finire con `FlowFile ready`.
3. Scrivi i comandi del passo 2 in `flowcmd.txt`, nella stessa cartella, uno per riga. FlowFile li esegue entro un
   secondo, aggiunge le risposte in fondo a `flowout.txt` e svuota `flowcmd.txt`.
4. Quando hai finito, togli `FlowFile.asi`.

FlowFile legge solo `flowcmd.txt` e scrive solo `flowout.txt`, nella sua cartella. Chiama soltanto le funzioni
esportate da ViceHook `scriptRegister`, `scriptWait` e `flowRun`. Non contiene codice di rete.

## 3. Ripulire l'elenco missioni (facoltativo)

```
python unfuck.py --save-garage ... --keys ... tidy "<cartella salvataggi>\SARC0012~..." --out C:\unfuck-out
```

Funziona solo su un salvataggio in cui Fully Catered risulta già completata. Modifica **solo** il blocco
dell'elenco missioni: segna come completata la variante chiusa e toglie quella annullata. Scrive una copia, da cui
prendi i file `0` e `1` per sostituirli a quelli del salvataggio, tenendo un backup.

## Cosa non fa

- Non ti dà quello che lo script della missione avrebbe dato giocandola. La storia però prosegue normalmente.
- Non tocca nessun'altra missione e non riporta indietro nulla.
- Non copre altre missioni duplicate.

## Licenza

GPL-3.0-or-later. Vedi [LICENSE](LICENSE) e [LEGAL.md](LEGAL.md).
