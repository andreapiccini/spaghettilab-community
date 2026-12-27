# DEC-NATIVE-TIMER-PHASE — diagnosi autorizzata del massimo residuo

Andrea richiede localizzazione delpicco84µs prima di un altro intervento mirato
60s,senza peggiorare media,CPU o funzioni. Target finale medio/picchi<10µs.
Base0cca8b2,R1earlyhandoff attiva sulbanco,BIN4b72e124. Nessuna nuova ottimizzazione
prima deldato. Ilmassimo84storico non è ricostruibile retroattivamente.

SondaOFF perdefault: marcatori Flash fra servizi e nei passi debug,ring64CCOUNT
Core1,callbackcampiona target/CCOUNT/cursore/seriale; PT0WAIT_TIME campiona ready
inline,collectorFlash DOPO il clockVM salva8massimi con fino32confini. Freeze al
Delete,reset alLoad,nessunlog inmisura. Intervalli wall includonoIRQ/stall/probe:
non sono CPUesclusiva né prova di mutex/cache. Report≤4096Bstatici,stackextra≤512B,
IRAMtotale≤8192B includendo callbackcompleta; NESSUNA funzione preesistente
spostataFlash per far entrare la sonda. Se nonentra,noncaricare e ridurre la
sonda. StessoSDK/config/carico fd32c056,radioREADY,noADC/trafficodati.

60sdiagnostici,letturaUSBdebug dopoStop/Delete/radioOFF soltanto dei report e
hashELF,halt≤50ms/chunk≤512B,poi ripristinoOTA R1protetta/SDKconfermato prima di
qualsiasi altra misura. SoloCodex gestiscehardware; Claude analizza viafile.
Poi piano della correzione inbase alletracce e60s suimmagine senza sonde.
Confrontaremedia/coda/CPU1Hz/calcoloMCU. Nessun servizio saltato/soglia allargata,
nessunbootloader/QE/eFuse/chiave/main/tag. Se regressione,ritornoR1conguard10s.
Una finestra non qualifica tuttefunzioni né garantisce picchi<10µs.
