# Fully Unfucked

**Fix per la missione duplicata Servizio catering (Fully Catered).** Se la missione compare due volte nell'elenco e la
storia è bloccata al Capitolo 4, questa mod ripara il salvataggio che hai. È un solo file, non devi premere niente, e
poi puoi giocare la missione.

**Usi VISE?** Questa versione funziona solo con ViceHook. Scarica invece la [2.1.0](../../releases/tag/v2.1.0) e segui
[le sue istruzioni](../../blob/v2.1.0/README.it.md#ripara-il-salvataggio) dal punto 2. Ripara il salvataggio, ma la
missione non la giochi.

[English](README.md)

## È il tuo problema?

- Servizio catering compare due volte nell'elenco delle missioni.
- I camion del catering non hanno il blip.
- Compaiono camion uno dentro l'altro.
- Il gioco crasha al checkpoint finale.

Può succedere se fai sia **Close Surveillance** sia **Delivery Method** prima di Servizio catering. A quel punto la
missione è attiva due volte e la storia non va avanti.

## Cosa ti serve

- **La build 1.0.2.1 del gioco.**
- **[ViceHook](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/install.md) 0.10.0 o successivo.**
Non installarlo insieme a VISE.

La mod dovrebbe funzionare su Windows e Linux, ovunque funzioni ViceHook.

## Ripara il salvataggio
**Effettua un backup dei tuoi salvataggi prima di procedere!**

1. Scarica `FullyUnfucked.asi` dall'[ultima release](../../releases/latest).
2. Chiudi il gioco e metti il file nella cartella delle altre mod `.asi`, di solito `mods`.
3. Avvia il gioco e carica il salvataggio rotto. **Resta in free roam, lontano dai camion del catering.**
4. Aspetta **FIXED**. Può volerci fino a un minuto. Nel frattempo non salvare, non caricare e non avviare missioni.
5. Salva su uno **slot nuovo** dal menu di pausa.
6. Puoi cancellare `FullyUnfucked.asi` o lasciarlo dov'è. Su un salvataggio sano non fa niente da solo.

FIXED sparisce dopo 20 secondi. Se l'hai perso, guarda in `FullyUnfucked-report.txt`, accanto alla mod.

## Cosa significano i messaggi

| Messaggio | Cosa fare |
|---|---|
| FIXED | Riparato. Salva su uno slot nuovo dal menu di pausa. |
| Fully Catered is duplicated in this save, and I couldn't fix it | Non salvare. Chiudi il gioco, riavvialo e carica il tuo salvataggio. Finché non lo chiudi, la mod blocca l'autosalvataggio, se ci riesce, e ripete l'avviso ogni due minuti. Se ricapita, apri una issue. |
| Fully Catered is duplicated in this save. This version needs ViceHook | Usi VISE. Usa la [2.1.0](../../releases/tag/v2.1.0), oppure [carica il salvataggio una volta con ViceHook](docs/compatibility.md#if-you-use-vise) (in inglese). |
| Nessun messaggio | Su un salvataggio sano è normale. Controlla di aver caricato il salvataggio giusto. Se hai un'altra missione in corso, finiscila o abbandonala, poi aspetta un minuto. Ancora niente? [Scopri perché](docs/compatibility.md#it-doesnt-start) (in inglese). |

## È sicura?

- **Non chiede.** Se trova il duplicato, lo ripara subito. Su un salvataggio sano legge soltanto la storia.
- **Cambia una sola missione**, e solo se trova esattamente il duplicato che conosce.
- **Controlla il risultato.** Dice FIXED solo quando la copia di troppo è sparita da cinque secondi. Mentre lavora, blocca
  l'autosalvataggio del gioco, se ViceHook glielo permette.
- **Il vecchio salvataggio resta com'era**, se salvi su uno slot nuovo. Dalla versione 0.31.0, inoltre, ViceHook può
  [conservare copie dei salvataggi](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/files-and-logs.md#copies-of-your-saves)
  (in inglese).
- **Si può leggere tutta.** La logica è un solo file, [src/unfuck.h](src/unfuck.h). La mod non ha codice di rete, e
  l'unico file che scrive è il suo report. Ogni release viene compilata su GitHub da questo sorgente e ha il suo
  SHA-256, oppure puoi compilarla tu con `build.bat`. Non è firmata, quindi un antivirus potrebbe chiedere conferma.


## Cosa non fa

- **Non ripara altre missioni duplicate** (per ora, apri una issue se ne conosci altre).


## Altro

- [Installazione e compatibilità](docs/compatibility.md): dove va il file, cosa fare se non succede niente, Linux, e che
  cosa è stato provato.
- [Come funziona](docs/how-it-works.md): il bug, il fix, i tentativi falliti e come farlo a mano.
- [Novità di ogni versione](CHANGELOG.md)
- [Note legali](LEGAL.md): è un progetto amatoriale non ufficiale e non contiene niente del gioco, né file, né codice,
  né asset, né chiavi di cifratura.

I comandi `flow` e la ricerca che c'è dietro sono di Ethan Aldrich, autore di
[ViceHook](https://github.com/0x000NULL/vicehook) (MIT).

Licenza: GPL-3.0-or-later, vedi [LICENSE](LICENSE).
