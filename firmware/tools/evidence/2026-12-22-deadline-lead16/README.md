# Risveglio anticipato16µs —22dicembre2026

BINd156782cb29a3f72b216e4587be1da5100357df94481fc01e0aa614a1ca5943b,
SDK confermato boot375. Stessa SDKconfig, bitmap+recordermodello10B+22IRAM.
FlagDEADLINE_LEAD_16US_ON sperimentale, defaultOFF. HALprogramma sveglia16µs
prima, conserva iltarget e attende fino alla scadenza vera adack, conIRQabilitati.
`wake_waits now>=wake_us` e controlliammissibilità originali restano.

Due finestre integrali60s:34970/34996sample,medie52,981985/52,585810µs,
min7, massimi946/578.69966aggregate,media52,78383circa,0anticipi/oltre+1ms,
6970oltre100µs. Contro68,166836 della22senzaanticipo:circa−15,38µs medi.
Non è garanzia hardrealtime o CPUmisurata. Il piccoflash storico21ms non è
risolto né eliminato dai risultati. Costo attesa attiva al più16µs perrisveglio,
boundteorico1,6% diCore1 a1kHz; percore reale nonmisurato (CPUPROFILEOFF).
Nessun heap/statico aggiuntivo; codiceack+78B/arm+20B riusa allineamentoIRAM,
allocazione totaleR2sempre7424B. Nessun nuovotask/API/SDKsetting/capacità.

Fonte/profilo congelati nelmanifest; samplerallocationtransactionOFF. Guardie
Start/Pause/Stop/Delete,16righe isolate,INFO/boot/archivio invariati nelle prove.
Regressioni32contesti/VM07/concorrenza passate sulla22senzaanticipo, NONancora
trasferibili automaticamente a16. Variante candidata, nienteadozione/main/tag.
Segue prova32µs separata, non modifica a posteriori queste misure.
