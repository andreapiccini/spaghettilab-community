# Riordino leggibilità — istruzione esplicita Andrea,27dicembre2026

Priorità corrente:uniformare tutto il sorgente firmware mantenuto dal progetto,
pushare e poi riprendere il timer. La prova fisica giàinvolo èstata completata
prima del riordino:wait/coldsplitc2a41a82,38276attese/media7,702424µs/max77,
45oltre50 e0oltre80/100. Consolidamento ancoraaperto;owner153inattivo dopo15.
Checkpoint codice/prove pre-riordino9f56d2e;non sovrascrivere artefatti/evidenze.

## Perimetro e standard

C/header/frammenti:4spazi,graffeAllman,una istruzione perriga,spazi operatori,
100colonne,blocchi condizionali espliciti quando il formatter li può inserire
senza attraversare direttivepreprocessore. Includeordinati comeprima,macrocorpi
conservati perché l'ordine/espansione puòessere semantico. Commenti brevi su
scopo,invarianti e motivazione;non cambiare l'architettura per fare pulizia.
Python:PEP8/Black,4spazi,100colonne;API Python e nomi dei test conservati.

CamelCase per nomi interni rinominabili inmodo meccanico;PascalCase tipi,
UPPER_SNAKE_CASE costanti/macro. Compatibilitàprima:APIpubbliche,SDK/POSIX,
strutture/nomi dei protocolli,ISR/linker/assembler,simboli diagnostici e globali
osservati non vengono rinominati. Mappa revisibile delle rinomine interne,
nessuna modifica stringhe,messaggi,ID,formati,ISA,pinout o percorsi dei file.
Nessun movimento di funzioni fra moduli o cambio di risorse/soglie/priorità.

Esclusi fornitori(nanopb/libcanard/o1heap/regulatedtypes),prodotti generati,
copie storiche in tools/evidence,SDK ed eventuali file dell'utente nontracciati.
Per i file generati modificare il generatore conpiano separato,non questo output.
Il formatter riproducibile e la guida valgono per le modifiche successive.

## Conservare il comportamento

Prima snapshot di tutti i file toccati. Rinomine conservative:riservare nomi
presenti in headerpubblici/SDK/fornitori,direttivepreprocessore,stringhe,tooling,
selettori linker e simboli ELFglobali/dati;evitare collisioni con nomi giàpresenti.
Verifica lessicale inversa delle rinomine e del formato:C ammette soltanto
spazi/commenti e graffe aggiunte;Python confronta ASTsenza posizioni. Le graffe
non devono cambiare il controllo di flusso:buildSDK e suitehost pertinenti,
revisione degli edit a macro/if e nessuna promozione da sola formattazione.
Il controllo lessicale non è una prova universale di equivalenza semantica.

Compilare il profilo di banco e baseline,controllare memoria/IRAM,eseguire suite
host previste per modifica globale. Dopo ilpush riprendere confronto fisico60s
sul firmware formattato e8regressioni timer/comandi pertinenti;nomi/sorgente
cambiati non certificano la vecchia misura. Nessun main/tag/release.


## Precisazioni esplicite dell'utente applicate

Nessun if/else compatto,sempre corpo congraffe anche a una sola istruzione;
nessuna riga con assegnazione e return consecutivi;spazi intorno aoperatori e
assegnazioni. Anche le15macrostatement e i rami con# if sono statirivisti.
I guardcondizionali manuali sono confrontati in72configurazioni preprocessate:
stessi token diistruzione salvo graffe,oltre alla verifica inversa delle rinomine.
Auditdedicato:0violazioni su547C/header/frammenti;Python68file. Aggiunti10commenti
brevi suinvarianti e sequenze complesse,senza spiegazioni riga perriga.
161regressioni iniziali passate,compilazioneSDK passata;ultimi ritocchi ricompilati
e verificati separatamente. Le evidenze finali distinguono ciascuna immagine.
