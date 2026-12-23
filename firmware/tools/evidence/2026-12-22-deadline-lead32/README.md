# Risveglio32µs prima — prove fisiche22dicembre2026

BIN410a7e7ec7536b3fcd3ded87710dc7f83989fbe08f1dfffac12e87436a21c59a,
SDKboot376. Base22funzioniIRAM+bitmapPSRAM+recorder10B, observertemporaneiOFF.
Il timer fisico risveglia32µs prima; true target e wake utente invariati,
attesa finale limitata coninterrupt abilitati; scheduler ricontrolla scadenza.
Nessuna nuovaAPI/task/heap/statici. IRAMR2allocata7424B entro8192 sperimentali.

Due finestre integrali60s:34959/34955attese1ms;mediaextra38,964072/38,986955µs,
max319/722µs. Aggregato69914campioni,media38,975513µs,zeroanticipi/oltre+1ms,
3640oltre100µs. Tempo totale medio1,039ms: non ogni evento entro100µs.
Il picco21ms della precedente7036 resta aperto, non ècancellato da questeprove.

Passano originale singolo/concorrente1/10/100ms, VM07600/600max575µs,
32contesti tutti conprogresso (min8453incrementi,media8480,125). Solo screening:
non tutte lefunzioni/periferiche, néCPUlibera, néprecisioneGPIO/worstcase.
CPUstrumentata successiva evidenzia Core1~92–94% conunPT1kHz, da indagare.
Non adottare permanentemente senza margini/regressioni/qualifica. DefaultsOFF.
