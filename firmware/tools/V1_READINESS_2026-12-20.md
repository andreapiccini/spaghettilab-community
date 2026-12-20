# Verifica della candidata firmware v1 — 20 dicembre 2026

Richiesta: completare ciò che serve al tag, dopo la pausa e senza nuovi esperimenti
CPU. Banco confermato dall’utente: una sola scheda, sola USB, senza dispositivi o
carichi. Questa pagina registra il piano e i gate, non un’accettazione anticipata.

## Sequenza corrente

1. Riprendere la suite O2 ASan/UBSan interrotta e i 38 scenari nativi per entrambi
   i profili. Riutilizzare i 157 gruppi normali già completati solo dopo verifica
   che i sorgenti funzionali siano identici. Conservare tutti i tentativi.
2. Costruire board/bench/demo/usb_echo con Performance esplicito, SDK Debug-Og
   protetto e sei sonde OFF. Controllare config completa, comandi effettivi,
   wrapper/assertion, IRAM, immagine/slot e RAM statica.
3. Caricare il nuovo board OFF attraverso OTA, verificare conferma avvio,
   60 s di integrità, programma reale senza uscite attive e comandi di base.
4. Sul nuovo hash: programma temporizzato VM-07 con fase indipendente, debug,
   stabilità, risorse heap/stack, aggiornamento sano e conferma durevole,
   rollback negativo e ripristino. Separare snapshot con debugger e collaudi
   dei tempi; vecchie prove di altri hash non qualificano questa immagine.
5. Pubblicare evidenze/stato sorgenti e verificare CI. Valutare i criteri aperti
   prima di fissare default e tag; non promuovere un’immagine per la sola CPU.

## Gate che il banco USB vuoto non chiude da solo

Misure elettriche e precisione, gate e protezioni sotto carico, periferiche
reali e bus esterni, CAN multi-scheda/hotplug/aggiornamento remoto, radio reale
e carico combinato richiedono assetti dedicati. La matrice richiede hardware
presente; questa variante deve invece dichiarare assenti le relative capacità.
Seguire [piano fisico](COLLAUDO_FUNZIONI.md) e [criteri originali](COLLAUDO_RIGHE_FISICHE.md).

CPU <5% e conflitto PRG-01 restano aperti: il consenso a fermare l’ottimizzazione
non riscrive il requisito. Un’eventuale revisione dei criteri o un rilascio
preliminare con limitazioni richiede una decisione esplicita sul piano concreto,
non la cancellazione delle righe. Preservare i 106 ticket e 256 criteri.

## Identità del tag

Esiste già `v1.0.0`, associato al commit storico `34ceda503e490c47c00517564a008608efaf6f2b`
con messaggio «minor fixes to silkscreen» del settembre 2026. Non spostarlo o
sovrascriverlo. Prima di pubblicare concordare un’identità distinta per la
release firmware e la destinazione sorgente verificata. La versione Flow
1.0.0 corrente deriva dai tag esistenti e non prova un nuovo freeze firmware.

## Artefatti locali della campagna

Controller/log nuovi: `work/v1-readiness-2026-12-20` nella cartella del progetto
Codex. Non eseguire i controller storici da evidence; controllare UID, porta,
configurazione e hash. Una sola sessione USB; niente flash alla cieca dopo timeout.
Le prove precedenti restano nel [checkpoint](CPU_CONSOLIDATION_2026-12-20.md).
