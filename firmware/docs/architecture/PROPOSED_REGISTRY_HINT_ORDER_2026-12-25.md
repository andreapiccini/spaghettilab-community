# DEC-REGISTRY-HINT-ORDER-20261225

Piano prima codice, nel perimetro timing autorizzato. La sonda conta107
sforamenti conIRQinRegistry(media134us extra). Anche senza device, il
quiet_guard acquisisce mutex e scansiona32richieste; il precedente hintB
viene consultato DOPO questa scansione. Non elimina quindi quel costo.

Sperimentare B con il suo acquire spostato subito dopo guardiapreinit,
prima del quiet_guard. Zero prova quiet sotto mutex dal precedente giro;
loaddevice(count>0),enqueuecomandi/completamenti e operazioniremote
pubblicano1 prima delwake sotto mutex. Clear0 solo dopo count0,nessunwake,
remoteidle e richieste/token/queuequiet verificati sotto stesso mutex.
Un producer concorrente dopo acquire0 genera wake e il giro successivo
vede1: identico contratto quiet_guardoriginale dopo il rilascio delmutex.
Non cambiano round attivi,frequenze,deadline,capacità o lease;
R2Registryworker restaOFF,nessun nuovo task/trasferimento ownership.

Filecommands.c; riusoSBB_EXPERIMENT_R2_EVENT_SERVICES_B defaultOFF.
4Batomico giàprevistoB,nessuna nuova API/heap/IRAM,stacknoncresce.
Rischiofalsezero: audit tutte ammissioni incommands.c,load e remote wake;
nessunrecordattivo nascefuoriquesti percorsi. Non sostituire altre
funzioni quiescent/safetyconhint. Test60s stessoasset eSDK/protezioni;
seutile testdevice_registry/remote/cancel/load primaadozione.
RipristinoBoff e immagine congelata,nessuna migrazione/ISA/protocollo.

Preflash: incremento ELF8B, simbolo atomico4B e4B allineamento.
Primo controllo che attendeva4B ha respinto ilbinario (noncaricato);
conteggio corretto a8B conservando limiteIRAM/protezioni.
