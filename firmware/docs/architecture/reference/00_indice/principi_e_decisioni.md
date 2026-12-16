---
tipo: architettura
livello: 0
area: []
aggiornato: 2026-12-11
tags: [guida, decisioni]
---

# 0.1 · Principi e decisioni

[[00_indice|Indice]] · Indietro: [[00_indice]] · Avanti: [[glossario]]

| # | Principio o decisione | Perché | Dove |
|---|-----------------------|--------|------|
| 1 | Ogni strato parla solo con quello sotto; il Middleware solo con la HAL | Si cambia micro o scheda toccando solo BSP / Platform | [[strati_firmware]] (→ cap. 1) |
| 2 | Nessuna scelta di SDK o linguaggio nell'architettura | Resta una scelta di implementazione | [[strati_firmware]] (→ cap. 1) |
| 2b | Verso l'esterno si usano standard noti, fissati come standard della scheda | Flow, altre schede e moduli di terzi devono poter contare su un contratto stabile | [[standard_scheda]] (→ cap. 10) |
| 3 | Nessun sensore nel firmware: tutti i driver sono bytecode da Flow | Nuovi sensori senza riflashare; un solo metodo per tutti | [[funzionalita_blocchi#4 · Dispositivi]] (→ cap. 3) · [[dati_1_bytecode]] (→ cap. 7) |
| 4 | Quattro famiglie di accesso hardware: pin, bus, impulsi, tempo | Bastano per quasi ogni protocollo; i tempi stretti li fa una periferica | [[interno_11_accesso_io]] (→ cap. 8) |
| 5 | Classe = contratto, driver = implementazione | Il programma non cambia se cambia il sensore | [[dati_6_classi_dispositivo]] (→ cap. 7) |
| 6 | Posizione trasparente: l'utente non indica la scheda | In Flow si trascina il sensore, punto | [[esempio_temperatura_led]] (→ cap. 4) |
| 7 | Flow manda la topologia; il Middleware sceglie la strada locale o CAN | L'Application resta solo funzioni; gli strati bassi non decidono | [[interno_8_registro_dispositivi]] (→ cap. 8) · [[interno_12_scoperta_topologia]] (→ cap. 8) |
| 8 | Un solo bus interno publish/subscribe (signal/slot) | Stesso meccanismo per eventi, valori, CAN e Flow | [[interno_3_bus_interno]] (→ cap. 8) |
| 9 | Su CAN escono solo i topic con iscritti remoti | Banda del bus | [[interno_4_ponte_can]] (→ cap. 8) |
| 10 | Interrupt: parte immediata nel firmware, il resto nel protothread | Tempi certi senza bloccare l'interprete | [[sequenze_4_dispositivi]] (→ cap. 6) |
| 11 | Reazioni urgenti (corto) le fa Sicurezza, non il programma | Sicurezza anche col programma bloccato | [[interno_6_supervisore_sicurezza]] (→ cap. 8) |
| 12 | Interprete a ciclo continuo con cessione ogni N istruzioni | Nessun protothread blocca gli altri | [[interno_1_vm]] (→ cap. 8) · [[interno_2_scheduler]] (→ cap. 8) |
| 13 | Isolamento: un errore ferma solo quel protothread | Il resto continua | [[interno_1_vm]] (→ cap. 8) |
| 14 | Due slot per pacchetto e firmware, con ritorno automatico | Non si resta mai senza un programma o un firmware funzionante | [[interno_7_caricatore]] (→ cap. 8) · [[interno_16_aggiornamento_firmware]] (→ cap. 8) |
| 15 | Impostazioni solo da comandi di Flow | Nessun file di configurazione da gestire a mano | [[interno_15_avvio_impostazioni]] (→ cap. 8) |
| 16 | Limiti di sicurezza a due livelli: fisso della scheda e utente da Flow, sempre sotto il fisso | Nessun programma o impostazione può rendere la scheda pericolosa | [[sicurezza_1_modello]] (→ cap. 9) |
| 17 | Proposta: un segnale ha un solo proprietario, solo lui pubblica | Niente eco tra schede, niente conflitti | [[segnali_1_modello]] (→ cap. 9) |
| 18 | Proposta: nell'interrupt solo ora e scrittura in un anello; lo smistamento avviene fuori | Interrupt brevi e con tempo sempre uguale | [[segnali_2_consegna]] (→ cap. 9) |
| 19 | Il firmware non conosce le classi; il catalogo è un dato in Flow che cresce per aggiunta | Sensori nuovi, anche della community, senza aggiornare il firmware | [[dati_6_classi_dispositivo]] (→ cap. 7) |
| 20 | Ogni mezzo di comunicazione è un canale: USB, CAN e, più avanti, Wi-Fi e Bluetooth usano gli stessi messaggi e le stesse regole | Aggiungere un canale tocca solo la HAL e un piccolo adattatore | [[canale_1_collegamento]] (→ cap. 9) |
| 16 | Istruzioni, servizi e classi crescono solo per aggiunta | Programmi e driver vecchi funzionano sempre | [[dati_1_bytecode]] (→ cap. 7) · [[dati_6_classi_dispositivo]] (→ cap. 7) |
