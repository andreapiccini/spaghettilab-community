# DEC-CORE1-TICK-PHASE — diagnosi, 27 dicembre 2026

Delega utente vigente per prove reversibili e cambi documentati. Checkpoint
555225b; BIN63a normale e B192f44dbe3c diagnostico conservati. B192:6,902µs,
max35,222/243 oltre10 nella stessa fase; peercompute circa23% meno progressi,
quindi non adottato. C0 senza beneficio medio, scartata con patch conservata.

## Domanda

La fase degli eventi del tick Core1 coincide con la fase dei ritardi residui?
Registrare, mediante API SDK dinamica `esp_register_freertos_tick_hook_for_cpu`,
soltanto il tick Core1: istogramma dieci bin100µs del clock32bit modulo1000,
primo/ultimo timestamp e fase min/max. Non aggiungere hook Core0 o modificare
codice/configurazione SDK, frequenza tick, priorità o interrupt mask.
L’hook IDF precede il lavoro FreeRTOS: il timestamp è un campione di ingresso,
non la durata completa ISR. La coincidenza di fase è evidenza di correlazione,
non dimostrazione esclusiva della causa di ciascun evento.

## Perimetro e costi

Flag OFF di default, solo B192 diagnostico/R2/board; esclude sonda ack.
Callback breve e letterali IRAM conteggiati nel limite8192, contatori interni
massimo64byte, zero heap/code/task. Registro soltanto timestamp/contatori,
nessun contenuto utente. Registrazione una volta all’avvio sul Core1 tramite
percorso IPC già esistente. Non cambiare wait/resume o log nel percorso caldo.
Clock32bit: finestra di60s senza wrap; verificare primo/ultimo e contatori.
La sonda aggiunge lavoro al tick: confronto con B192 senza sonda e dichiarazione
della perturbazione. Niente attribuzione al tick sulla sola fase relativa del test.

## Verifica e ripristino

SDK/macro/config e costo statico reali verificati;60s fixture A,radiosREADY,peer.
Stop/Delete/radioOFF poi sola lettura della struttura via debugger. Immediata
OTA del normale BIN63a confermataSDK prima di altre misure/fine sessione:
OpenOCD altera la protezione watchdog anche con lettura sola. Una guardia finale
con righe isolate e archivio/crash invariati. Nessun bootloader/eFuse/erase.
