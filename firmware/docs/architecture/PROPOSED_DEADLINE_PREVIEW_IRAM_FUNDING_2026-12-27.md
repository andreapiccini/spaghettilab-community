# DEC-DEADLINE-PREVIEW-IRAM-C6 — collocazione, corpo arm condiviso

Delega utente vigente. C5e8c53a04:34310,7,356631µs medi,max81,1698>10,
zero>100/anticipi/crash,peer2086434 (85,1% diA): non adottato. C4 restava
migliore,ma89,12% sotto95%. C5 eC4 congelati,nessun criterio abbassato.

C6 conserva C5/quantum128,loop canonico e tutte le verifiche. Sposta soltanto
run_preview_fragment daFlash aIRAM; è un’ipotesi da misurare,non la prova che
ogni peggioramentoC5 fossecache. La funzione noinline resta separata,nessun
ramo aggiunto peropcode nel percorso normale. Niente nuovaRAM di stato.

Per restare entro8192B,hal_deadline_arm tiene inIRAM controlli iniziali/fault e
ritorno rapido per lo stesso target. Il corpo dopo questi controlli va in un
helperFlash noinline,unico include canonico condiviso con il percorso normale.
Cancel,target,coppia contatore/clock,auto-reload,guardie,stati,errori rimangono
identici modulo spazi. Non rimuovere o cambiare un passaggio per finanziareIRAM.
Il corpo di nuova armata viene eseguito prima dell’attesa; la ripresa del target
già armato mantiene il ritornoIRAM. Nuove armate molto brevi o duranteFlash
possono subire stall: verifiche100µs eFlash obbligatorie prima adozione.

SDK/config/clock/budget/IRQ/margini/ISA/capacità invariati. Contare33simboli,
codice+letterali+allineamenti≤8192B; stack allocati invariati,catene aggiunte
≤128B e costo reale dichiarato. Zero nuove allocazioni/queue/task.

Prima screening60s identicofixtureA/radiosREADY/peer; obiettivo95% diA e
beneficio temporale senza allargare soglie. Se non migliora,ripristino63a
ordinario confermato. Se migliora,checkpoint e chiusura rischi completamenti/
timeout,Stop/debug/epoch,8PT,100µs,publish,ADC,digitale/Flash prima adozione.
Nessun bootloader/QE/eFuse/erase in questa prova.
