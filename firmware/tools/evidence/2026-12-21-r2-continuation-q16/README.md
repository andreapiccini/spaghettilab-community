# Continuazione prioritaria — confronto Q16

21 dicembre2026. Stessa politica approvataDEC-R2-DEADLINE-CONTINUATION,altro
parametro16 già supportato daR2; il piano dice inizialmenteQ8. Nessun altro
cambiamento di sorgente/clock/configurazione/guardie. [Perimetro](authorization.md).

Immaginebb22b1cbd9abb48deeb9f9a17bebe6788cca20e14b7c9a29bdc07b89b7d88b10,
1429248B,base8e58cf1;caricata e notificaSDK direttamente osservata,boot286.
4gruppi ASan/UBSan mirati eSDK/audit passati;0Bstatici/frame/IRAM,+28Btesto rispetto
al R2Q16genitore442603. [Installazione](installation.json).

60s relativo:singolo1/1000oltre+1ms,max1644µs,mediana298,5µs;concorrente
4/1000,4/200,0/50,max1253/1248/824µs. Nessun anticipo. Calcolo30671,090iter/s.
VM07originale600eventi60s:0fuori±1ms,max698µs,ordinati e completi,fase indipendente.
Lifecycle/StopDelete/Idle/righe e boot/archivio verificati. **Non adottato**,perché
il requisito relativo rimane fallito. Non eseguiti32contesti/watermark fisici:
nessuna estensione di qualifica di una variante già esclusa.

[Rapporto completo,confronti e ripristino](../2026-12-21-r2-continuation/README.md).
Riferimento25d53recuperato/identificato boot289,60s+funzionali passati,USBchiusa.
Nessun main/tag o criteriooriginale chiuso.

## Riproduzione dei pacchetti

Sorgenti `.sbs` dei tre carichi conservati nelle rispettive cartelle. Ricompilati
con `tools/asm/asm.py` e confrontati byte per byte con entrambi gli input fisici:
[hash e comandi](program-inputs.json). Generare gli `.sbp` in una cartella scratch.
I controller sono prove di banco con `EXISTING_CLIENT` iniettato e una sola
connessione proprietaria; i percorsiSDK/Mac nei manifest sono storici e vanno
adattati. Non eseguirli alla cieca né riusare i risultati esistenti: verificare
assetto,immagine/flag,UID,Idle/righeisolate,permessi della sessione e archivio.
