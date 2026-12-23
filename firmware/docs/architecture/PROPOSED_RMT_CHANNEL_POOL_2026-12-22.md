# DEC-RMT-CHANNEL-POOL-20261222 — piano prima del codice

Autorizzazione: richiesta attuale diAndrea per RAM/CPU senza perdere progressi
sul timer, delega esplicita22dicembre per esperimenti architetturali documentati.
HAL-06/IO-04/HAL-03, D82 e limiti delmanuale invariati. Punto di partenza410a,
38,975513µs medio su69914attese1ms, max722µs,zeroanticipi/oltre+1ms in2finestre.
La precedente soglia140µs diCLAUDE014 NONvale perquesta nuovaqualifica.

## Problema e proposta

PulseJob16 riserva32768B interni di payload, ma ESP32S3 offre4canaliRX e4TX.
FlagdefaultOFF SBB_EXPERIMENT_RMT_CHANNEL_POOL, dipende perquesto esperimento
da startup-ownedPSRAM giàabilitata. Tenere16descrittori,256itemTX,512wordRX.
Poolinterni4x2048RX e4x1024TX, dimensioni daiSOC_RMT_*_CANDIDATES_PER_GROUP,
assert di4/4/1gruppo. Risparmio atteso circa20480B DRAM meno metadati/padding.
TXstaging16x1024 inPSRAM, copia immediata prima delritorno, nessun accessoPSRAM
inISR/encoder. Worker copia staging→slotTX interno prima ditrasmettere.
Staging consuma16384BPSRAM, margine eD59da misurare (nonabbassarecapacità).

Nuovo HALstartup hook sperimentale hal_pulse_storage_init, idempotente e
nonconcorrente, chiamato daio_access_init prima deicontesti. Reservatostatico
PSRAM conhal_big_static_alloc, maiallocazioni inprepare o nelworker. Errori
propagati lungo normaleinit; niente TXsilenziosamentedisabilitato. SIMimplementa
hookcompatibile senza cambiare ilmodello. DefaultOFF segueilcodiceoriginale.
Nessunpackage/protocollo/persistenza/pinout/task/stack/prioritànuovi.

## Ownership e cleanup

SoloWorker prenota/rilascia slot, nessunlocknuovo. Prenotazionedopo successo
rmt_new_channel; nohardwarelibero→HAL_IOcomeprima. RXslotretainedfinodopo
channeldelete e conversione totarget. Seencoderdeletefallisce mantenereRXslot
finchéfinishcompleta;TXslotpuòliberarsi soloafterchanneldeleteconfermato,
encoderfermoche nonleggepiùpayload. Unbuffer slot appartiene a unjob e non
si ricicla sottohardware. MaschereWorkeronly;slot255 nessunbuffer.
NOTICEblocca riga e16descriptor fino aconsegna comeoggi;payload slot già
rilasciabile dopo hardware+conversione, non fino aconsegna. Cancel eSafety
ricontrollati dopocopiae prima ditransmit;noPSRAMsottocritical.

## Rischi e confronto

Nuovacopia1024B nelworker Core0 ritarda ammissioneTX, non modifica temporizzazione
hardware degliimpulsi. Benchmarkfisico connessi previsto solo se banco/riga
sicuri; USBsola non prova ampiezza/accuratezzao acquisizione reale dafilo.
Non attribuire risparmiCPU nonmisurati; primobeneficioèRAM. Poolesaurito dopo
channelnew→errore e cleanup senza fallbackPSRAM oattese. ConversioneRX,
coda piena, erroriripetuti e IRQ tardivi richiedono test delvero backendconSDK
modellato. Tale prova diownership èmirata, non simulate prestazioni timer.

Prima diupload: buildSDK,SDKconfig/protezioni identici,IRAMR2<=8192,matrice
staticinomi/dimensioni, risparmio effettivo e PSRAMstaging16384; nessunaltroflag
funzionale cambiato da410a. Test delvero backend conflagOFF eON (copycaller,
16admissions,4RX/4TX,noslot,canale/encoderdeletefail,backpressure,cancelSafety).
Poi unupload,stessoassetintegrale60s fisici timer. Seutile replica e VM07/32,
analogico,sondamemoriainterniPSRAM e D59. NessunSDKbuild/GDBnellefinestre.
Media deve preservare ilriferimento circa39µs (considerare variabilità con
replica uguale, non allargare una tolleranza ex post),0anticipi ecriteriooriginale
senzaoltre+1ms. Picchi eretainedfailures semprevisibili. Sepeggiora,esatto410a
congelato e riconfermaSDK, non tentativiadottati perlasolaRAM. Nonmain/tag/release.

Il bancoSBB_BENCH, che non passa daio_access_init, chiama lo stesso hook una
volta inbench_main prima delready. Nessun lazyalloc nelcomando. Failinit
non dichiara banco pronto; percorsoproduzione passa normaleerrore astartup.

## Scelta esplicita Andrea dopo prima misura —22dicembre2026

L'utente dichiara «4us in più sono accettabili se libera tanta ram e magari
anche cpu». Il confronto diventa quindi il compromesso misurato39→circa43µs
medi in cambio delrecupero circa20KiB; non serve aggiungerebusywait/IRAM per
nascondere4µs. **Nessuna variazione alcriterio originaleanticipi/oltre+1ms**,
picchi mantenuti e funzioni/capacità/protezioni invariati. Accettazione della
media dopo primafinestra, non qualifica degli altri carichi o garanzia temporale.
CPU delpool nonancoramisurata: nessun risparmioCPU dichiarato. Proseguire replica
stessaimmagine, memoriaprimadoposervizi, regressioni pertinenti, poiCPUseparata.
