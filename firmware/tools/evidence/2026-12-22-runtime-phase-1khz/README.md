# Runtime12fasi — diagnosi fisica1kHz

BINf7ea0516b0197ecfd8057f9b73b881fe6e7d2b4fea51614d5187710baba233fa,
SDKboot379. Stessa singola schedaUSB/stesso pacchetto assoluto1kHz delconfronto
CPU. Lead16,22IRAM+bitmap+record10B; CPUobserverON senza tabella task,
RX_COMPARE eRUNTIME_PROFILEON. Nessuna nuova modifica funzionale. +104Bstatici
rispettoCPU16, R2IRAM7424invariati, sdkconfig byteuguale al riferimentoe10.

60ssteady,58,245205s fasevalida,58973giri,3713campioni1/16,1012,495giri/s.
CPU0/1=62,12977/95,25521% su56,842811s. Nessuna perdita/errore nei decoder.
Registry253,25µs nei duepassaggi; debug95,26; rows122,15; PM123,92.
Altre fasi eprecisione neiJSON. **Tempi trascorsi, includono lock,IRQ echeckpoint
VM fra i servizi, nonCPU pura permodulo.** Campionamento1/16 puòessere correlato
con la cadenza: non sommare comepercentualiCPU o attribuire ogniµs al solo owner.
Nessuna nuova stima della latenza dal profilo strumentato.

Progresso verificato viaPause/snapshot,Stop/Delete,INFO e16isolate;boot/archive
invariati, crashcounter0. Nessuna provaCANmulti operiferiche collegata.
Ipotesi primaria confermata: circaunpassaggio completo di servizi per timer.
Prossima variante isolata: hint vuotoRegistry giàesistenteB, AOFF, stessoprofiler;
poi confronto temporale senzaobserver seutile. Nondiradare serviziattivi.
