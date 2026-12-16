# Primo collaudo USB reale — 16 dicembre 2026

## Scheda e perimetro

Scheda identificata via bootloader ROM: ESP32-S3 QFN56 rev0.2, flash integrata
XMC da 4 MB, PSRAM da 2 MB, quarzo da 40 MHz, USB nativa VID:PID 303a:1001. MAC hardware
`1c:29:04:c3:95:44`. Collegamento: sola USB al PC, senza carichi, sensori o
strumenti esterni. L'utente ha confermato che **questa revisione non monta la
matrice crossbar**. Nessuna assunzione sulla presenza degli altri componenti
è ricavata da questa prova. Il firmware completo e il BSP non sono modificati
per ignorare la matrice: le sue prove restano aperte per una scheda completa.

Non c'è un adattatore UART; quindi banner e console del banco, configurati
sulla UART, non sono osservabili sulla sola USB Flow. Non cambiare la console
o bypassare il controllo hardware per aggirare questa limitazione.

Prima del caricamento è stato letto un backup integrale di 4194304 byte, SHA256
`0dc8e79f4bbd9837d8f17e9e6050eed696530921d1fd215ab24a59458215decc`.
Il backup rimane locale e non è pubblicato: può contenere dati della scheda.
La lettura ROM ha riportato Secure Boot e Flash Encryption disabilitati;
non è una verifica delle credenziali radio. Nessuna eFuse è stata modificata.

## Difetto e piano confermato

La precedente variante usb_echo chiamava hal_safety_output_inhibit a freddo,
prima di hal_safety_alert_arm. La HAL restituiva HAL_INVALID_PARAM 0x0F05:
usb_echo_start non era raggiunto. Il sorgente e il disassemblato dell'immagine
precedente confermano l'ordine; i test del ciclo echo non esercitavano app_main.
Il difetto precedente è un riscontro sul sorgente/binario, non una nuova prova
fisica: quell'immagine non è stata caricata sulla scheda.

L'utente ha confermato il piano circoscritto prima dell'implementazione:
solo nella variante USB diagnostica, impostare VPORT e generatore a zero,
tutte le 16 righe in ingresso, creare una coda privata limitata a 4 HalCompletion,
armare Alert, inibire le uscite e infine avviare USB. Nessun nuovo task, accesso
alla matrice, cambio di pin, soglie, HAL pubblica o logica di produzione.
Ogni errore impedisce l'avvio dell'eco; gli errori sui valori sicuri non saltano
il tentativo di mettere in ingresso le altre righe. La coda resta viva per
l'ISR durante tutta la diagnostica; non viene cancellata mentre è registrata.

Decisione registrata come DEC-USB-20261216 in
[IMPLEMENTATION_NOTES.md](../docs/architecture/IMPLEMENTATION_NOTES.md).

## Verifiche software e SDK

La prova di regressione compila l'app_main reale con il solo confine HAL/RTOS
modellato: 10 casi, 9 fallimenti con il sorgente precedente,10/10 con la correzione,
sia normale sia ASan/UBSan. La HAL finta restituisce davvero errore se l'inhibit
precede l'arm, evitando di mascherare di nuovo il difetto.

L'integrazione CMake passa 3/3 gruppi per profilo normale e sanitizzato:
usb_echo_entry, usb_echo e usb_echo_client. Non è stata rieseguita l'intera
suite da 147 gruppi, né sono dichiarati nuovi risultati nativi o elettrici.
I quattro profili SDK 5.5.4 compilano; l'immagine diagnostica supera controllo
checksum/hash esptool e collocazione IRAM/DRAM dell'Alert.

L'immagine usb_echo cresce da 224448 a 241856 byte: ora include l'inizializzazione
reale di pin e protezione. SHA256:
`87f1a7b033f39f76474bf739f918743fd57d9fed98bbcd24b2d5f76b6de8710e`.
I profili board/bench/demo conservano dimensioni e payload eseguibili/dati:
il confronto completo rileva solo 65 byte diversi per ciascuno, tutti limitati
all'hash ELF nel descrittore e al checksum/hash finale dell'immagine. Lo
spostamento delle righe sorgenti cambia il debug ELF anche nei rami invariati.
Il primo controllo di uguaglianza binaria totale è quindi fallito; il confronto
successivo ne ha delimitato esattamente la causa, senza ignorare byte di codice.
I vecchi hash in final_verification.json restano storici e non vengono riscritti.

Report e hash dei cinque file diagnostici/test, dei log e delle immagini:
[evidence/2026-12-16-usb/verification.json](evidence/2026-12-16-usb/verification.json).

## Caricamento e risultato fisico HAL-08/1

Caricati tramite esptool bootloader, tabella partizioni, OTA-data iniziali e
applicazione diagnostica agli offset SDK 0x0/0x8000/0xf000/0x20000. Non è stata
cancellata l'intera flash. La configurazione è DIO 80 MHz/4 MB. La verifica del
trasferimento flash è riuscita; poi la scheda è stata riavviata nell'app.
Le impostazioni flash possono aggiornare header/hash del bootloader durante
il caricamento: gli hash dei file di input non sono una lettura indipendente
di ogni byte del bootloader già scritto.

Il client esistente tools/usb_echo.py, funzione echo, ha trasferito 40 blocchi
stop-and-wait da 256 byte. La verifica confronta ogni byte, non soltanto la
lunghezza. Il termine massimo è rimasto 5 s.

| Misura | Esito |
|---|---|
| Byte inviati/ricevuti | 10240/10240, identici |
| Durata osservata dal PC | 0.042856s |
| SHA256 inviato e ricevuto | 6bb5d55c077dd232f6ecc809b7f6ff7e4e3c92f73e9807b00f9b82e3bcb86d6c |
| Riga originale | HAL-08/1 superata sulla scheda indicata |
| Stato del ticket HAL-08 | Aperto: disconnessione/riconnessione e criteri comuni non provati |

Record della prova:
[physical-echo.json](evidence/2026-12-16-usb/physical-echo.json).
Le copie binarie inviata/ricevuta sono conservate localmente. La durata misura
il percorso USB complessivo visto dal PC; non certifica scadenze Safety o ISR.
Nessuna misura elettrica certifica qui VPORT, HiZ o accuratezza analogica.

## Stato lasciato e passi successivi

Sulla scheda resta la diagnostica usb_echo corretta, non il firmware Flow.
Non avvia VM, radio o contesti applicativi; non usa la crossbar. La prova non
certifica isolamento della matrice, protezione da un corto o transizioni delle
righe con alimentazione reale. Non effettuare prove distruttive o provisioning.

Restano 51 delle 52 righe fisiche originarie. Per HAL-08/2 servono disconnessione
fisica e osservazione degli eventi del firmware: una semplice chiusura della
porta seriale non è un'estrazione del cavo né prova USB_DISCONNECTED/CONNECTED.
Per il banco serve un adattatore UART e il pinout confermato; per gli altri
collaudi servono gli strumenti/sensori/altre schede richiesti e, dove previsto,
la matrice montata. PRG-01 e gli altri punti di architettura non sono risolti
da questo piano. Nessun requisito viene eliminato perché manca un componente.
