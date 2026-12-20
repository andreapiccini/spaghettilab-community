# Secondo giro CPU e preparazione del primo tag

Richiesta utente del 20 dicembre: ridurre il lavoro inutile che sottrae CPU agli applicativi, verificare le funzioni e preparare una versione taggabile. Questo documento registra la lista di indagine, non approva nuove modifiche architetturali e non attesta un firmware interamente collaudato.

## Banco e punto di partenza

L’utente conferma una sola scheda, sola USB, nessun dispositivo collegato. Ultimo checkpoint pubblicato 78792db sul branch firmware/cpu-diagnostic-counters. Prodotto ordinario sulla B: ebd7a15b, sorgente prodotto db0e287, 35,6452% aggregato. Profilo strumentato precedente: Core 0 43,1526%, Core 1 27,4858%. Le percentuali separate non sono attestate per OFF. [Ripresa](RESUME_2026-12-20.md), [R2](CORE1_IDLE_HINT_BOARD_2026-12-20.md).

## Lista ordinata di indagine

| Ordine | Area | Ultimo costo task osservato | Ipotesi da verificare |
|---|---|---:|---|
| 1 | CAN applicativa | 23,76% di un core | Scansioni, scadenze e manutenzione ripetute; lookup peer, ricezione e trasmissione. Conservare funzioni e tempi attivi. |
| 2 | Runtime | 27,48% di un core | Registro prima/dopo, righe, debug e program manager; evitare lavoro ripetuto e copie, rispettando notifica e predicato R2. |
| 3 | Comm/Flow | 10,26% di un core | Scansioni di sessioni/stati, gestione messaggi e copie evitabili. Nessuna riduzione della capacità Flow. |
| 4 | Driver CAN | 2,40% di un core | Risvegli, code, passaggi per frame. Il precedente tentativo event-driven non ha migliorato: nuova prova solo con evidenza di una causa diversa. |
| 5 | Percorsi attivi hardware | Da misurare sotto carico | DMA/periferiche per acquisizioni, segnali e trasferimenti dove già supportati. Nuovi contratti o backend richiedono piano approvato. |
| 6 | Safety/System/LED | Safety 2,98%; System 1,31%; LED 0,76% | Duplicazioni e copie, senza diminuire frequenze, sicurezza o funzionalità. Priorità inferiore ai task più costosi. |

Le percentuali derivano dai contatori RTOS della stessa coorte R2, non dalle durate delle funzioni. I tempi delle fasi sono elapsed inclusivi di interrupt/preemption; l’attesa della coda non è lavoro CPU. Non sommare contributi di tentativi diversi. Le prove precedenti scartate restano scartate; non riproporre la stessa ipotesi senza nuova evidenza.

## Sequenza e criteri

1. Identificazione e controllo in sola lettura della scheda; nessuna seconda apertura seriale mentre esiste un owner. Preparare una nuova immagine con le sole sonde già approvate, config 240 MHz invariata, senza nuovi ID/API/task. Conservare immagine ordinaria di ripristino.
2. Profilo fresco 60 s del checkpoint con tutti i servizi e R2 attivi. Ordinare i costi reali per task e percorsi. Una sola connessione fra prove; niente flash alla cieca dopo timeout.
3. Per ciascun candidato registrare prima ipotesi, sorgenti, compatibilità, rischi, misura e ripristino. Correzioni locali compatibili nel perimetro autorizzato; cambi di stato, scheduling, API, risorse, tempi, capacità o architettura si fermano al piano e attendono conferma esplicita, come AGENTS.md.
4. Confronti fisici di 60 s a parità di carico/configurazione/strumenti. Tenere solo benefici misurati con integrità e funzioni preservate; ripristinare fallimenti. Suite pertinenti dopo un beneficio, non campagne complete a ogni tentativo.
5. Programmi reali sulla scheda senza uscite attive per misurare costo di VM, attese e traffico Flow; non chiamarli prove elettriche di display/motore o rete reale. Per quei carichi servono dispositivi e un piano di banco dedicato.
6. Consolidamento finale: sonde OFF, controlli software e SDK della matrice CONTRIBUTING, CI del commit finale, collaudi fisici e documentazione. Valutare i criteri aperti prima del tag; nessuna chiusura automatica dei 106 ticket/256 criteri. Tag e release non sono ancora creati.

## Limiti ed esclusioni correnti

Nessun consenso implicito ad attese oltre 2 ms, clock 160 MHz/adattivo, applicativi su Core 0, cambio di priorità, riduzione delle letture o disattivazione servizi. Sono evoluzioni distinte da pianificare e approvare. DMA non è una promessa di beneficio a riposo. Il margine sotto carico e la CPU sotto il 5% restano da dimostrare.

CAN multi-scheda/hotplug precedente, PRG-01 e collaudi che richiedono strumenti/carichi restano aperti. Il criterio di tag completo deve rispettare queste evidenze; eventuale rilascio preliminare con limitazioni va deciso esplicitamente.


## Chiusura della fase esplorativa

Il20dicembre l’utente ferma nuovi esperimenti, chiede consolidamento/caricamento e ripresa dei collaudi domani prima del freezev1. Performance è il candidato misurato; Size solo compilata, ulteriori ottimizzazioni rimandate. [Risultati e gate](CPU_CONSOLIDATION_2026-12-20.md).
