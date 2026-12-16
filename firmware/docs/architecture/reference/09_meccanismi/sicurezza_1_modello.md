---
tipo: architettura
livello: 9
area: [sicurezza, righe]
aggiornato: 2026-12-11
tags: [architettura, area/sicurezza, area/righe, firmware, meccanismi, sicurezza]
---

# 9.7.1 · Supervisore di sicurezza · Modello

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[righe_3_esempi]] · Avanti: [[sicurezza_2_intervento]]

**Parte da:** [[interno_6_supervisore_sicurezza]] · [[interno_13_alimentazione]] (cap. 8), che descrive il componente da solo. Qui si scende di un passo: regole, stati, casi limite ed esempi con gli altri componenti.

Il Supervisore protegge scheda, breadboard e componenti, qualunque cosa faccia il programma. Qui: cosa controlla, con quali limiti e con quali stati.

## Cosa protegge

| Cosa | Pericolo | Come si accorge |
|------|----------|-----------------|
| Uscita di alimentazione delle righe | corrente totale troppo alta | misura di corrente + allarme hardware |
| Una riga | corto o corrente oltre il previsto | misura di tensione e corrente |
| Combinazione vietata su una riga | collegata a VCC e GND insieme | controllo prima di ogni cambio |
| Matrice e generatore | corrente oltre il limite dell'interruttore | controllo prima del collegamento |
| Alimentazione disponibile | sorgente che non regge | stato dell'alimentazione |

## Limiti a due livelli

| Livello | Chi lo fissa | Si può cambiare? |
|---------|--------------|------------------|
| Fisso | la scheda (dall'hardware) | no |
| Utente | Flow, nelle impostazioni | sì, solo sotto il fisso |

Per ogni limite ci sono due soglie e un filtro di tempo:

| Soglia | Effetto |
|--------|---------|
| Avviso | evento, LED, notifica; nulla si stacca |
| Intervento | l'uscita o la riga si stacca e si blocca |
| Filtro di tempo | l'intervento scatta solo se la soglia è superata per un tempo minimo (picchi brevi ignorati) |

L'allarme hardware non ha filtro: interviene subito.

## Stati di un'uscita

```mermaid
stateDiagram-v2
    [*] --> Normale
    Normale --> Avviso: oltre la soglia di avviso
    Avviso --> Normale: rientrata
    Avviso --> Intervento: oltre la soglia di intervento per il tempo minimo
    Normale --> Intervento: allarme hardware
    Intervento --> Bloccata: staccata
    Bloccata --> Normale: ripartenza, causa sparita
```

## Regole

| # | Regola |
|---|--------|
| K1 | Il Supervisore non dipende dal programma utente |
| K2 | Il programma può chiedere un cambio di riga; il Supervisore può rifiutarlo |
| K3 | Nessuno scavalca il limite fisso |
| K4 | Dopo un intervento si riparte solo con un comando esplicito |
| K5 | Ogni intervento va nel log e nella scatola nera |

## Collegamenti
- Comportamento atteso: flussi (cap. 5) — prima, per ripassare: [[flussi_2_sicurezza]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_6_supervisore_sicurezza]] · [[interno_13_alimentazione]]
- Scheda reale e standard (cap. 10) — più avanti: [[mappa_hardware_backbone]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D2 · Soglie di corrente su VPORT/righe (corrente data al circuito, non al micro): **limite utente predefinito 300 mA, alzabile da Flow fino al limite fisso; avviso all'80% dell'intervento; Alert hardware a 1,3× il limite utente; limite fisso da misurare (R_ISET 3,6 kΩ)**
- D1 · Ciclo di sicurezza e filtro di tempo: **ciclo 1 ms, filtro 10 ms; allarme hardware senza filtro**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
