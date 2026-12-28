# Picchi residui: diagnosi mirata del28 dicembre2026

Obiettivo corrente: **extra di picco strettamente sotto10µs**, poi media idealmente sotto5µs. Nessuna soglia, funzione, capacità, frequenza, protezione SDK o interrupt soppressi per ottenere un risultato. Il target rimane aperto. Non riapre automaticamente la checklist storica USB/rete né costituisce un tagV1.

Banco: UID30962499065124,240MHz, SDK5.5.4, sola USB, Wi-Fi/BLE READY senza traffico radio/ADC imposto. Pacchetto invariato `fd32c0568ae6b23912b09994e8d413c932cb1620ecf65b985d2a8412d2e7be4d`, attese1ms e programma aritmetico concorrente. Ogni finestra MCU60s include avvio/trial e tutti i picchi. CPU aggregata significa media dei due core sotto questo carico, non CPU libera o percentuale per core.

| Prova | Campioni | Extra medioµs | Maxµs | Oltre10µs | Uso |
|---|---:|---:|---:|---:|---|
| R50 normale, due finestre precedenti |85687|6,984490|23|615|Miglior compromesso normale conservato; singoli massimi23/17|
| R53 tick completo |38310|7,014304|32|371|Diagnostica|
| R54 ingresso/ACK/risveglio |38156|7,079332|27|304|Diagnostica|
| R55b ammissione |37710|7,012251|39|358|Diagnostica;5037 metadati di sequenza non validi, tempi conservati|
| R56 ritardo IRQ |39283|7,090268|69|585|Copertura diagnostica incompleta:36 endpoint non raccolti; non usare come confronto normale|
| R57 intervalli Registry/sonda |38845|6,995469|29|310|Copertura completa,0metadati invalidi|
| R58 indirizzo interrotto |39135|7,006567|32|352|Copertura completa,0metadati invalidi|
| R59 ricontrollo dopo ritorno, normale |42408|6,994223|29|335|Scartato: beneficio non dimostrato|
| Ritorno esattoR50, controllo nuovo |42717|6,995201|52|337|Picco a0,900293s incluso; controllo normale|

## Cosa è accertato

- **Una classe piccola coincide con il tick:** R53 rileva251 campioni tardivi con sovrapposizione garantita del corpo C del tick. Il suo massimo misurato è6,975µs. Nessuno dei10 campioni oltre20µs coincide con quel corpo. Non sono misurate tutte le code assembler o le altre interruzioni.
- **Il ritardo maggiore può esistere prima dell'ammissione:** R54/R55b misurano il maggior accumulo prima dell'ingresso nel percorso di ripresa; nei record R55b confrontabili lo scarico comandi dura circa0,392µs e l'ammissione0,700µs. Non attribuire a Entry i grandi intervalli ottenuti da una sua invocazione precedente: un waitID uguale non identifica univocamente una chiamata.
- **Il timer hardware è puntuale nei campioni correlati:** R57 ha38845/38845 target coincidenti e ritardo hardware massimo5µs rispetto all'allarme anticipato nominalmente64µs. Nessun ritardo hardware oltre68µs. La conversione fra domini a1MHz ha incertezza: non è una misura submicrosecondo dell'allineamento.
- **Registry non spiega tutti i picchi:** nei quattro maggiori diR57 ha terminato rispettivamente1223/279/136/149µs prima della scadenza. R58 rileva invece due casi in cui Registry attraversa la scadenza: è una classe distinta, non una spiegazione unica.
- **Esiste una finestra dopo il controllo vuoto:** inR58 il PC4200e9d7 è l'istruzione immediatamente successiva al ritorno dell'executor (verificata sul codice estratto dall'ELF esatto). Arriva l'IRQ, poi Registry esegue fra−53..+18µs e−44..+15µs. La sonda aggiunta fra le operazioni può amplificare la finestra: non prova da sola la stessa durata nel firmware normale.
- **Le classi sono molteplici:** altri PC della preallerta sono nel contatore di tempo, nel controllo iniziale dello scheduler, nel ciclo ordinario e in `publishAt`. Il PC è acquisito circa64µs PRIMA della scadenza; non identifica automaticamente l'istruzione in esecuzione alla scadenza né il suo costo esclusivo. Non è ancora dimostrato quanto dei residui dipenda dalla cache o da altre interruzioni.

## Correzione provata e scartata

R59 aggiunge un solo ricontrollo del flag pending dopo un executor concluso correttamente, nei chiamanti Flash Entry/Scheduler. Se necessario ripete una sola passata già limitata; nessun ciclo infinito o nuova risorsa. Tutti gli osservatori temporanei sono rimossi. IRAM completa8087B, incremento RAM statica0.

Esito normale: massimo29µs, media6,994223µs, lavoro utile43607,94giri/s, CPU aggregata89,092593%. R50 precedente: massimi23/17, medie6,984506/6,984474, lavoro44040,79/43990,37giri/s, CPU88,0370/88,1698%. Non emerge un beneficio. Le differenze CPU fra finestre non attestano un costo esclusivo del codice. **R59 non adottato**, sorgente conservato soltanto nell'evidenza; albero attivo ripristinato. Ritorno all'immagine R50 originale, senza ricompilarla: nuova prova42717campioni/media6,995201/max52µs. Il massimo di una singola finestra varia: R59max29 non prova da solo una regressione, ma manca un beneficio riproducibile e di risorse. Non selezionato.

## Errori e limiti conservati

R55 ha causato un riavvio: errore Codex nella sonda, scansione42 elementi di un array32. Nessun risultato temporale valido. R55b usa il limite derivato dall'array; verifica host della sola sicurezza memoria:4096 inserimenti riusciti, sorgente difettoso in trap. ASan non ha prodotto un PASS; usare il risultato effettivo del controllo bounds. Archivio crashgenerazione29/boot808 conservato. R55b e prove successive senza nuovi crash.

R56 ha perso36 endpoint per collocazione insufficiente dei poll; il lettore ha rifiutato il rapporto. Raw272 parole salvate separatamente con stato incompleto. R57 ripristina la raccolta dopo ogni executor e raggiunge copertura completa. Preparazioni fallite, limiti IRAM respinti e ricevuti di installazione non riusciti restano nell'evidenza; non sono prove hardware riuscite. Nessun limite è stato aumentato. R58 finale8191B comprende l'intero callback, letterali e allineamenti, non soltanto il codice aggiunto.

## Prossimo piano, senza attribuzioni premature

1. Sullo stesso evento distinguere il task interrotto dal codice della VM: progettare una sonda minima che catturi identità del task e sequenza/target, con budget completo8192B e4096B dati. Confrontare con il task Runtime effettivo; un PC nel contatore di tempo da solo non identifica il task.
2. Separare ritorno dall'IRQ, chiamata del checkpoint e ingresso effettivo, evitando di introdurre un poll Flash fra i confini misurati. Identificare tutte le invocazioni, non il solo waitID. Metadati mancanti restano espliciti e nessun tempo viene scartato.
3. Correggere soltanto il tratto identificato, una variante normale alla volta,60s e stessi carichi; confrontare media, massimo, distribuzione, CPU e lavoro utile. Non reiterare R59 senza nuove evidenze. Regressioni pertinenti dopo un beneficio concreto.
4. Solo dopo i picchi affrontare il costo medio della ripresa. Non sostituire il vero `time_now` con il tempo di scadenza, non anticipare l'esecuzione utente, non mascherare IRQ.

La scrittura del bootloader/QIO non è stata eseguita in questa campagna. Il firmware corrente ha già `SPI_FLASH_AUTO_SUSPEND=y`: abilitarlo non è una nuova soluzione. Ogni eventuale prova QIO richiede prima copia verificata, identificazione reale della flash e piano di ripristino/compatibilità previsto dai documenti esistenti.

Evidenze ricostruibili in `tools/evidence/2026-12-28-wifi-and-timer/`: manifest, SDK, overlay deduplicati, rapporti grezzi/decoder, controlli delle risorse e ricevuti OTA compressi senza perdita. Credenziali e binari locali esclusi da Git. Stato hardware aggiornato in `TIMER_LATEST_STATE_2026-12-27.json`, ripresa in `TIMER_RESUME_2026-12-28.md`. Non aprire un secondo proprietario USB.
