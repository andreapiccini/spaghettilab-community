# Somma delle prove CPU —19 dicembre2026

Le cinque ottimizzazioni mantenute sono già nello stesso codice. Il totale più utile è l’ultima misura reale con diagnosticaON: **Core0 51,66%, Core1 38,00%**. La versioneordinariaOFF misura45,97% aggregato e non offre una nuova ripartizione percore. Tutte sono prove suB/USB/nopeer/EMPTY/240MHz, senzaapplicativoutente; non sono worstcase o qualifica di tuttefunzioni.

## Somma aritmetica dei contributi mantenuti

Segno− = menoCPU, segno+ = piùCPU; sono **punti percentuali**, non percentuali relative. Primo riferimento82,0563%/40,2179%. Clock usa il riferimento della campagna intera precedente per evitare di mescolare nella somma la selezione del solo ultimo minuto.

| Modifica | ΔCore0 punti | ΔCore1 punti |
|---|---:|---:|
|Discovery: slot remoti occupati|-16.6325|+1.5521|
|Clock: mappe dei peer|-3.2341|-3.6976|
|Segnali: coda vuota e drop pendenti|-3.3474|-0.7758|
|Richieste pendenti: lock e rivalidazione|-1.9381|+0.3725|
|RicevitoreRX: nessun nodo configurato|-4.9807|-1.2248|
|Somma|-30.1327|-3.7736|

**Risultato lineare puramente aritmetico: Core0 51.9235%, Core1 36.4443%. Risultato finale realmente misuratoON: 51.6597%/38.0035%.** Non coincidono perché prima diRX sono cambiati riferimenti e strumenti: il riferimentoRX è56,6403/39,2282%, mentre l’ultimo dopoPending era56,9042/37,6691%. Questo scarto intermedio resta una differenza di misura/configurazione delle sonde, non un guadagno funzionale assegnato arbitrariamente. Le modifiche possono anche influenzarsi fra loro. Non sottrarre di nuovo i contributi dal risultato finale: vi sono già inclusi.

## Tentativi indipendenti scartati: mostrarli, senza sommarli come guadagni acquisiti

| Tentativo | ΔCore0 punti | ΔCore1 punti |
|---|---:|---:|
|Topology idle|-0.1323|+0.3106|
|Settings scan|+0.7953|+0.5792|
|Tunnel 5312B/giro, primo tentativo|-0.2765|+0.3245|
|Clock peer dirty|-0.9465|+0.3163|

Se si sommano formalmente anche questi quattro delta, sempre partendo dal riferimento iniziale, il risultato aritmetico sarebbe **51.3636%/37.9749%**: **quella combinazione non è mai stata misurata e non è una previsione affidabile**. Sono varianti provate separatamente su versioni precedenti; alcune peggiorano il totale e non possono essere trasformate in benefici. Non si aggiungono le alternativeRX iniziali aRXfinale, né i delta degli osservatori R1/R2/R3. Power10Hz eCPU240 sono già compresi nella base: il miglioramento aggregato10Hz non consente una ripartizione percore da sommare.

## Approvazione successiva sui buffer vuoti

L’utente approva eliminare le copie dei5312B/giro quando tutti gli8slotTunnel sonoFREE, prima diDMA. È approvato un nuovo tentativo sulla versioneRX attuale, come nel [pianoR2](../docs/architecture/APPROVED_TUNNEL_COPY_R2_2026-12-19.md); il primo tentativo e il suo fallimento non vengono riscritti. Volume di byte evitabili non significa riduzioneCPU di pari entità. Il nuovoR2 non è ancora conteggiato qui e il suo eventuale esito va registrato separatamente, senza doppio conteggio del primo tentativo.

[Calcoli e riferimenti macchina](CPU_CUMULATIVE_2026-12-19.json) · [RX mantenuto e ultima provaOFF](CORE0_RX_BOARD_2026-12-19.md) · [Stato corrente](RESUME_2026-12-19.md). I conteggi106ticket/256criteri e gli esiti originali non cambiano.

## Aggiornamento R2: prova eseguita, verifica finaleOFF da completare

La nuova guardia5312B/giro, sulla baseRXattuale, ha dato **Core0 51,6597→50,8327% (−0,8269punti), Core1 38,0035→38,0264% (+0,0229)**. Media−0,4020punti, Runtime502,72→505,57giri/s. Nessuna issueCPU/fasi o errorePower, RAMstatica0B eframeTunnel1488B invariato. Il criterioR2oltre1puntoCore0/almeno0,5media non è superato; il dato positivo piccolo non è una selezione definitiva. Il criterio del vecchio tentativo non è riscritto.

È preparata una verifica separata della versioneordinaria nel [pianoOFF](../docs/architecture/APPROVED_TUNNEL_COPY_OFF_2026-12-19.md), con soglia prima dell’esecuzione, ma **non è ancora caricata né misurata**: dopo l’OTA di ripristinoRXOFF (trasporto completato112,61s), Hello non risponde e anche una nuova aperturaUSB in sola lettura vaintimeout. La confermaavvio di ripristino non è osservata: non dichiarare quale immagine giri o che ilripristino siaqualificato. Chiesto scollegamentoUSB5s; niente altroflash/SDKreset/erase tentato. CandidatoOFF37bc5df3/1440576B costruito/auditpassati, in attesa di recupero. [Stato](evidence/2026-12-19-core0-tunnel-off-pending/state.json) · [MisureR2](evidence/2026-12-19-core0-tunnel-r2/comparison.json).

Sostituendo puramente nei calcoli ilprimoTunnel conR2, senza contarli entrambi, lo scenario con anche lealtre3varianti scartate darebbe50,8132%/37,6733%. Rimane uno scenarioaritmetico non provato insieme, non il consumo attestato del firmware. L’ultima versione mantenuta e già collaudata prima di questotentativo restaRX: ultimaON51,66/38,00%, ultimaOFF45,97%aggregato.
