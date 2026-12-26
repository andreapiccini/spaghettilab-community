# DEC-BUS-WAKE-BITS-20261225

Piano prima delcodice,ottimizzazione target100us/10us autorizzata.
La pubblicazione conclude sempre con48controlli di due maschere64bit,
anche se entrambesono0. Le maschere sono giàlo snapshot autorevole di
chi è stato accodato/cambiato e chi haoverflowdurantecommit.

Variante BUS_WAKE_BITSdefaultOFF: enumerare soltanto i bit set
di to_wake|overflow in ordine crescente, conctz32 sulla metàbassa
oalta. Identico corpoperdestinatario:logoverflowpoi wakehooksebit.
Noqueue/notifica saltata,nessunaAPI/protocollo/capacità/frequenzacambiata;
callbackazioni/osservatori e forwarding restano inordineprima delwake.
Nessun indice persistente o heap,0Bstatici/IRAM;max16Bstack aggiunti.
Usare31/32/47comeconfini e entrambemaschere sovrapposte nei testbus
dopo beneficio. Compilazione/gardieSDKidentiche,60s stessoasset e
confronto diretto concombinazionef40c,nessunasomma teorica.
Rischioordinenotifiche preservato esplicitamente;ctzmaiargomento0.
RipristinoflagOFF ebinariofrozen sepeggiora,nessuna migrazione.

Confrontocombinazionef40c completato:media23,745us,max200,166oltre100;
non vantaggio netto vsb06619,954us/248/108. Quindi la nuovaprova
WakeBits prendecome riferimento SOLO b066,le altreduevariantiOFF.
Primo build controf40c conservato maNONcaricato.

Controllo causale successivo autorizzato nelperimetro diagnostico: sullo
stesso binario e5e2 conVMcache,senzaOTA,stessocodicetimer e aritmetica,
3NOP alposto di push/load/publishdelpeer;assetdiagnostico giàesistente.
Non qualifica prodotto né riduce una funzione firmware. Se gli extra100us
restano,nonproporre di spostare solopublishcome soluzione completa;
se spariscono,indagare la fasedellaSVCresidua prima di altrevarianti.
Stop/Delete/radioOFFdopolafinestra,originaleripristinato nei futuri testnormali.
