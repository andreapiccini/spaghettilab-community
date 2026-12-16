# Addendum ai ticket: matrice opzionale

**Follow-up successivo CPU240/USB30ms approvati:** il firmware completo supera600s/un solo Hello, ExitSafe,60s senza Flow, USB10KiB e nuovo avvio dopo ciclo fisico; lasciato inIdle senza programma e senza matrice. [Prove e limiti correnti](../../tools/USB_LINK_2026-12-16.md). Le consegne diagnostiche e i blocchi descritti sotto sono checkpoint storici; non chiudono comunque carichi/criteri fisici ancora aperti.

Decisione utente DEC-MATRIX-20261216. Non rinumera i 106 ticket né riscrive le
256 righe originali. Le vecchie attestazioni e i loro hash restano storici;
questa è una revisione esplicita di requisito con prove separate.

| Percorso / ticket | Revisione approvata | Stato e prova |
|---|---|---|
| SYS-02, verifica di avvio | Il controllo U77 0x21 è opzionale: soltanto NACK esplicito identifica la variante senza matrice. 0x40/0x20/0x22 restano obbligatori | Test startup con/senza, guasti e confine SDK; Info assente osservato sul banco, avvio stabile non ancora provato |
| HAL-05 / HAL rows | Sonda indirizzo dedicata, cache atomica e isolamento del solo blocco assente | Nessuna coda/task/capacità aggiunta; probe distingue IO/timeout/NACK; correlazione/coda piena testate |
| ROW e comandi manuali Flow | NET non disponibile senza matrice, preflight dell'intero batch e ricontrollo Runtime | Test di richiesta mista senza mutazioni parziali, normale e nativo/sanitizzato |
| GEN | Solo riferimento interno bufferizzato subordinato alla matrice; PWM diretto resta disponibile | Test assente/UNKNOWN/presente, nessuna uscita dal riferimento rifiutato |
| COM / Flow | Info 11..13 additivi e filtro per scheda/sessione | Roundtrip C/Python, legacy/UNKNOWN e pulizia cache; GUI futura da integrare |
| HLT / SYS-03, banco | Riavvii watchdog e log SYS_OUT_OF_MEMORY nel firmware completo | Runtime non creato: blocco massimo interno 11860B contro stack 16384B; variante RMT per-riga da 16 KiB successivamente approvata, in verifica. Nessun bypass |

Vedere [contratto normativo](../architecture/OPTIONAL_MATRIX.md) e
[report delle prove](../../tools/MATRIX_VARIANT.md). Il rilevamento della variante
non chiude automaticamente criteri fisici su CH446, generatore, Safety o OTA.
Restano 51 righe fisiche originali aperte e nessun ticket integralmente accettato.
