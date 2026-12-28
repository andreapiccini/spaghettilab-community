# R14b — fasi e tick con calibrazione in RAM

Diagnostica temporanea su R13, non una nuova ottimizzazione normale.
BIN1af6790b67fcd51eb097d4a8b27a76fb79d394a62817514ec40f69e307f78431.
Il bracket CCOUNT/orologio/CCOUNT sta in un piccolo helperIRAM: ingresso e
ritorno delcollectorFlash sono fuori dalbracket. ClockVM originale invariato.

37.644campioni60s,media7,019870µs,max49µs,384oltre10,zeroanticipi/crash;
seen=lastCounter=37644,missed0. Tutti gli otto massimi hanno flag0 e bracket
0,77..0,87µs; nel totale32bracket>2µs,28salti offset>2µs,476copie tick
interrotte (marcate). Quantizzazione1µs resta; i tempi delle fasi sono inclusivi,
con costo dei marcatori e possibili interrupt. Non sono esclusiva CPU applicativa.

Risultati distinti, da non fondere in una causa unica:

-49/42/39µs nella coda publish, ultimo tick distante423/570/480µs e nessuna
 richiesta di cambio task. Timeline valida su questi eventi; non esclude altriIRQ.
-30µs con tick a-2,47µs dalla scadenza, routine kernel1,01µs e richiesta cambio
 task. Restano31,45µs dopo quella routine fino al clock: non attribuire tutti
 quei31µs al solo kernel o a un task specifico non identificato.
-29/28µs nel tratto dopo il frammento ordinario e27/27 nel controllo meter.

Il firmware normaleR13 aveva max30µs: non sostituire quel risultato con il49
misurato sotto sonda e non dichiarare un peggioramento della versione normale.
La sonda serve a distinguere classi e formulare prove causali mirate.

IRAM8159/8192B,temporanei3832B,frame direttiRuntime224/ISR32B entro256/64;
nessuno stack allocato o limite ridotto. SDK/config/protezioni invariati;
31corpi/literal/rilocazioni originali verificati negli oggetti prima del link.
Sonda rimossa e R13esatta ripristinataSDK/guard94,boot751/crash0,
Standby/vuoto/16FREE/radioOFF/INFO. Nessunmain/tag/release o eFuse.
