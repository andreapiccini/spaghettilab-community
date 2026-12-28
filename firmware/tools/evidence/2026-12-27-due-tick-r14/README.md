# R14 — traccia completa, calibrazione insufficiente

Diagnostica temporanea su R13. Nessuna correzione adottata da questa prova.
37.374 campioni in60s, extra medio7,016054µs,max72µs,368oltre10,zeroanticipi/crash.
Copertura:seen=lastCounter=37374,missed0. BINf33ac2c2c49d7eeda87591e8fe23090a529c0497dae3f8cce08930b39bdefcac.

**Limite decisivo:**36747bracketdi calibrazione oltre2µs e tutti gli otto massimi
conflag4. I tempi originali dellaVM restano registrati, ma non usare le fasi
ricostruite per un'attribuzione microscopica certa. È una prova non conclusiva,
conservata integralmente. R14b corregge solo il bracket del misuratore.

IRAM8135/8192B;temporanei3832B;frame direttiRuntime176/ISR32B entro256/64.
Il wrapper misura l'originale kernelCore1 senza cambiarne ritorno o numero di
esecuzioni. Due rami esclusivi, ciascuno chiama l'originale una volta. Nessun
editSDK/priorità/affinità. Le rilocazioni cambiano i byteELF finali: verificati
invece tutti31corpi/literal/rilocazioni negli oggetti prima del link, identici
al riferimento. Non dichiarata identità degli indirizzi finali.

Sonda rimossa dal sorgente attivo. Ripristino esattoR13 conSDK/guard89,
poi nuova sondaR14b separata. I file e patch qui sono evidenze storiche.
