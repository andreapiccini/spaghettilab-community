# DEC-WATCH-ROUND-MASK — correzione locale basata sulla traccia

Autorizzazione utente: individuare ilpicco residuo e provarne una correzione60s,
conservando media,CPU e tuttefunzioni,target finale10µs. Base0cca8b2/R1earlyhandoff.
Sonda nativa:8massimi validi,5nelwatchround(87/85/84/83/78),3nelle righe(86/80/77).
Nel nuovo84:watchround64,56µs DOPO scadenza,ready→clock5,47µs; intervalli wall,
nonCPUesclusiva. Storico84precedente non ricostruibile. IRQcallbackcirca−67µs:
non è ilritardo di dispatch finale a spiegare queltratto.

Intervento: nuova flag WATCH_ROUND_ACTIVE_MASK,OFF perdefault,riusa ilbitmap
atomico esistente deiwatchpoint ma SOLO per non copiare/acquisire lock per slot
che sono disabilitati. Aggiornamenti maschera negli attuali init/add/rollback/
remove sotto illockesistente; Runtime è unico proprietario add/remove. Leggere
bitmapacquire all'inizio delround evisitare solo slotattivi. La codaeventi viene
SEMPRE elaborata come prima,anche a bitmapzero: nessun fast-return delservizio.
Nessun nuovo shortcut nelcallbackpublished,neldebuglifecycle o nelle risposte.
NON abilitare l'intera vecchia flagDEBUG_EMPTY_GUARD: cambierebbe più percorsi.

Impatto stato internoWatch:4Bstatici,zeroheap/nuovitask. Capacità8watchpoint,
frequenza,ordine,notifiche,pausa,cattura,errori eprotezione invariati. Nessun lock
trattenuto duranteVM. Iwatchdisabled non svolgono attività; loro slotverranno
visitati appena attivati dallo stessoRuntime. Nessun evento scartato dalnuovo
ramo. Rischi:bitmap/lifecycle desincronizzati; verificare tutti update e rollback,
poi dopo beneficio fisico eseguire controlliUSB mirati suwatchattivo/remove/
riaggiunta/pausa e pulizia. Non qualificare tuttefunzioni con unminuto.

Confronto60sfd32c056 senza sonda,SDK ugualeR1,radioREADY,noADC/trafficodati,
CPU1Hz ecalcoloMCU. RiferimentoR1:8,311954µs/max84,35.016,83giri/s,CPU91,113%.
IRAMcap8192,nessun aumento; documentare coda anche se altri picchiRows restano.
Conservare soltanto un beneficio senza costo di media/CPU/lavoro concorrente;
se regressiva ripristinoOTA esattaR1protetta/SDKconfermato/guard. NoJTAG dopo
ripristinoR1 obbligatorio per sonda; no bootloader/eFuse/chiavi/main/tag.

Revisione risorse prima del caricamento: variabile4B, ma incrementoBSS misurato8B
per allineamento. Nessun heap o riduzione di buffer; budget reale dichiarato8B.
