# Copie degli slot remoti vuoti — verifica locale

Stato iniziale: revisione di compatibilità prima del codice. Non è l'attuazione del piano DEC-CPU-REMOTE-SCAN-20261218 a maschere, che resta in attesa di conferma.

DEV-04/CTX-01: ogni giro legge ciascuno degli8slot entranti e8uscenti sotto registry.lock, copia l'intero descrittore e poi scarta la copia se lo slot è vuoto. La modifica locale legge il flag di occupazione sotto lo stesso lock; se vuoto rilascia quel lock e prosegue, altrimenti effettua esattamente la copia e i controlli attuali.

Classificazione: ottimizzazione compatibile di operazioni interne su struttureC ordinarie, non modifica architetturale. Gli slot e registry.peer non sono volatile o memoria hardware. Nessuno può modificarli mentre il lock è posseduto, quindi saltare la copia inutilizzata non cambia l'occupazione osservata. Ogni indice continua a essere controllato singolarmente, nello stesso ordine e con lo stesso lock; un arrivo concorrente prima della visita del proprio indice rimane osservabile al medesimo giro. Nessuna maschera globale, nuova cache, bitmap persistente o stato condiviso introdotti.

Restano identici acquisizioni/rilasci per indice, chiamate esterne fuori lock, copie degli slot occupati, rivalidazione di generation/epoch/peer/token/deadline, ammissione Runtime, wake e limiti D35/D36. Non vengono modificati contratti temporali, periodi, task/core/priorità, stack, buffer/capacità, SDK/configurazione, boot, ISA o Flow. La sezione vuota svolge meno lavoro; nessuna sezione critica viene allungata o spostata attorno a chiamate esterne. Non si presume approvato il diverso piano a snapshot.

Verifiche richieste: regressioni esistenti dei comandi/dispositivi remoti e chiamanti, native concorrenti e sanitizzate, build MCU e confronto del ramo vuoto nell'assembly. Misurare risorse effettive e CPU/tempi sulla scheda prima di dichiarare beneficio o adozione. Nessun test nuovo che conti una specifica istruzione o replichi banalmente il codice: verificare gli esiti funzionali e i casi già presenti di slot pieni/timeout/identità/riuso/replay.

Criterio CPU sotto5% e tutte le prove fisiche mancanti restano aperti. Non è promesso un risparmio. Se la verifica rivela necessità di cambiare osservazione concorrente, stato o contratti, fermare quella estensione e attendere il relativo piano confermato. Nessuna pubblicazione su main o flash dichiarati in questa nota iniziale.

## Prime verifiche completate

La variante è applicata soltanto nei due punti di copia in remote.c, in un ramo separato. Dieci gruppi CTest selezionati superati:device_registry e remote_commands normali/sanitizzati (22+24casiC per profilo),registry_threads/health_threads/remote_threads normali/sanitizzati. RuntimeASan controllato con esecuzione valida e vero heap-buffer-overflow atteso; nessun controllo disabilitato. Non è ancora l'intera suite né una nuova prova hardware.

Ricompilato il solo modulo con gli effettivi flag/include/response-file della baseline MCU, identici fra i due tentativi. Nell'assembly originale la chiamata memcpy precede il controllo vuoto; nella variante il ramo vuoto va direttamente a hal_unlock e all'indice successivo. Stack frame incoming_round144B e registry_remote_round224B identici prima/dopo. DescriptorTx56B/Rx72B:con16slot vuoti e due chiamate per giro Runtime si evitano32copie/2048B per giro. Questi sono conteggi statici di operazioni evitate, non una percentuale CPU misurata o un risparmio di RAM permanente.

Sorgente remote.c varianteSHA2568123d8a2450bbd1fb284f214f9dc397bdde88eac637b2bff7324ffcf083dcb06. Build completa MCU, risorse/tempi e confronto fisico ancora da svolgere; main e la scheda restano sulla baseline. La proposta a maschere con osservazione anticipata degli slot rimane non applicata e non approvata.
