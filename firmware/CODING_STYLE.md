# Stile del firmware

Questo standard vale per i sorgenti mantenuti da Spaghetti LAB. Il riordino del
27 dicembre 2026 preserva l'architettura e le interfacce: non autorizza cambi di
comportamento, risorse, priorità, capacità o soglie.

## C e header

- Quattro spazi, nessun tab; massimo indicativo di 100 colonne.
- Graffe Allman, sulla riga successiva, per funzioni e blocchi di controllo.
- Una istruzione per riga. Anche i rami di una sola istruzione devono avere graffe e corpo a capo.
- Una dichiarazione completa per ciascuna variabile, compresi membri di strutture,
  globali, locali e puntatori. Scrivere `uint8_t kind;` e `uint8_t transport;`,
  mai `uint8_t kind, transport;`. Anche i prototipi di funzione sono separati;
  ciascun parametro dichiara esplicitamente il proprio tipo.
- Non usare l'operatore condizionale `?:`: preferire `if`/`else` con passaggi
  espliciti. Conservare valutazione pigra, tipi, qualificatori e ordine dei
  controlli. Non valutare entrambe le alternative per accorciare il codice.
- Negli elenchi di oggetti e negli array usare una voce per riga. Le matrici
  numeriche possono mantenere una riga per ciascuna riga della matrice.
- Separare con una riga vuota i cicli dal lavoro precedente e le definizioni di
  funzione tra loro. Non aggiungere righe vuote inutili all'inizio dei blocchi.
- Spazi intorno agli operatori e dopo le virgole; `if (condition)` e `call(value)`.
- Puntatore vicino al nome: `const uint8_t *data`.
- Una responsabilità riconoscibile per funzione; nomi espliciti e commenti brevi
  su scopo, proprietà dei dati, invarianti e motivazione. Non commentare ciò che
  il codice dice già. Evitare di introdurre refactoring logici durante il formato.
- Non modificare ordine degli include, espansione delle macro, stringhe o
  codice assembly per ottenere un aspetto più uniforme. Le macro e i frammenti
  con direttive condizionali richiedono attenzione: inserire comunque le graffe
  correttamente in ogni configurazione, senza cambiare espansione o flusso.

Esempio:

```c
static ErrorCode updateReading(RowId rowId, uint32_t *sampleCount)
{
    if (sampleCount == NULL)
    {
        return HAL_INVALID_PARAM;
    }

    /* Conserva la proprietà della riga fino al completamento. */
    return acquireReading(rowId, sampleCount);
}
```

## Nomi e compatibilità

| Elemento | Convenzione |
|---|---|
| Nuove variabili, parametri e funzioni interne | `camelCase`: `rowId`, `sampleCount`, `updateReading` |
| Tipi | `PascalCase`: `CaptureRequest`, `RowState` |
| Costanti e macro | `UPPER_SNAKE_CASE`: `MAX_CAPTURE_SAMPLES` |
| Booleani nuovi | Nome che esprime una condizione: `isReady`, `hasPendingWork` |
| Indici di cicli brevi | `i`, `j` ammessi quando il significato è evidente |
| API C già pubbliche e SDK/POSIX | Conservare i nomi esistenti, spesso `module_action` |
| Protocolli, file generati, callback esterne e simboli diagnostici/linker | Conservare il contratto esistente |
| Test | Conservare i nomi richiesti dal framework e i relativi identificatori |

Non rinominare un'API o un simbolo osservato per renderlo esteticamente uniforme.
Una migrazione di un contratto condiviso richiede il piano e l'approvazione
previsti da AGENTS.md. I globali già consumati da strumenti di diagnosi e gli
identificatori wire/persistenti sono eccezioni intenzionali. Per nuovi nomi
interni applicare la convenzione, senza propagare eccezioni inutilmente.

La mappa delle rinomine interne effettuate è conservata con le evidenze del
riordino. Nomi e riferimenti sono stati cambiati insieme; file, ID, stringhe,
formati e selettori del linker sono rimasti stabili.

## Python di supporto

PEP 8 e Black: quattro spazi, 100 colonne, `snake_case` per funzioni/variabili,
`PascalCase` per classi. Non applicare le convenzioni C alle API Python. Non
modificare il testo generato dai tool o l'interfaccia di Flow durante il formato.

## Comandi riproducibili

Dalla cartella `firmware`:

```sh
python3 -m venv .venv-format
.venv-format/bin/python -m pip install -r tools/requirements-format.txt
PATH="$PWD/.venv-format/bin:$PATH" python3 tools/format_firmware.py --apply
PATH="$PWD/.venv-format/bin:$PATH" python3 tools/format_firmware.py --check
```

Il controllo rifiuta condizionali senza graffe, operatori `?:`, dichiarazioni multiple
e più istruzioni sulla stessa riga. Verifica anche elenchi e spazi prima dei cicli.
I separatori delle clausole nel normale header `for` non sono istruzioni distinte.

Il controllo usa clang-format 19.1.7 e Black 25.1.0, con configurazione versionata.
Non rinomina automaticamente gli identificatori: le rinomine sono revisioni
separate. I nuovi file devono essere aggiunti a Git prima del controllo; i file
non tracciati dell'utente non vengono modificati.

Sono esclusi fornitori, prodotti generati, SDK e copie storiche delle prove in
`tools/evidence/`. Non riformattare le evidenze: devono continuare a descrivere
l'immagine e i sorgenti con cui furono raccolte.

## Verifica delle modifiche

Per modifiche C/Python eseguire il controllo di stile e le verifiche proporzionate
indicate in CONTRIBUTING.md. Una build o il formatter non provano da soli le
funzioni fisiche. Per il riordino globale sono richieste compilazioni, regressioni
e verifica che non siano stati introdotti cambi logici; il timer si riconfronta
sulla scheda dopo la ricompilazione, senza ereditare misure da un hash precedente.
