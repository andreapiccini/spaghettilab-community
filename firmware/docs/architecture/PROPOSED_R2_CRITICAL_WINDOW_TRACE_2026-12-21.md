# DEC-R2-CRITICAL-WINDOW-TRACE-20261221 — approvato

## Risultato che motiva la proposta

La sonda syscall approvata è implementata e provata. Due catture18s,1000riprese
valide ciascuna,nessuna pubblicazione incoerente. Nel peggior campione il codice
era fuori da una syscall all’IRQ; l’IRQ osservato non era marcato come armato
per quella specifica attesaPT0. Ready→prima istruzione887/989µs. Ciò non identifica
le operazioni successive all’IRQ né dimostra che nessuna syscall abbia contribuito.
Un solo timerfisico segue la prima scadenza fra contesti: PT0 non marcato armato
non dimostra di per sé un evento perso.
Nessuna causa o modifica funzionale giustificata da questi soli dati.

## Nuova misura proposta

Misurare l’intera finestra fra **scadenza,Ready e prima istruzionePT0**, distinguendo:
1. Fasi del Runtime attraversate e tempo osservato nelle fasi.
2. Frammenti/turni VM di altri contesti: ID,inizio/fine,durata massima e totale.
3. Chiamate di servizio: ID,PCvirtuale,contesto,inizio/fine e durata, prima/dopoReady.

Conservare soltanto riepiloghi limitati per la finestra corrente e quella peggiore,
non un log illimitato. IDdi attesa/generazione e timestamp devono legare tutte le
misure allo stesso campione. Distinguere il timer armato da scadenze recuperate
in software; non attribuire unIRQ precedente a un’altra attesa.

Le fasi e i frammenti contengono le syscall: **non sommare intervalli annidati**
come costi indipendenti. Riportare attesa residua non attribuita e conteggi troncati,
invalidi e annullamenti. Se una fase inizia prima della scadenza, considerare solo
l’intersezione con la finestra; gestire gli intervalli che attraversanoReady.

## Contratti e risorse

Solo diagnostica,nuovo flagdefaultOFF che richiedeR2+deadline_trace e la sonda
syscall. Nessun nuovo messaggioFlow,ISA,memoria persistente o statoautorevole.
Runtime è l’unico proprietario dei riepiloghi; nessun nuovo lavoro nell’ISR.
Scheduler e Interpreter notificano i confini,HAL aggancia i record alla finestra.
Servizi/task/core/priorità,quantum,capacitàD10,clock,frequenze,buffer/stack,
protezione/heartbeat/watchdog e sicurezza restano invariati.

Moduli/file: Scheduler(r2_run e relativi confini),Interpreter/turn_loop per
syscall,HALplatform_services/deadline_trace per le fasi e Wait/Ready/Resume,
backendSIM/ESP e lettore di banco. Nuovi contratti diagnostici condivisi:
AGENTS.md richiede conferma esplicita prima del codice.

Tettoaggiuntivo **256B statici**,zeroheap/task/code,frameesistenti≤+32B,
testo≤8KiB,**nessun aumento di IRAM**. Dentro i tettiR2 complessivi4KiBstatici,
12KiBheapiniziale,64KiBtesto/4KiBIRAM e app1536KiB. Niente registrazione di
contenuti utente,puntatoriVM condivisi,dumpRAM,lock/log/allocazioni nel percorso
misurato. Se il perimetro non basta,fermarsi e proporre revisione.

## Verifiche e accettazione

- Fixture per IDattesa,confini esatti,wrap32bit,annullamentoStop/Delete/Swap,
  nestedtime e mancate attribuzioni; errori/debug/attese mantengono le uscite.
  Nessun record obsoleto diventa il peggior caso di un programma successivo.
- BuildON/OFF e audit daELFreali;OFF elimina la nuova sonda. Quantificare le
  chiamate all’orologio aggiunte; i tempiON sono diagnostici e non dimostrano
  le prestazioniOFF. Nessuna riscrittura di soglie per far passare il test.
- Una cattura18–30s sulle attese1/10/100ms+calcolo. Seconda solo se motivata da
  risultato incompleto o controllo specifico. Firmware completo,stessa scheda.
  Debugger solo dopoStop/Delete,solo contatori/ID e watermarkaggregati.
- Accettazione: almeno una finestra tardiva ricostruita con lo stesso ID e dati
  sufficienti a distinguere lavoro di altri contesti,syscall,fasi di manutenzione
  o parte ancora non attribuita. Esito inconclusivo se non si riproduce o resta
  ambiguità; nessuna modifica funzionale basata su ipotesi.
- Ripristino25d53 esatta,confermaSDK,60s+funzionali/StopDelete/INFO/righeisolate,
  assenza nuovi riavvii/archivi e portaUSBchiusa. Nessuna adozione automatica o tag.

Alternative: ripetere la sola fotografiaIRQ(non copre il trattoReady→VM),
strumentazioneesterna(banco aggiuntivo),cambiare priorità o migrare servizi senza
attribuzione(non proposto). Dopo l’attribuzione concordare la correzione concreta
se non rientra già nel pianoR2 approvato. **Approvazione esplicita21dicembre2026:** «approvo».
Implementazione solo diagnostica nel perimetro descritto.
