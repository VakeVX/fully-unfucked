# Fully Unfucked

**Fix per la missione duplicata Fully Catered (Servizio catering)**: salva le partite bloccate al Capitolo 4, con un
tasto.

[English](README.md)

**Sei nel posto giusto se:** Servizio catering compare due volte nell'elenco missioni · i camion del catering non
hanno il blip · spawnano due camion compenetrati · il gioco crasha al checkpoint della missione · la missione
resta su "riprova più tardi" · hai fatto Close Surveillance e Delivery Method prima di Fully Catered e ora la
storia non va avanti.

Non devi tornare a un salvataggio precedente.

## Come si usa

Ti servono un salvataggio della storia della **build 1.0.2.1** e
[ViceHook](https://github.com/0x000NULL/vicehook/releases/latest) 0.10.0 o successivo, oppure VISE 0.7.0 o successivo,
che ha il suo. Se usi un mod menu, quasi certamente ne hai già uno. La mod è un solo file e non le serve altro.

1. Scarica `FullyUnfucked.asi` dall'[ultima release](../../releases/latest) e mettilo **nella cartella dove hai le altre
   mod `.asi`**, di solito `mods`.
2. Avvia il gioco e carica il salvataggio rotto. **Resta in free roam, lontano dai camion.** Dopo circa 20 secondi un
   suggerimento (in inglese) dice che la missione è duplicata. Non serve aspettarlo.
3. Premi **Pag su** e aspetta, al massimo un minuto. Quando compare **FIXED**, salva su uno **slot nuovo** dal menu di pausa.

**Pag giù** chiude qualsiasi messaggio. Spariscono comunque da soli.

Poi vai avanti: **Team Building**, **Headliners**, **VCIA Takedown**. Ora puoi cancellare `FullyUnfucked.asi` oppure
lasciarlo: su un salvataggio sano non fa niente.

**Funziona allo stesso modo su Windows e Linux, con qualsiasi layer di compatibilità che riesca a eseguire ViceHook o VISE.**
Alcuni non possono: [docs/compatibility.md](docs/compatibility.md) (in inglese) spiega come capirlo e cosa fare.

## Se qualcosa va storto

| Il messaggio | Cosa fare |
|---|---|
| Nessun messaggio | Cerca `FullyUnfucked-report.txt` accanto alla mod. Se non c'è, la mod non è partita: [vedi qui](docs/compatibility.md#it-doesnt-start). Se c'è, spiega il motivo. |
| This save doesn't have the bug | Qui non c'è niente da riparare. Controlla di aver caricato il salvataggio giusto. |
| A mission is running | Finisci o abbandona la missione, torna in free roam e premi di nuovo Pag su. |
| The fix was refused, nothing changed | Aspetta qualche secondo e premi di nuovo Pag su. |
| Couldn't confirm it. Do NOT save | Ricarica il salvataggio. Se non hai salvato, su disco non è cambiato niente. |
| Duplicated in a way never tested | La mod non lo tocca. Apri una issue. |

Nella issue incolla il testo di `FullyUnfucked-report.txt`. Non allegare mai un salvataggio.

## È sicura?

- **Prima chiede.** Finché non premi il tasto, si limita a leggere lo stato della storia.
- **Tocca una sola missione**, e solo se vede esattamente il duplicato noto.
- **Controlla il risultato.** Dice FIXED solo dopo aver visto sparire tutte e due le copie. Nel frattempo
  l'autosalvataggio del gioco aspetta.
- **Il vecchio salvataggio resta com'era**, se salvi su uno slot nuovo. Una copia della cartella dei salvataggi resta
  comunque una buona idea.
- **Si può leggere tutta.** La logica è un solo file breve, [src/unfuck.h](src/unfuck.h). Non c'è codice di rete e
  l'unico file che scrive è il report. Le release le compila la CI da questo sorgente, con il loro SHA-256, oppure la
  compili tu con `build.bat`. Non è firmata, quindi un antivirus potrebbe chiedere conferma.

Il fix in sé è confermato su una sola partita: sono arrivate Team Building, Headliners e VCIA Takedown, e la storia è
andata avanti normalmente. Se funziona o non funziona anche per te, apri una issue.

## Cosa non fa

- La missione viene chiusa senza giocarla, quindi non ricevi quello che il suo script ti avrebbe dato.
- Nell'elenco missioni può restare una riga di Fully Catered. È innocua: la toglie lo strumento offline della
  [1.0.0](../../tree/v1.0.0#3-tidy-the-mission-list-optional) (in inglese).
- Non copre altre missioni duplicate.

Approfondimenti (in inglese): [compatibilità](docs/compatibility.md) · [come funziona](docs/how-it-works.md) ·
[note legali](LEGAL.md). Licenza: GPL-3.0-or-later, vedi [LICENSE](LICENSE).
