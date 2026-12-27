# DEC-PREFIX-WAIT-COLD-SPLIT — proposta di correzione, condizionata alla misura

Nel prefisso misurato il calcolo scheduler_wait_us occupava34µs trascorsi;
R7mantiene questa funzione inFlash. La sonda contatori distingue ora stall di
fetch esterno da tempo coninterruptmascherati. Applicare questa proposta SOLO
se la lettura finale valida indica costo significativo del fetch,con calibrazione
coerente e nessun cambio di task nel picco. Altrimenti aggiornare il piano dalla
categoria realmente dominante;non compilare per tentativi alla cieca.

## Modifica minima proposta

Collocare l'**identica** scheduler_wait_us inIRAM insieme al gruppoR7,senza
cambiare frequenza,scadenza,lead64,ordine di ricezione o controlli. Per rientrare
negli8192B,rendere esplicita l'estrazione del corpo nonvuoto di drain_commands
in una funzione privataFlash;il token atomico/ritorno a coda vuota restaIRAM.
Stesso corpo condiviso senza cambiamenti:16comandi,FIFO,callback,reply,riarmo
conservativo. Nessuna nuova API,stato,lock,task,coda,heap o capacità. Il percorso
nonvuoto paga una chiamata privata;deve superare Start/Stop/debug/sessione/rollback.
Nessun servizio diradato o soppresso per ottenere il risultato.

FlagdefaultOFF SBB_EXPERIMENT_COMMAND_DRAIN_COLD_SPLIT e
SBB_EXPERIMENT_RUNTIME_PREFIX_WAIT_IRAM;la seconda richiedeR7,R2,emptyhint e la
prima. La sonda usa già la stessa separazione,ma non è una qualifica produttiva.
Profilo normale della correzione ripristina hal_queue_receiveIRAM e toglie tutti
i contatori/selector/codice di calibrazione. NessunSDK o formato/ISA/persistenza
modificato. IRAM totale conliteral/padding≤8192;se non entra NONcaricare,nessun
aumento automatico. Dati statici invariati;nessuna riduzione stack/buffer.

## Prova e scelta

Una60s fisica SENZAsonda con la nuova fixture50/80 sul candidato e riferimento
R7giàmisurato:37970attese,media7,688570µs,max96,54oltre50,3oltre80,0oltre100 o
anticipi. Non confrontare come se il vecchio86fosse un limite fisso. Riportare
frequenze pernumeroattese,media,max,progresso concorrente,crash,righe. Se utile,
seconda60s e8regressioni mirate;se peggiora o non dà beneficio,ritorno esattoR7
con normaleOTA+SDKconferma eguard10s. No nuovaqualifica generale/main/tag.

Questo piano è nel perimetro di approvazione esplicita sul timing e architettura
diAndrea,prima del codice. Il rischio è un diverso layout cache e latenza dei
comandi nonvuoti,non un cambiamento funzionale intenzionale. La condizione di
applicazione verrà registrata con le misure effettive prima dell'implementazione.


## Preparazione parallela, prima del codice

Il selectorcachegenerico euncachedfetch restituiscono0anche nella calibrazione,
quindi NON liuso come percentuale cache. Il leafFlash di soleNOP ha13146cicli
alprimoaccesso e283alripetuto(senzacontextswitch),differenza~53,6µs:un costo di
primoaccesso significativo è misurato,ma non è tutto attribuito esclusivamente
allacache della catturaVM. Preparare la build della correzione in parallelo
alla validazioneR6dei contatori,toglieretuttelesonde;caricarla solo dopo la lettura
R6 e il ritorno ordinarioSDKconfermato. La prova A/B della stessa waitus è anche
l'esperimento causale diretto sul punto da34µs,non una promessa del suo guadagno.
Se i nuovi contatori non sono attendibili,riportarne i limiti e decidere dal
confronto fisico,non inventare una suddivisione cache/IRQ.

Controlloprimacaricamento:corpononvuotoidenticoaHEAD,hashconservato. FrameABI R7=48B,nuovogate=32B,helper=48B,percorso nonvuoto +32B. Nessunnuovostackallocato néstackridotto;questoècostodipila,non0. Misura dinamica highwater non ancora ripetuta;8regressionipertinenti dopo beneficio.


## Condizione misurata e caricamento autorizzato nel perimetro

R6banchiI/D distinti e coerenti con le rispettivefixture,PGMfermato,IRQnormalmax0,
ultimoIRQ505cicli≈2,1µs:ilfiltro èvalidato. CatturaIextra86 senza contextswitch:
IRQ−65,IRQ→clock151µs;36283cicli totali,26815stallIALL≈111,73µs,
29551cicli livello0⇒6732mascherati≈28,05µs;resto2736≈11,4µs. IALLèpipeline/
fetch,literal ealtrecondizioni,NONsolocache. CalibrazioneleafI15384→853cicli,
D143103→5484;nessunflush. NelbancoDunextra83 senza contextswitch ha4120cicliDALL
≈17,17µs e8885mascherati≈37,02µs;non sommarepicchi diversi.

La componente stallcodice èdominante nella catturaI;siattua la prova causale
normale su scheduler_wait_us giàlocalizzata34µs. R6max177 hauncontextswitch:
non attribuirlo a sola cache. Nessun dato sonda viene presentato come nuovo
limite del firmware normale. Ora caricare correzione solo dopo ritornoR7SDK
confermato,eseguire60s senza sonda e decidere dai numeri.
