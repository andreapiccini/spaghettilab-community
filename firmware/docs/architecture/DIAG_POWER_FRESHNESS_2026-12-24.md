# Diagnosi locale FW-RAD-FRESH-01 — piano prima del codice

L'utente autorizza diagnosi, correzione senza allargare le soglie, prove brevi,
cicli con ADC e prosecuzione dei collaudi. Riferimento fisico d241, ticket
[FW-RAD-FRESH-01](../backlog/POWER_FRESHNESS_RADIO_RESTART.md).

Tre cicli brevi con sola telemetria pubblica sono passati sul riferimento:
il guasto intermittente resta aperto. La consegna Flow accorpa i valori, quindi
gap fra messaggi non dimostrano l'età effettiva usata da Safety.

## Classificazione e perimetro

Strumentazione privata di banco nei proprietari esistenti Power e Safety;
nessuna correzione funzionale o modifica architetturale in questo passo.
Flag nuovo `SBB_DIAG_POWER_FRESHNESS`, defaultOFF. Power scrive solo i suoi
contatori; Safety scrive solo la sua copia del primo intervento sotto il lock
già esistente. Nessun lettore firmware, API, protocollo, task, core, priorità,
coda, lock, contratto di buffer o formato persistente nuovo. Lettura dei soli
metadati tramite debugger, fuori dalle finestre funzionali e con identità esatta.

Power: massimo intervallo fra giri, ritardo dopo la scadenza nominale, attesa
fra invio e avvio fisico della coppia, ritardo fra completamento e consumo,
massimo intervallo fra misure e riferimento temporale del massimo.
Safety: timestamp intervento, timestamp misura copiata, età, causa, righe e stato.
Sono osservazioni: non cambiano ammissione, validità, scadenze o recupero.

Budget: al massimo64B di metadatiPower e32BSafety (96B logici); fino a128B di
incremento statico ammesso includendo allineamento. Zero allocazioni dinamiche,
IRAM aggiuntiva, code/task/stack configurati. Rivedere frame generati; incremento
atteso massimo32B nelle funzioni coinvolte. DefaultOFF elimina la diagnostica.

## Verifica e ripristino

SDK/config e tutti gli altri flag identici a d241; controllare differenza macro,
sezioni e simboli. Compilare e caricare una volta con OTA normale, confermaSDK
e guardie esistenti. Tre cicli brevi con ADC, poi altri cicli brevi solo se
necessari a riprodurre l'intermittenza. Registrare Fault immediatamente; fermare
carico/radio e salvare contatori prima di recupero/reset. Nessun debugger durante
il carico. Non dedurre WCET o CPU da questa diagnostica.

Periodo100ms, freschezza150ms, cap coppia3000µs e tutte le altre soglie invariati.
Nessuna nuova regola Safety applicata. Identità d241 e relativo ELF conservati
come ripristino; togliere il flag prima della promozione finale. Se i dati indicano
una correzione di task/priorità, ownership o altri contratti, documentare un piano
concreto e rispettare la conferma preventiva prevista daAGENTS.md. Questa diagnosi
non approva anticipatamente una correzione architetturale né chiude il ticket.

## Estensione osservativa dopo la riproduzione

Sul binario67aa: pausa del proprietario77457us, età al fault166353us,
intervallo fra campioni173578us; failure/retry0. È accaduto durante il secondo
startWi-Fi, prima di BLE. La propostaClaude-067 attribuisce la pausa al calcolo
standard SDK della chiave WPA2; manca ancora la durata diretta della chiamata.

Seconda variante di sola osservazione: wrapper trasparente della funzioneSDK
`pbkdf2_sha1` in Platform, per SDK5.5.4. Passa sempre gli stessi argomenti alla
funzione originale e restituisce lo stesso risultato. Non modifica algoritmi,
parametri, output, credenziali, modalità WPA o priorità. Non registra input né
output; soltanto orari, durata, numero chiamate e priorità corrente del singolo
taskSDK `wifi` (unico scrittore dei metadati).32B statici ulteriori, totale128B
logici e fino a144B includendo allineamento; zeroIRAM/allocazioni/task/lock.
Tutto escluso con il flag diagnosticoOFF, compresa l'opzione di linkwrapper.
Verificare il collegamento effettivo e la firmaSDK, non usare callback arbitrarie.

Cinque cicli BLE senza Wi-Fi, lettura dopo Stop/Delete, poi cinque Wi-Fi senza
BLE e nuova lettura. I massimi sono cumulativi dal boot: indicare i tempi dei
massimi, i confini delle finestre e gli eventuali intervalli di debugger fuori
prova. SDK e tutti gli altri flag invariati. Nessuna correzione funzionale finché
la causa non è confermata; eventuale cache di credenziali richiede un piano e
approvazione specifici per ownership/lifetime e compatibilità WPA3, che èON.

## Correzione del metodo prima di attribuire la causa

Observer49f2:5BLE+ADC PASS, Wi-Fi solo fallisce al terzo start. DerivazioneSDK
misurata67567us/priorità23 su due chiamate completate. Il nuovo fault è però
62558us dopo la richiesta del terzo start; il vecchio observer scriveva l'inizio
solo dopo il ritorno. Non basta per escludere una chiamata interrotta o un'altra
fase di inizializzazione. Inoltre il massimoPower a19854591us è successivo alla
lettura debuggerBLE, prima della finestraWiFi: quel massimo è contaminato dal
fermo diagnostico e NON va attribuito al driver.

Variante osservativa successiva: pubblicare nei metadati SDK l'inizio della
chiamata prima di eseguirla, con last_us=UINT32_MAX mentre non è ritornata.
Aggiungere nella sola Platform un ring privato di64marcatori (timestamp32 e
IDfase),512B più8Btestata, scritto solo dal workerWiFi. Registrare entrata/uscita
SDKstart/stop, senza argomenti, password, chiavi o valori restituiti sensibili.
Nessun lettore firmware né nuovo contratto o chiamata fra moduli.

Totale diagnostica648B logici, budget statico704B includendo allineamento,
zeroIRAM/task/queue/allocazioni. Solo flag di bancoOFF di default. Una finestra
WiFi conADC e nessun debugger intermedio, metadati dopo Stop/Delete. Interpretare
il ring rispetto al fault e al clock del dispositivo; non usare un massimo
cumulativo appartenente a un'altra finestra come prova della causa. Nessuna
correzione funzionale applicata in questo passo.
