# DEC-CORE0-PHASE-TIMING-R2-20261219

Sessione CPU/RAM ancora autorizzata automaticamente dall’utente fino a interruzione esplicita. R1 ha prodotto record completi, ma costo non qualificato: Core0 +0,8825 punti e Core1 +2,7302. Ripristinato il riferimento0aa con confermaOTA osservata; i tempi R1 restano dati di un osservatore non qualificato, senza percentualiCPU per funzione. Conservare il fallimento. Questa R2 sostituisce soltanto la sonda temporanea, non modifica funzioni del prodotto.

## Riduzione del perimetro

Ripristinare contexts.c di d02116b, eliminando il gruppo esterno Entry. Nel solo bridge mantenere sei span: clock, receive, signals, identity, pending, TX. Campionare un giro ogni128 invece di32; nessuna cadenza dei servizi cambia. La CPU per core/task rimane misurata come prima. Somme dei tempi campionati in uint32 con saturazione esplicita su overflow, che invalida la finestra; timestamp monotoni uint64 e giri/campioni/sequenza uint32. La finestra è circa2s e i ritardi sono sempre verificati senza troncare valori silenziosamente.

Struttura privata48B (linker al massimo64B), contro120B di R1. Zero nuovo heap, task, coda o stato persistente; con CPU diagnostic OFF la struttura e gli helper spariscono. Frame esistenti massimo+32B, nuovi helper massimo96B e incremento annidato massimo160B; stack allocati, SDK, WDT e assertion invariati. Oggetti compilati OFF a confronto del riferimento devono confermare zeroRAM aggiuntiva. Non toccare altri buffer o capacità per far spazio alla sonda.

Protocollo16B invariato: mantenere gli ID F07D–F07F e aggiungere F080 `can_phase_rate`, arg0=sequence*2+group, arg1=128. Il record RATE segue l’header e precede COUNTS. Il decoder supporta i precedenti record R1 senza RATE con stride32, e controlla la nuova correlazione esplicita, power-of-two ammessi32/128 e conteggi coerenti. I record R2 devono dichiarare128 e soltanto gruppo1: previene anche l’uso accidentale di una vecchia immagine diagnostica. Sei payloadwall più header/rate/counts:9record per circa2s,72B/s di record. I tempi includono attese/IRQ/preemption e non sono CPU pura; il dispatch dei frame e discovery/power esterni non sono misurati da R2.

## Procedura rapida e scelta

Una nuova controprova60s del riferimento appena ripristinato, senza altro caricamento, per confrontare la sonda con dati vicini nel tempo. Poi build incrementale usando la stessa configurazioneSDK e lo stesso albero di compilazione; conservare prima una copia immutabile degli artefatti R1 e poi una copia degli artefatti R2 con hash distinti. Non sovrascrivere evidenze o manifest storici. Questo riuso riduce ricompilazioniSDK e non cambia i controlli dell’immagine o dell’OTA.

AuditprimaOTA:48–64B ON e0B aggiuntiviOFF, stack nei limiti, configurazione identica e immagine/ISR validi. StessaB/USB sola/240MHz/EMPTY/nopeer, CPUobserverON/CANOFF, unaOTA protetta e60s fisici con riscaldamento dichiarato. Sonda utilizzabile soltanto se aumento non oltre1punto per ciascun core, dati completi/stride128/gruppo1, nessun errore/reset/perdita. Altrimenti ripristinare0aa e conservare i dati senza usare la sonda come misura qualificata. Dopo timeout fermarsi e ispezionare, nessun nuovo flash cieco.

Questa è diagnostica temporanea: non attestare un risparmio del prodotto o un costoCPU puro. Se qualificata, usare gli span per scegliere dove esaminare il codice e mantenere la stessa strumentazione nei confronti successivi. Ogni modifica funzionale entra soltanto se migliora il consumo e supera i controlli pertinenti. Nessuna chiusura di ticket, rete fisica/pieno carico/nuovaCI/readbackSDK e diagnosticaOFF al consolidamento restano aperti.
