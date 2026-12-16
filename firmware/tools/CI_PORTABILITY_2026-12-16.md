# Correzione di compilazione Linux — 16 dicembre 2026

La prima [CI pubblicata](https://github.com/andreapiccini/spaghettilab-community/actions/runs/49760961798)
del commit3bc7290 è fallita: GCC segnala NULL non dichiarato in
platform/sim/hal_capture_sim.c. Il job board ha compilato l'immagine ESP ma
si è fermato sulla stessa compilazione SIM richiesta dall'audit Flow.
Non è quindi una campagna CI superata.

Aggiunto soltanto `#include <stddef.h>`, header standard che dichiara NULL,
senza cambiare istruzioni, dati, interfacce o scadenze. Il file appartiene al
simulatore: non modifica il binario diagnostico già provato sulla scheda.
Questa correzione di portabilità è separata dal piano DEC-USB-20261216.

Dopo l'include, compilano i target platform_sim, meter e diagnostica; passano
5/5 gruppi CTest normali e5/5 ASan/UBSan, incluse le nuove prove dell'entry.
Esiti e durata: [portability.json](evidence/2026-12-16-usb/portability.json).
Le prove locali non attestano GCC sul runner: l'esito Linux richiede la nuova
esecuzione GitHub. I due criteri CI originali restano aperti, incluso quello
del binario scaricabile che il workflow senza upload non soddisfa.
