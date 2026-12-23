# DEC-R2-CAUSAL-REGISTRY-ABLATION-20261222 — piano prima del codice

Richiesta utente22dicembre:ammesse esclusioni temporanee per localizzare la causa.
Prima raccolta causaleR1:23747attese,tutte correlate,0invalidi/mismatch/cancellati.
MedieD→I26,39;I→R130,61;R→E48,69;E→U25,16µs. Somma230,853 identicaallaVM.
Solo29API receive attraversanoIRQ:non chiamare130µs «risveglioFreeRTOS».
FaseRegistry52,86µs wallmedio,nonCPUesclusiva. OFF221,28controe10 173,22:
l’osservatore compilato altera già il percorso;non trasferire i suoi valori
assoluti alla baseline. ON aggiunge altri9,57µs in questo confronto.

## Un solo gruppo,nella stessa immagine

Estendere soltanto il profilo causaledefaultOFF con selettore latched al nuovo
OFF→ON:slot diagnostico30=DEBUG3 esclude entrambe le chiamate device_registry_round;
slot30=INFO2 mantienele. Slot30 non assegnato a nessuna sorgente di sistema nella
mappa corrente;non è il31 condiviso dai protothread. I programmi di banco non
usano servizi log. Nessun nuovo protocollo/key o accesso inmemoria viaJTAG.
Il significato temporaneo vale SOLO conSBB_DIAG_R2_CAUSAL_TIMING. Aboot richiede
comunqueOFF→ON esplicito,nessuna abilitazione automatica da livelli persistiti.
Mode catturato all’inizio e immutabile nella finestra,anche se i livelli vengono
ripristinati durantecleanup. Report finale include mode e versione2.

Non rimuovere codice dal binario:branchRuntime,così A/B/A ha identicheposizioni,
clock,cacheSDK,code e funzioni. Registry resta inizializzato e tutte le sue API
restano normali;solo l’avanzamento periodico è sospeso. Variante volutamenteNON
funzionale per richieste/driverCANSI/O:non è un’ottimizzazione adottabile.

Banco obbligatorio:BsingolaUSB,0peer/dispositivi/carichi,16righe isolate,
assetSHA b2e427... con soli math/time/publish. Host verificaUID/Idle/righe/hash,
conserva boot/archivio e non invia devicecommands duranteablation. Nessun altro
client o modifica fisica. Stop/Scheduler/Debug/IO/Meter/Generator/RowManager,
Safety/watchdog/heartbeat/permessi/rollback e conferme di isolamento rimangono
attivi. Nessuncompenso o «periodo rallentato» introdotto.

APIinterneHAL per mode,hookdiagnostics e due branch inentry;0task/heap/queue,
<=16Bstatici,+1KiBtesto rispettoR1,IRAMinvariata,frame+32B;budgetR2 invariati.
Integritàhost su latchedmode/reset/OFF,regressioni pertinenti,SDK e auditprimaOTA.
Una immagine e tre finestre60s ON: A0→B1→A0,stessoasset/INFO e reportcoerente.
Se la componente sparisce insieme auna riduzione consistente del totale e
ritorna nel secondoA,esiste evidenza causale nel banco strumentato. Se il costo
si redistribuisce senza calare,registrarlo:non attribuire un guadagnoinesistente.
Resta da confermare qualunque correzione sul firmware completo nonstrumentato.
Ripristinaresempre e10SDKconfermato dopo diagnosi,nessunmain/tag/release/criteriochiuso.
