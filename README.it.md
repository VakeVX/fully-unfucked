# Fully Unfucked

**Fix per la missione duplicata Servizio catering (Fully Catered).** Se la missione compare due volte nell'elenco e la
storia è bloccata al Capitolo 4, questa mod ripara il salvataggio che hai. È un solo file, e basta un tasto.

[English](README.md)

## È il tuo problema?

- Servizio catering compare due volte nell'elenco delle missioni.
- I camion del catering non hanno il blip.
- Compaiono camion uno dentro l'altro.
- Il gioco crasha al checkpoint finale.

Succede se fai sia **Close Surveillance** sia **Delivery Method** prima di Servizio catering. A quel punto la missione è
attiva due volte e la storia non va avanti.

## Cosa ti serve

- **La build 1.0.2.1 del gioco.**
- **[ViceHook](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/install.md) 0.10.0 o successivo, oppure
  [VISE](https://github.com/letilav0/VISE#install-30-seconds) 0.7.0 o successivo.**
Non installarli tutti e due.

La mod dovrebbe funzionare su Windows e Linux, ovunque funzionino ViceHook o VISE.

## Ripara il salvataggio
**Effettua un backup dei tuoi salvataggi prima di procedere!**

1. Scarica `FullyUnfucked.asi` dall'[ultima release](../../releases/latest).
2. Chiudi il gioco e metti il file nella cartella delle altre mod `.asi`, di solito `mods`.
3. Avvia il gioco e carica il salvataggio rotto. **Resta in free roam, lontano dai camion del catering.**
4. Dopo circa 20 secondi un messaggio conferma la presenza del problema. Premi **Pag su** mentre è sullo schermo.
5. Aspetta **FIXED**. Può volerci fino a un minuto. Nel frattempo non salvare, non caricare e non avviare missioni.
6. Salva su uno **slot nuovo** dal menu di pausa.
7. Puoi cancellare `FullyUnfucked.asi` o lasciarlo dov'è. Su un salvataggio sano non fa niente da solo.

La proposta compare da sola una volta e sparisce dopo 20 secondi. Se l'hai persa o non ha funzionato, premi Pag giù per far ricomparire il messaggio.

## Cosa significano i messaggi

| Messaggio | Cosa fare |
|---|---|
| Fully Catered is duplicated in this save | È la proposta: la missione è duplicata. Premi Pag su per avviare il fix.|
| FIXED | Riparato. Salva su uno slot nuovo dal menu di pausa. |
| This save doesn't have the Fully Catered bug | Niente da riparare. Controlla di aver caricato il salvataggio giusto. |
| A mission is running. Fully Catered is duplicated in this save | La missione è duplicata, ma ne hai un'altra in corso. Finiscila o abbandonala, poi premi Pag giù. |
| The fix didn't start and nothing changed | Il fix non è partito e non è cambiato niente. Premi Pag giù, poi Pag su sulla proposta. Se ricapita, chiudi il gioco, riavvialo e carica per primo il salvataggio rotto. Se la mod conosce il motivo, è nel messaggio. |
| This save doesn't have the duplicate now | Il duplicato non c'è più. Durante il controllo, però, lo schermo si è oscurato o la storia è cambiata molto, e la mod non sa se questo è ancora lo stesso salvataggio. Se non ne hai caricato un altro, è riparato: salva su uno slot nuovo. |
| The fix ran but I couldn't confirm it. Do NOT save | Non salvare. Chiudi il gioco, riavvialo e carica il tuo salvataggio. Finché non lo chiudi, la mod blocca l'autosalvataggio, se ci riesce, e ripete l'avviso ogni minuto. Se il messaggio dice che il gioco potrebbe aver già salvato da solo, non caricare il salvataggio automatico. Se ricapita, apri una issue. |
| Fully Catered is duplicated in a way this fix was never tested on | È duplicata in un modo mai provato, e la mod non tocca questo salvataggio. Apri una issue. |
| I can't read the story | La mod non riesce a leggere la storia. Carica un salvataggio della storia, poi premi Pag giù. Se ne hai già uno caricato, apri una issue. |
| this ViceHook.dll is too old | Aggiorna ViceHook alla 0.10.0 o successiva, oppure VISE alla 0.7.0 o successiva. |
| Nessun messaggio | Aspetta che il gioco sia avviato da un minuto, poi premi Pag giù. Ancora niente? [Scopri perché](docs/compatibility.md#it-doesnt-start) (in inglese). |

## È sicura?

- **Prima chiede.** Finché non premi Pag su sulla proposta, legge soltanto la storia.
- **Cambia una sola missione**, e solo se trova esattamente il duplicato che conosce.
- **Controlla il risultato.** Dice FIXED solo quando nessuna copia della missione è più attiva. Mentre lavora, blocca
  l'autosalvataggio del gioco, se ViceHook o VISE glielo permettono.
- **Il vecchio salvataggio resta com'era**, se salvi su uno slot nuovo. Dalla versione 0.31.0, inoltre, ViceHook può
  [conservare copie dei salvataggi](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/files-and-logs.md#copies-of-your-saves)
  (in inglese).
- **Si può leggere tutta.** La logica è un solo file, [src/unfuck.h](src/unfuck.h). La mod non ha codice di rete, e
  l'unico file che scrive è il suo report. Ogni release viene compilata su GitHub da questo sorgente e ha il suo
  SHA-256, oppure puoi compilarla tu con `build.bat`. Non è firmata, quindi un antivirus potrebbe chiedere conferma.


## Cosa non fa

- **La missione non la giochi.** Risulta completata, quindi non ricevi quello che il suo script ti avrebbe dato durante
  la missione (soldi, ecc.).
- **Nell'elenco può restare una riga di Fully Catered.** È innocua. Lo strumento offline della
  [1.0.0](../../tree/v1.0.0#3-tidy-the-mission-list-optional) (in inglese) può toglierla, ma richiede Python e un po' di
  preparazione.
- **Non ripara altre missioni duplicate** (per ora, apri una issue se ne conosci altre).


## Altro

- [Installazione e compatibilità](docs/compatibility.md): dove va il file, cosa fare se non succede niente, Linux, e che
  cosa è stato provato.
- [Come funziona](docs/how-it-works.md): il bug, il fix, i tentativi falliti e come farlo a mano.
- [Novità di ogni versione](CHANGELOG.md)
- [Note legali](LEGAL.md): è un progetto amatoriale non ufficiale e non contiene niente del gioco, né file, né codice,
  né asset, né chiavi di cifratura.

I comandi `flow` e la ricerca che c'è dietro sono di Ethan Aldrich, autore di
[ViceHook](https://github.com/0x000NULL/vicehook) (MIT). Con VISE, la mod usa i native della storia di
[VISE](https://github.com/letilav0/VISE) (MIT), di letilav0.

Licenza: GPL-3.0-or-later, vedi [LICENSE](LICENSE).
