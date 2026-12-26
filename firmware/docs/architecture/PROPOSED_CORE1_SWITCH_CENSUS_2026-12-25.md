# DEC-CORE1-SWITCH-CENSUS-20261225 — separareCPU e preemption

Autorizzazione utente: prima individuare e correggere causa picchi,60s,nessuna
funzione/soglia/capacità ridotta;delega timing21dicembre inAGENTS.

Controllo senza publish lascia865sforamenti/max200us;HotKeys eguardie non
eliminano la coda. La scansione244us misurata è TEMPO DI PARETE: non basta
per dichiarare244usdiCPU o unica causa. Non proseguire con cambi di priorità
o dati senza distinguere lavoroRuntime e tempo ceduto alkernel/altri task.

## Sonda sola,defaultOFF

Riutilizzare il metodo wrapperSDK giàusato daI2CStages,ma soloCore1.
--wrap=vTaskSwitchContext chiama l'originale ESATTAMENTEuna volta e conserva
selezioneKernel/priorità/affinità. Core0 delega subito senza timestamp. SuCore1
registra timestamp prima/dopo e handleTask prima/dopo;anche from==to distingue
costoScheduler da tempo in altro task. SoloIRAM,clockIRAM ecurrentHandleIRAM,
nessunmutex/heap/log/FreeRTOSAPIbloccante. Mai modificare SDK. Mutualmente
esclusivo con ilwrapperI2CStages perevitare simboliduplicati.

32record fissi di4atomic_uint(singlewriterCore1),sequenzapubblicatarelease.
Snapshot delring soltantoDOPO ilvalore originale e solo se è unnuovo massimo.
Letture atomiche rilassate con verifica sequenzaprima/dopo;se cambia,coherent0
e nienteattribuzionefinta. CorpoIRQ e marcatori restano diagnostica: mai
interpretare i loro tempi come immagine normale. Leggere solo strutture
nominate e handleSDKnominali(TmrSvc/IPC),nessunpayload/stack/chiave.

Budgettemporaneo≤3072Bstatici e≤1280BIRAM vsnormalePostServicePoll;anche
upperboundR2normale6831+deltaIRAM+eventualinuoviletterali≤8192B OBBLIGATORIO.
Non aumentare iltetto8KiB; se non entra alleggerire sonda prima delflash.
Nessun task/coda/stackallocato aggiuntivo; copia snapshot direttamenteinglobale,
non grosse strutture sullo stack. IRQ/kernel non fanno classificazione o log.

## Procedura

RiferimentoPostServicePoll0778,SDKoriginale/Runtime1,tuttealtrevariantiOFF.
OTA/confermaSDK,60s fixtureoriginale/radioREADY,Stop/Delete/radioOFF.
JTAGsolostrutturenominate/hashELF,halt<50ms;normaleOTA dopoJTAG perwatchdog.
Decodificare transizionifraIRQ e valore,quantificare kernel/altrotask separati
senza sommare intervalli sovrapposti;condurre la prossima correzione dalrisultato.
Conservarefallimenti/coerenza/saturazione;target100us epoi10us invariati.
