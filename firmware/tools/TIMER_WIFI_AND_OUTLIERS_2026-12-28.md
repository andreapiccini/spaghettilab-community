# Timer e ripristino Wi-Fi — checkpoint 28 dicembre

Aggiornamento timer/Wi-Fi28 dicembre: [ripresa ed esiti R50](TIMER_RESUME_2026-12-28.md). Target10µs ancora aperto; nessuna promozione produzione.

La rete a 2,4 GHz è operativa con la credenziale precedentemente fornita
per quella rete. Nessuna correzione Wi-Fi necessaria; priorità 3 originale
confermata. Credenziali solo nel file privato di banco, mai in Git.

## Stato selezionato

R13 normale resta il riferimento: checkpoint sorgente d7141f4, immagine
`4b29fd9b49f07445c54bbfd2c90a7ba2e208fd7d73842bc86b1991bf4eaffd3f`.
Nessuna nuova correzione temporale adottata in questo checkpoint.
Target extra medio **e massimo osservato strettamente sotto 10 µs** aperto.

| Prova normale di 60 s, due radio READY | Media extra µs | Max µs | Oltre 10 | CPU aggregata% | Calcolo peer/s | Scelta |
|---|---:|---:|---:|---:|---:|---|
| R13 nuova rete,41657 attese |6,996831|32|376|88,3019|42607,95|Riferimento|
| R43 tre confini Meter,41321 attese |6,987948|41|308|88,7778|41916,36|Scartata|
| R44 un confine Capture,41178 attese |6,991403|33|341|88,9259|41692,19|Scartata|
| R46 funzione identica in IRAM,41518 attese |6,999326|28|376|89,1887|41783,92|Non adottata|
| R13 controllo ripetuto,41631 attese |7,000456|40|366|88,6604|42559,52|Riferimento ripristinato|

CPU è il carico medio dei due core con peer di calcolo sempre pronto,
non carico a riposo né capacità libera per core. Stesso pacchetto775B
SHAfd32c056…, nessun filtro di avvio, zero anticipi/crash/pulizie fallite.
Non traffico radio dati o ADC contemporanei, né nuova qualifica universale.

## Cause e limiti accertati

- R33/R34: alcuni ritardi si sovrappongono al tick; altri sono già presenti
  prima di READY. Il tick non spiega da solo tutti i casi.
- R35c/R36: sui massimi raccolti, la lettura del contatore e le chiamate
  dell'orologio osservate sono corte; non giustificano riscrivere il contatore
  o togliere il controllo di consistenza SDK. R35 iniziale aveva limiti di
  scope/ring, documentati e corretti, non usati come esclusione.
- R37c: nessun intervallo del guard flash osservato nel minuto che contiene
  picchi. Non esclude cachemiss o altri meccanismi IPC.
- R40/R41: intervalli lunghi fra fineScheduler e internoMeter, un caso
  publish e casi dopoACK; storie di letture complete. I punti chiamanti
  identificano estremi, non il puro costo delle funzioni attraversate.
- R42/R45: Meter esegue Capture/Recorder/Frequency prima del checkpoint.
  Nei quattro massimi conservati R45 il prealertGPTimer entra circa 64 µs
  prima della scadenza, e pending è già vero durante i passaggi successivi.
  Quei casi attendono la gestione del segnale, non l'arrivo dell'interrupt.
  Questo non attribuisce tutti i picchi alla stessa causa.
- R43/R44: aggiungere confini migliora alcune frequenze di sforamento ma
  peggiora il confronto complessivo di risorse/lavoro; non adottati.

## Banco e prossimo passo

Solo Codex opera la scheda UID 30962499065124; porta esclusiva owner 158.
Leggere prima lo stato vivo in `work/runtime-usb-preflight-session158-2026-12-27/`.
Comandi 40/41 completati: immagine R13 esatta ripristinata e controllo da
60 s passato nei controlli di integrità; VM ferma, radio OFF, righe isolate.
Non riprodurre comandi consumati. Nessuna nuova correzione adottata.

Il controllo R13 ripetuto conferma il lavoro utile entro lo 0,12% rispetto al
primo; R46 resta circa 1,82% sotto tale controllo e con CPU più alta. Il massimo
inferiore di R46 non basta a selezionarla. Il picco di 40 µs del controllo è
nei primi 24,335 ms della finestra: incluso, senza filtrare l'avvio.

Il prossimo problema da attribuire è la chiamata SDK diretta all'orologio
osservata in alcuni picchi dopo ACK. La mappa include il kernel fra i chiamanti,
ma non basta a provarne l'origine: registrare il punto reale prima di
modificare kernel, priorità o protezioni. Preparazione R47 prevista con gli
stessi limiti di RAM/IRAM/stack diagnostici, non ancora compilata a questo
checkpoint. Nessuna soglia allargata, main/tag/release/eFuse/erase.

Piano ed esiti completi: [registro](../docs/architecture/TIMER_OVER10_DIAGNOSIS_PLAN.md).
Wi-Fi: [confronto credenziali](../docs/architecture/WIFI_RECONNECT_2026-12-28.md).
Stato aggiornabile: [JSON](TIMER_LATEST_STATE_2026-12-27.json).
Evidenze: `evidence/2026-12-28-wifi-and-timer/` e
`evidence/2026-12-28-timer-attribution-history/`.
