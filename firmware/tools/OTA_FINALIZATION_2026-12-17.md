# Finalizzazione OTA — prove del 17 dicembre2026

**Software e continuità USB superati; OTA fisica non superata.** Il limite30s viene raggiunto durante la rilettura dell’immagine, prima dell’ammissione del worker. Nessuna nuova versione o rollback fisico attestati. Main non promosso.

## Provenienza e verifiche concluse

Ramo `firmware/system-fairness-validation`. Runtime9fc096f, fixture/CI7549b32, checkpoint documentaleae0e35b. Inventario938 file confrontato fra repository e copia di compilazione prima della ripresa; nessuna modifica runtime in questa campagna.

Suite complete SIM152/152439.98s, ASan/UBSan152/152559.56s; nativi normali con fixture aggiornate38/38655.36s; **suite nativa sanitizzata ripresa e terminata38/38657.30s**. Quattro gruppi mirati ancora verdi, e tre casi di trasferimento dell’immagine board effettiva sia normali sia sanitizzati. I precedenti fallimenti e l’interruzione volontaria sono conservati nei rispettivi checkpoint.

[CI49929687745](https://github.com/andreapiccini/spaghettilab-community/actions/runs/49929687745) su7549b32: successo, SIM152/152576.76s, nativi38/38653.35s, demo1/10.85s, board e tre casi immagine. Binario CI SHA256a82dd051fb0ef67616432bc3627ff7666e4815ad182936e2bf54ef02b1a12323; non installato sulla scheda e diverso dall’artefatto locale.

Quattro profili SDK5.5.4 già costruiti, configurazioni identiche alla baseline, controlli immagine/IRAM superati. La normalizzazione della riga vuota e i cambi alle sole fixture PC non cambiano i quattro binari SDK.

## Scheda e continuità

ESP32-S3 N4R2, USB nativa soltanto, senza U77/CH446Q, carichi, sensori esterni o peer CAN. Identità e vecchio firmware070366fa verificati, backup privato aggiornato4MiB conservato. Installata e verificata soltanto app0, preservando bootloader, tabella, NVS/calibrazioni, journal e archivi.

Candidato completo:1439648B, SHA256 `6c43bd9c7f87139155fb675017a8642d682f2534741ecefa5a18826923f9f664`, Flow0.0.0, CPU240MHz.600.486955s,301 campioni, un Hello nella fase continua,590 Ping, gap massimo1.039813s. Poi60.016071s senza traffico Flow e nuova sessione esplicita: programma fermo,16 righe libere, archivio514 stabile. ModalitàSafe4 dovuta ai guasti precedenti, conservata. Nessun debugger durante questa prova. Capacità known=true, matrix=false, buffered_reference=false. CPU74–75%, memoria94.973564%: criterio CPU sotto5% e margini comuni ancora aperti.

L’utente conferma «Sì, vedo il blu e l’avanzamento» durante il trasferimento. È osservazione visiva del LED di aggiornamento, non misura elettrica né prova di tutte le funzioni LED.

## Tentativi conservati

1. Immagine sana0.3.0,1439648B, SHA25642b666f33f531ecfecfd152e20bea3d492812a90a58a009a5e725a2e67d63cac. Sessione diagnostica con breakpoint dopo il worker: tutti2812 blocchi confermati, FirmwareEnd in timeout30s, breakpoint mai raggiunto. Nessun campione stack acquisito. Lettura successiva: firmware0.0.0, Idle, righe libere e archiviofault precedente invariato.
2. Raccolta al punto di annullamento, con osservatore host45s soltanto per ricevere l’errore dopo la scadenza del prodotto30s. Il breakpoint è raggiunto e il Result riporta HAL_TIMEOUT0x0F04. Un percorso errato del debugger nel raccoglitore impedisce lo snapshot; cleanup rimuove il breakpoint e riprende la scheda. Non dichiarare acquisito l’offset in questo tentativo.
3. Lettore diretto SRAM validato; nuova raccolta al medesimo annullamento. Tutti2812 blocchi confermati. Snapshot prima della cancellazione: phase5/FW_VERIFY, writer_state3/VERIFYING, received1439648, verify_offset1245184, worker=null, worker_state0. Circa86.5% riletto allo scadere dei30s; mancano194464B. HAL_TIMEOUT è confermato dalla risposta Flow, non dedotto dai registri generali. Pausa di acquisizione circa17ms, diagnostica distinta dalle prove di temporizzazione senza debugger.
4. **Confronto senza debugger**, firmware e timeout client30s originali: tutti2812 blocchi ricevuti, timeout di FirmwareEnd. Dopo il fallimento si osserva la stessa sessione per6s senza ritentare né annullare artificialmente; arriva il Result con errore3844/0x0F04 HAL_TIMEOUT. Il tentativo rimane fallito, senza promozione della risposta tardiva a successo.

Il guard30s annulla prima del worker. La SHA dei byte ricevuti e la rilettura incrementale sono percorsi distinti: aver ricevuto tutto non dimostra l’integrità riletta né l’avvio della nuova immagine. L’osservazione diagnostica del punto86.5% non misura il costo esclusivo di ciascuna funzione, ma identifica lo stato in cui termina il budget. Il confronto senza debugger conferma che il fallimento non è limitato alla sessione diagnostica.

Non eseguite la seconda immagine sana, l’immagine con avvio bloccato o un rollback fisico. Il worker non è ancora fisicamente qualificato: RAM/stack e chiamata SDK restano da misurare quando la verifica arriverà all’ammissione. Il dump PSRAM del vecchio tentativo di lettura log è risultato tutto zero e non è stato usato come evidenza di assenza di eventi.

## Ripresa

[Nuovo piano concreto da approvare](../docs/architecture/PROPOSED_FW_READBACK_MMAP.md): usare la mappatura flash in sola lettura già disponibile nel HAL per la verifica, conservando scratch256B, budget4096B/giro, SHA, deadline30s e protezioni. L’approvazione del worker non include questo cambiamento di accesso/cache/MMU. Nessun codice di questa proposta applicato.

L’ultimo controllo finale di stato e journal è registrato nel manifest del checkpoint. Tutti i dati grezzi, binari, backup e stack restano privati. Nessuna nuova riga originale chiusa:51 righe fisiche, FND-03/2, PRG-01 e criteri comuni ancora aperti.

## Stato finale verificato

Dopo rimozione dei breakpoint e normale riavvio SDK, il journal è ancora identico allo slot0 VALID/sequenza1 precedente: nessuna immagine nuova selezionata. Controllo senza debugger31 campioni in60.469423s: firmware0.0.0 completo6c43bd9c, modalità4, programma fermo,16 righe libere, archivio514 e SHAa06b72c9 invariati. Porta chiusa al termine.

[Manifest normalizzato](evidence/2026-12-17-ota-finalization/manifest.json). Il candidato rimane separato da main fino alla correzione approvata e ai gate fisici.
