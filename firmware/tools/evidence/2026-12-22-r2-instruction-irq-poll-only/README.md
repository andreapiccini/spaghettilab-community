# Instruction IRQ poll only — scartato

Piano registrato prima del codice. f2197d6df5789f8f2df00bb2c93a320744b1abb58bfb72e5f147e72a83ded53a,
ELF6a1c011a975a7c45e434b70d9c76f5ca44c0ab2c5ba6f288125ede67ac2154f1.
Un solo flag nuovo controe10: instruction-poll-only; combinedOFF, hintON,
indice/IRAM/osservatoriOFF. Tutte le sezioni codice/literal dello Scheduler
identiche al riferimento dd8edb1:nessun riarmamento o preemption nuovo lì.
Cambia solo pending fra istruzioni nel loop già interrompibile, con minimo1.
Nessuna syscall/lock interrotta a metà, stato/PC/stack/budget conservati.

Funzionali:10gruppi ASan/UBSan,2nativi,2OFF passati. Vecchio Interpreter esatto
contro il fixture del gap fra due publish:fallimento atteso; nessun mutante
caricato come firmware. Il test di riarmamento è escluso da questa ablazione,
perché è proprio il componente che qui non viene attivato. Nessun criterio
funzionale rilassato. SDK:0nuovi statici/IRAM/frame,+8Btesto controe10;
SDKconfig identica,IRQ notificante,compiler/risorse passati.

SDKboot340,60s stessiasset/USB/INFO. Singolo1000:mediana190,p99460,max527µs,
zero anticipi/oltre+1ms;compute34219,27iter/s,simile e10. Concorrenti1ms1000:
mediana187,5,p99533,max2920µs,2oltre+1ms.10ms200:mediana198,p994229,max8059,
6oltre.100ms50:mediana193,p994218,max4218,1oltre. Tutti EXTRAµs,non durata totale.
Nessun drop/reset/lifecycle errato;cleanup eINFO/righe/archive conservati.

**Scartato**: il solo polling è sufficiente a riprodurre il peggioramento anche
senza lo Scheduler nuovo. Non dimostra ancora il meccanismo hardware causale.
VM07/32/nuova sonda non ripetuti su variante esclusa. Ripristino e10 confermato dal SDK, boot341; controllo readonly10s passato,
archivio/INFO/righe conservati;defaultOFF,nessuna adozione o precisione nuova.
Nessunmain/tag/nuovaCI o criteriooriginale chiuso. Overlay sorgenti controdd8edb1;
nessunrawdispositivo; log testuali conprovenienza in log-format.json.
