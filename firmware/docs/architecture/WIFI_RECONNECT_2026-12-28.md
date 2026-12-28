# Ripristino del banco Wi-Fi — 28 dicembre 2026

Il mancato collegamento non richiede una correzione del firmware. La rete a
2,4 GHz usa la credenziale fornita in precedenza dall'utente per quella rete,
non quella comunicata successivamente. Le credenziali restano esclusivamente
nel file privato di banco, escluso da Git.

## Evidenze e separazione delle cause

- Mac: SSID a 2,4 GHz, canale 11, RSSI circa −45 dBm; WPA2-Personal e
  modalità di transizione WPA3 annunciate.
- R38, firmware R13 con soli metadati temporanei: SDK/HAL di inizializzazione
  OK, zero allocazioni fallite, minimo DMA 58.355 byte. Mancato collegamento
  con motivi SDK AUTH_EXPIRE, CONNECTION_FAIL e HANDSHAKE_TIMEOUT.
- R39, identiche credenziali e configurazione, sola priorità Wi-Fi riportata
  a 23: mancato collegamento ancora presente. Questa modifica non risolve
  ed è stata scartata.
- R39, medesima immagine, sola credenziale sostituita con quella già fornita
  per la rete esatta: CONNECTED e GOT_IP osservati, Wi-Fi e BLE READY.
- Ripristino esatto R13, SHA256
  `4b29fd9b49f07445c54bbfd2c90a7ba2e208fd7d73842bc86b1991bf4eaffd3f`,
  priorità Wi-Fi 3: nuovo collegamento Wi-Fi/BLE READY in 7,35 secondi
  complessivi, inclusi osservazione e pulizia.

La sola interpretazione dei codici di disconnessione non provava una
password errata. Il confronto fisico con una sola variabile cambiata e la
conferma sul firmware normale hanno isolato il problema delle credenziali.
Non sono stati modificati autenticazione, cifratura, eFuse, timeout, soglie,
SDK, capacità, stack o frequenze. Nessuna nuova politica di scheduling.

## Ripresa timer

I risultati storici su altra rete restano storici. Prima di nuovi confronti
si esegue un riferimento fisico di 60 secondi sulla rete attuale, con il
pacchetto fisso e le due radio READY. Target extra medio e massimo osservato
strettamente sotto 10 µs, ancora aperto. Il ripristino Wi-Fi non costituisce
una correzione del timer né una nuova qualifica generale.

Evidenze locali: `work/wifi-priority-r39-2026-12-28/` e
`work/timer-r13-return-after-r39-2026-12-28/`. Non archiviare la sottocartella
`private/` in Git.
