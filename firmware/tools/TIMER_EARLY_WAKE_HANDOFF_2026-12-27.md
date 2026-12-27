# Risveglio anticipato: correzione R1 e confronto fisico

**Esito: beneficio osservato sui picchi, media e lavoro concorrente conservati.**
Un minuto sulla scheda, nessuna soglia allargata. Implementazione mantenuta come
esperimento **OFF per default**, candidata installata sul banco; nessuna
promozione v1/main/tag. [Piano e autorizzazione](../docs/architecture/PROPOSED_EARLY_WAKE_HANDOFF_2026-12-27.md),
[diagnosi precedente](TIMER_PAIRED_STAGE_DIAG_2026-12-27.md),
[checkpoint e rollback](evidence/2026-12-27-early-handoff-r1/checkpoint.json).

## Correzione del percorso individuato

Prima, quando l'interrupt arrivava più di64 µs prima deltarget, `hal_deadline_ack`
consumava pending anche se il settle non era ammesso. Runtime poteva tornare alle
manutenzioni prima della scadenza. La sonda precedente aveva osservato quel
percorso in tutti i 5 picchi>100; il contatore con mappatura normale lo aveva
rilevato49volte/35759attese. Non erano tutti picchi: il ramo e la coda estrema
non hanno la stessa frequenza.

Con `SBB_EXPERIMENT_EARLY_WAKE_HANDOFF=ON`:

- HAL conserva pending quando il target è oltre la finestra settle64 µs.
- Scheduler ricontrolla brevemente quel risveglio prima di tornare ai servizi.
  Esce ai controlli se arrivano comandi o l'ammissione decade.
- Il ricontrollo ha un budget64 µs; se finisce, pending resta valido per il
  checkpoint successivo. Nessuna attesa illimitata.
- Il settle esistente mantiene guardia remaining<=64 µs e confronto con la
  scadenza originale. Nessuna istruzione utente ammessa prima deltarget.

Sono **due budget distinti**: il nuovo ricontrollo può aggiungere fino64 µs prima
delsettle64 µs, quindi fino128 µs nominali complessivi, esclusiIRQ/preemption.
È il costo della correzione, non una nuova tolleranza del timer. Nessun servizio
è saltato; può essere differito durante quel tratto limitato. Nessuna funzione,
capacità, frequenza, priorità o protezione è stata disabilitata. Target/epoch
restano di proprietà Runtime e nessun comando viene applicato nel ricontrollo;
comandi e completamenti conservano i confini esistenti. Entrambi i percorsi di
checkpoint usano lo stesso helper. Il contratto HAL modificato è condizionale
alla flag sperimentale; con flagOFF il comportamento precedente resta invariato.

## Misura da un minuto

Stessa scheda UID `0x00001c2904c21524`, CPU240 MHz, SDK5.5.4, flashDIO,
PSRAM80 MHz, auto suspend/check status flashON e tSUS50 µs. Wi-Fi e BLE READY,
**nessun traffico radio o ADC**. Due programmi concorrenti: attese assolute1 ms e
calcolo/pubblicazioni; pacchettoSHA256
`fd32c0568ae6b23912b09994e8d413c932cb1620ecf65b985d2a8412d2e7be4d`.
La finestra è misurata sul micro; il conteggio calcolo esclude ritardiUSB finali.
Nessuna sonda/JTAG durante o dopo questa prova. Il riferimento normale precedente
è riusato sul medesimo banco/configurazione, come previsto per iterazioni rapide.

| Misura | Riferimento normale | Correzione R1 |
|---|---:|---:|
| Attese misurate | 35.683 | 35.704 |
| Media extra | 8,269904 µs | **8,311954 µs** |
| Massimo extra | 112 µs | **84 µs** |
| Casi >10 µs | 2.963 | 2.894 |
| Casi >80 µs | 6 | 1 |
| Casi >100 µs | 1 | **0** |
| Casi >1 ms extra / anticipi | 0 / 0 | 0 / 0 |
| Calcolo concorrente, giri/s | 35.017,07 | **35.016,83** |
| CPU occupata aggregata | 91,434% | **91,113%** |

Media: differenza +0,042050 µs, circa+0,51%; sostanzialmente invariata fra queste
finestre. Calcolo: −0,00067%, praticamente identico. CPU: −0,321punti,
**non un miglioramento dimostrato**; iltopic è quantizzato e la misura varia.
Il datoCPU è la media occupata dei due core, **non** il valore del solo Core 1 o
una misura a riposo. CampioniCPU1Hz fra3e59s,53campioni,range90–92%.

Un'attesa nominale1 ms ha quindi misurato mediamente1,008312 ms e al massimo
1,084 ms in questa finestra. I conteggi usano strettamente `>` e tutti i
campioni,senza filtri di coda. Nessun crash,riavvio nuovo o anticipo; prove di
progresso VM,Stop/Delete e pulizia completate. Questi controlli non attestano
di nuovo tutte le funzioni del firmware o i carichi non presenti.

La riduzione del massimo osservato è promettente e coerente con la correzione
locale. **Un minuto non dimostra l'eliminazione di tutti i picchi rari.** La nuova
immagine non ha una timeline appaiata: non attribuire automaticamente ilmassimo84
al debug,cache oIRQ. Il percorso debug distinto della diagnosi precedente resta
una possibilità da investigare,non una causa confermata del nuovo massimo.
L'obiettivo medio<10 µs è conservato; picchi<10 µs egaranzia100 µs restano aperti.

## Risorse, immagine e stato finale

- RAM statica extra: **0 B**; frame aggiuntivo helper: **32 B**, sotto il cap128 B.
- IRAM selezionata completa: **8007/8192 B**, codice7326+letterali632+padding49.
  Il bound conservativo8738 non basta; la verifica esatta di tutte29funzioni,
  letterali e riempimenti passa. Non è stato aumentato iltetto.
- Macro effettiva aggiuntiva rispetto alriferimento: soltanto
  `SBB_EXPERIMENT_EARLY_WAKE_HANDOFF=1`. SDKconfig identica. Audit percorsoISRLED
  passato; non sono stati spostati queue receive o trampoline inFlash.
- BIN1442800 B, SHA256
  `4b72e12498226f47fcb5b32e3b3c2e6c2c3cb3eac3cfb0e1654b9be2315a0197`.
- OTA/avvio confermatoSDK; dopo ilminuto guard10sPASS:
  **boot705/crash0/Standby/programma vuoto/16FREE/radioOFF/logINFO originali**.
  Nessun JTAG o ulteriore caricamento. Nessun bootloader/QE/eFuse/chiave toccati.

Evidenze,configSDK effettiva,hash sorgenti epatch indipendente su7589c06 in
`tools/evidence/2026-12-27-early-handoff-r1/`. La patch è un checkpoint: il codice
è anche mantenuto nelcommit del rapporto. Ilprofilo continua a richiedere le
cinque flagON documentate nelrapporto precedente, più la nuova flagON; la preset
lascia quest'ultimaOFF per non promuovere automaticamente lo screening.

Rollback pronto all'immagine normale protetta
`63a96de5c4c8f5025119c9512897daf2fd19e1d450d0756532fa8ac57b45386e`.
Owner154 esclusivo inattivo dopo34,prossimo35: riusarlo senza secondo clientUSB.
Non eseguire ilrollback preparato come se fosse già avvenuto: **sul banco resta R1**.
Non ripetere qualifiche generali automaticamente; consolidare soltanto con
controlli pertinenti ai percorsi cambiati e nuove evidenze motivate.
