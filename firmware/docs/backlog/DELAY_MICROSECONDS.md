# FW-TIM-US-01 — attesa breve `delayMicroseconds()`

**Stato: da progettare; fattibilità e prestazioni non dimostrate.**
Richiesta di Andrea: prevedere `delayMicroseconds()` con errore massimo di
**100 ns su un'attesa richiesta di 1 µs**, quindi valutare se ridurlo ancora,
anche attraverso una diversa architettura. È un obiettivo nuovo e separato
[dal timer attuale](TIMER_100US_FOLLOWUP.md): non aggiunge una condizione alla
checklist fissa di qualifica USB/rete e non interrompe la sua ottimizzazione.

## Contratto da definire prima dell'implementazione

- Rendere disponibile la primitiva al programma utente e definire il suo
  collegamento con Flow, API e VM. Non cambiare silenziosamente la semantica
  dell'attuale `wait_us`, che sospende il programma.
- Per 1 µs, obiettivo di errore assoluto massimo 100 ns. Conservando il
  requisito esistente di nessuna ripresa anticipata, l'intervallo desiderato
  è **1,000–1,100 µs**, non una media entro tale intervallo.
- Concordare precisamente ingresso e uscita del contratto. La misura deve
  comprendere il ritorno alla prima istruzione utente successiva; cronometrare
  soltanto il ciclo interno di attesa non dimostra la precisione dell'API.
  Dichiarare separatamente l'eventuale preparazione/decodifica precedente.
- Definire intervallo supportato, comportamento per zero e valori non validi,
  overflow e relazione con le attese cedenti da microsecondi e millisecondi.
- Dichiarare se una breve attesa occupa il task VM e per quanto tempo può
  ritardare gli altri programmi. Non trasformare tutte le attese in polling.
- Specificare clock, carico e interferenze ammessi. Un risultato senza
  interrupt non costituisce una garanzia con interrupt e radio attivi.

## Alternative da confrontare

1. Attesa breve contando i cicli della CPU, con percorso critico e dati in
   memoria interna, errore di ingresso/uscita misurato e clock verificato.
2. Percorso dedicato della VM con costo limitato e compensazione soltanto
   degli overhead effettivamente misurati. Nessun anticipo nascosto.
3. Meccanismo hardware per fronti, impulsi e sequenze che richiedono
   temporizzazione deterministica. Distinguere questa funzione da un'attesa
   generica fra due istruzioni arbitrarie del programma.

Non disabilitare watchdog, protezioni, servizi o interrupt necessari per
promuovere il risultato. Una modifica dell'architettura deve avere un piano
esplicito con proprietà dei dati, contesti, risorse, compatibilità, rischi e
ripristino; il ticket non autorizza da solo tale implementazione.

## Prove e criteri di accettazione

- Misurare prima il costo minimo del percorso completo e la sua variabilità.
  Se il target non è dimostrabile, registrare il limite osservato e le cause;
  non dichiarare l'API precisa a 100 ns sulla base della risoluzione del timer.
- La sola API dell'orologio a risoluzione di 1 µs è insufficiente per verificare
  100 ns. Usare contatori di cicli calibrati e una verifica fisica indipendente
  con strumentazione di risoluzione e accuratezza adeguate. Quantificare il
  costo dei marcatori e l'incertezza della misura.
- Rilevare numero di prove, minimo, media, massimo, anticipi e distribuzione
  degli errori. Conservare tutti i campioni, inclusi avvio e interferenze.
- Confrontare assenza di carico e carichi dichiarati: altri programmi VM,
  manutenzione, radio, acquisizioni e operazioni flash pertinenti. Una prova
  favorevole di un minuto non è un limite worst case universale.
- Nessuna perdita di istruzioni, eventi, campioni o comandi; capacità,
  frequenze, stack allocati e protezioni esistenti conservati. Misurare CPU,
  RAM e latenza degli altri servizi.
- Collegare gli esiti a sorgenti, configurazione, BIN, clock e carico. Per
  1 µs il target resta massimo 100 ns, senza ampliarlo per far passare il test.
- Considerare separatamente i futuri 160 MHz e clock adattivo: la conversione
  cicli/tempo e gli eventuali vincoli sul clock richiedono un contratto proprio.

## Decisioni architetturali aperte

Confini temporali dell'API; attesa occupata o cedente; durata massima del
percorso breve; interferenze per cui offrire una garanzia o solo statistiche;
interfaccia VM/Flow e compatibilità; memoria interna necessaria; strumenti
per validare 100 ns; relazione con le primitive hardware già previste.

L'implementazione non è iniziata. Prima si continua il lavoro autorizzato sui
picchi del timer attuale, con obiettivo medio e massimo osservato sotto 10 µs.
