# R27 — attese sul percorso istruzioni RAM/ROM/PIF

Calibrazione positiva:mask0x66escludeExternalRunStall/mul/div/TIE.
39174campioni60s,media7,056568µs,max34,434oltre10,zeroearly/crash/missed.
Nelmax:IRQ−63,41µs,READY+29,31µs,fetchstall79,37µs su~98µs wall.
Non chiamarlo missFlash esclusivo. Anche assegnando tutti i63,41µs prima
della scadenza agli stalli,resta un eccesso nominale~16µs,con incertezza
ancoraggio~1,5µs e piccolo overheadletture da considerare.
R28 sposta solo il raccordoEntry deadline_checkpoint invariato inIRAM,
per A/B normale senza sonde. Non è ancora una correzione qualificata.
