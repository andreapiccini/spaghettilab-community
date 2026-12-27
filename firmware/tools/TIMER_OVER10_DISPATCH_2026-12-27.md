# Timer: conteggio oltre10µs e prova del prefissoIRQ

## Risposta misurata sul riferimento

Nuovo minuto fisico sul medesimo firmware b6e081da, senza ricaricarlo:

| Attese | Extra medio | Massimo | Oltre10µs | Oltre80µs | Oltre100µs |
|---:|---:|---:|---:|---:|---:|
|39048|7,508067µs|110µs|1673 (4.2845%)|2|1|

Circa una attesa su23.34 supera10µs,non10ms.
I valori sono aggiuntivi al millisecondo: massimo totale1,110ms. Zero anticipi,
crash o riavvii. Il precedente massimo89µs era osservato,non un limite assoluto.
Non ricostruire oltre10 dai precedenti conteggi50/80/100.

Fixture identica per istruzioni/mappa e390B,sola soglia informativa50→10.
Contatore principale letto dalla prima time_now dopo wait_until invariata;
nessuna misura filtrata. Due radioREADY e peer compute; non traffico/ADC.
La nuova soglia non è una modifica della soglia di accettazione o di sicurezza.

## Ipotesi e codice pronto

[Piano prima del codice](../docs/architecture/PROPOSED_PREFIX_IRQ_DISPATCH_IRAM_2026-12-27.md).
Collocare l'identica internal_bus_dispatch_irq inIRAM: il controllo è ancora
Flash prima del primo checkpoint VM,anche quando la coda è vuota.
Una precedente sonda suR7 mostrava stall istruzioni e tempoIRQ/sezioni critiche;
non è attribuzione dell'attuale110µs o dei precedenti89µs.

Nuova flag SBB_EXPERIMENT_PREFIX_IRQ_DISPATCH_IRAM defaultOFF. Corpo,chiamanti,
FIFO,timestamp,servizi e ordine invariati; nessun dato statico nuovo,frame96B
invariato. SDK/config/protezioni invariati,sola nuova macro. AuditLED PASS;
selezione codice+letterali+padding7967/8192B. Build candidata87d95f26 completata.

**Stato della prova: candidata non installata né misurata.** Il primo tentativo
si ferma su firmware_begin senza risposta in60s,zero chunk inviati. Non è
un fallimento del timer candidato. L'owner recupera con Hello di sola lettura:
boot671,Standby,programma vuoto,16FREE. La prova accodata rifiuta giustamente
di procedere senza conferma installazione. Errori conservati,nessunPASS inventato.

La connessione è mantenuta dall'owner153,ultimo comando27 fallito prima della
misura,prossimo28. Prima di ritentare verificare stato e rilascio del trasferimento
precedente; niente replay automatico. Il riferimento b6e081da e i progressi
precedenti rimangono congelati. Nessunmain/tag/release o chiusura del requisito.

[Evidenze](evidence/2026-12-27-over10-dispatch/baseline-over10-physical.json).
