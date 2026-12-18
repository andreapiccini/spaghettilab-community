# Baseline dopo recupero:600s reali e60s senzaFlow

Scheda soloUSB/senzaU77,immagine343/0.0.0,slot1seq12SDKVALID,CPU240MHz,
programmaEMPTY/Idle1. Nessun debugger o flash durante la prova. Riutilizzate
le sottoscrizioni sanitarie e la sequenza della precedente prova600+60.

Superati600,320s continui con un soloHello,301campioni di stato/righe/archivio,
nessuna riconnessione automatica e nessun nuovo archivio guasti. Seguiti da
60,023s di lettura passivaUSB senza alcun invioFlow,poi nuovaHello deliberata e
verifica finale:Idle1/programmaEMPTY/righelibere. Archivio516 identico prima,
durante e dopo; non viene cancellato il precedente guastoSafety50ms.

CPUStatus aggregata:media73,9203%,mediana/p9574%,min68%,max74%. È misura
quantizzata della stessa baseline, non un'ottimizzazione o una nuova attribuzione
per core. **CTX-01/2 sotto5% resta fallita.** Non attribuire la differenza rispetto
ad altre finestre a modifiche del codice: l'immagine è rimasta identica.

Il mancatoheartbeatSafety registrato dopo la diagnosi non si è ripetuto in
questa finestra normale senza debugger. Questo non prova che il debugger sia
la causa unica né esclude guasti in altri carichi o tempi più lunghi.

[Manifest e limiti](evidence/2026-12-18-post-debug-continuity/summary.json),
[301campioni CPU](evidence/2026-12-18-post-debug-continuity/cpu-samples.csv).
Nessun nuovo ticket fisico chiuso; restano49righe fisiche,CPU/deadline e le
altre qualificazioni. Il piano diagnostico senza halt resta una proposta:
nessun contatore,APIHAL o opzione firmware implementati prima della conferma.
