# Profili del compilatore — confronto R2 approvato

Stato: confronto sperimentale, nessuna scelta di produzione qualificata. Il default resta `sdk-default`; main71a75b3 e il firmware completo già collaudato rimangono il riferimento. Vedere [decisione R2](../docs/architecture/PROPOSED_COMPILER_OPTIMIZATION_R2.md) e [piano e gate originali](../docs/architecture/PROPOSED_COMPILER_OPTIMIZATION.md).

## Ambito

`SBB_FIRMWARE_OPTIMIZATION` è una scelta CMake del progetto:

| Valore | C/C++ dei componenti del progetto | SDK |
| --- | --- | --- |
| `sdk-default` | nessun override, attualmente `-Og` | Debug `-Og` |
| `performance` | `-O2` PRIVATE | Debug `-Og` |
| `size` | `-Os` PRIVATE | Debug `-Og` |

L’helper ammette soltanto librerie statiche in `app`, `middleware`, `platform`, `lib`, `bsp`; esclude SDK, managed components, interfacce header-only, assembly e bootloader. Wrapper dei task e assertion level2 devono restare attivi. Non cambiare la choice SDK in Performance/Size: con questa versione SDK si perderebbe il wrapper della baseline.

## Riproduzione di una build isolata

Usare ESP-IDF5.5.4 e gli stessi tool della baseline, dalla directory `firmware`. Scegliere una directory nuova per ogni variante e profilo. L’esempio presume una build baseline `board` già qualificata e usa la sua configurazione completa, incluse le opzioni disabilitate. Sostituire il percorso di esempio prima di eseguire.

```sh
SBB_BASELINE_BUILD=/percorso/assoluto/baseline/board
SBB_TRIAL_BUILD="$PWD/build/compiler-performance-board"
mkdir -p "$PWD/build"
mkdir "$SBB_TRIAL_BUILD"
cp "$SBB_BASELINE_BUILD/sdkconfig" "$SBB_TRIAL_BUILD/sdkconfig"
cmake --preset board -B "$SBB_TRIAL_BUILD" \
  -DSDKCONFIG="$SBB_TRIAL_BUILD/sdkconfig" \
  -DSBB_FIRMWARE_OPTIMIZATION=performance
cmake --build "$SBB_TRIAL_BUILD"
python tools/check_compiler_profile.py "$SBB_TRIAL_BUILD" \
  --baseline "$SBB_BASELINE_BUILD" --require-elf \
  --output "$SBB_TRIAL_BUILD/compiler-audit.json"
```

Il tool `xtensa-esp32s3-elf-nm` deve essere nel PATH dell’ambiente ESP-IDF; in alternativa passare `--nm /percorso/al/tool`. Ripetere con `size` e con i profili `bench`, `demo`, `usb_echo`, usando ogni volta la corrispondente configurazione baseline. Non usare il preset di build dopo aver personalizzato `-B`: compilare esplicitamente quella directory, come nell’esempio.

`sbb-compiler-profile.json` descrive i componenti effettivamente selezionati. Il verificatore legge anche `compile_commands.json`, la configurazione SDK e l’ELF: un’etichetta di profilo da sola non prova quali opzioni siano state applicate. Una differenza SDK, un’ottimizzazione propagata all’SDK, un override inefficace o la soppressione dei controlli interrompe la qualificazione. Conservare il tentativo e investigare la causa; non aggiungere eccezioni per rendere verde il confronto.

## Prove e cambio del default

`python tools/test_compiler_profile.py` verifica il meccanismo CMake reale e casi negativi del controllo; è anche registrato in CTest come `compiler_profile_build_guard`. Questi controlli non sostituiscono le suite funzionali normali/sanitizzate/concorrenti, i quattro profili SDK, IRAM, dimensioni/risorse e trasferimento dell’immagine. I test host devono registrare compilatore e SDK host effettivi. Su questo Mac la baseline usa CLT21 e MacOSX26.5.sdk: un guasto pre-main del runtime ASan Xcode17 è stato riprodotto anche senza codice firmware; non autorizza a disabilitare ASan/UBSan.

Prima di installare un candidato servono i gate software; prima di sceglierlo servono tutte le prove fisiche del piano R2, inclusi risorse, continuità, OTA sana, conferma durevole, rollback e ripristino. Ricalcolare gli indirizzi diagnostici dal suo ELF. La misura con debugger è separata dai collaudi dei tempi. Una build riuscita non prova CPU sotto5%, stack sufficiente, corretto boot o rollback.

Pubblicare la scelta e cambiare il default soltanto dopo beneficio misurato e assenza di regressioni. Nessun beneficio significa mantenere la baseline. Conservare manifest, tentativi, limiti originali e criteri non soddisfatti. Modifiche oltre il meccanismo e i gate approvati richiedono un piano e conferma dell’utente secondo [CONTRIBUTING](../CONTRIBUTING.md).

## Estensione SDK Size approvata il18 dicembre2026

DEC-SDK-SIZE-20261218 aggiunge `size-with-sdk`: progetto e componenti statici SDK C/C++ con-Os, **configurazione di protezione SDK sempre Debug**. Assembly, bootloader, managed components e componenti esterni restano esclusi. Il default resta `sdk-default` finché il nuovo profilo non supera i gate. Non confondere `size` (R2, SDK-Og) con `size-with-sdk`.

Per questo profilo `check_compiler_profile.py` richiede la baseline e confronta tutti i comandi: oltre alle ottimizzazioni e ai metadati di versione attesi, gli altri flag e le unità compilate devono coincidere. SDK root verificata dal project_description; configurazioni complete e wrapper/assertion verificati come prima. [Piano approvato](../docs/architecture/PROPOSED_SDK_SIZE_OPTIMIZATION.md), [misure per core precedenti](CPU_PER_CORE_2026-12-18.md). Nessun cambiamento del codice SDK o delle capacità e nessuna qualificazione hardware implicita nella sola build.
