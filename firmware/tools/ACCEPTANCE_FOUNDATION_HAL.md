# Foundation/HAL original acceptance —16December2026

All21remaining original tickets /65rows are reviewed:30software/stage/build
rows proven,33physical rows pending,2hostedCIrows pending. All106ticketreview
snapshots nowcurrent, previous85unchanged; no whole-ticket completionclaim.

FND01/FND04 are historical stages, not demands to remove functional modules
or reduce today's tests. ActualGit61e55be has6app/17middleware/12HALfolders.
The model's4files are3inside module plus1separate test path, checked exactly
for22modules; all22initstubs returnOK. The current18th middleware,row_adc,
was added for requiredfunctionality. Actual1b8d5bc archived withoutcheckout or
newcommit, configured/built/tested with literalpresets:22/22pass. Those historical
stubtests explicitly do not certify the current146groups.

Currentcode was separately copied into an isolated clone. Actualtagv0.1.0 only
in that clone produces actualbackbone_sim banner0.1.0; removingonlythat tag,
reconfigure/build/run gives0.0.0. No originaltag/commit/historychanged. Actual
currentroot cmake--presetsim rejects injectedesp_log.h inPoweranddriver/gpio.h
inHALpinheader with exactpath:line; restoringfile succeeds. AnaddedentryCfile
is compiled/linked by glob withoutCMakeedit. PlatformSDKinclude accepted by
checkerand actualESP-IDF5.5.4 cmake--presetboard configure. No flashing.

27componentgroups/172Ccases pass normal/sanitized; laterstrongerentryand
catalogueassertions pass2groups/profile, plusall10Python generatorcases.
NewBSPcase comparesall16complete rowfields toauthoritativeVaulttable; new
cataloguecase comparesall80codes/names/severities/headerconstants. Safetytest
nowcountsoneactualHALtickineach1msinterval,total10; observation requeues only
unchangedHALentries beforeSafetyconsumes, notsyntheticcompletions.

CurrentactualSDKboardbincontainsno'bench ready', benchbincontainsit. All4SDK
artifacthashes unchanged from verifiedSafeExitbuilds. CurrentBSPobject has
zero-byte __text; nm local ltmp0 is only an empty-section anchor. Native/fullcurrentsoftware/safety/SDK final audit is
separate from these scoped tests. CIworkflow exists,butuncommittedcurrenttree
wasnotpushedandhostedresults/artifactdownloadarenotproven.

Q-UART remains: hardwaremap specifiesSPIonGPIO42/43/44/33 butnoUARTexpansion
pins. BSPassumes43/44, alsoUART0console. No coexistence/pinassignment is invented;
user's earlierpinmapquestion remainsunanswered. Q-VPORTSEL1=5V also needsphysical
confirmation. Do not equateSIM loopbacks or SDKfakes with GPIO/CAN/ADC/IRQ/RMT
measurements. All33physicalrows and2CIrows stayexplicitlypending. No physical
port/flash/eFuse/commit/push/hostedCIperformed. Emptyuserapp/main.c preserved.

| Ticket/row | Evidence or missing proof | Result |
|---|---|---|
| FND-01/1 | Actual historical61e55be source has6app dirs, including specialentry; current6app retained. | software_historical_source_pass |
| FND-01/2 | Actual historical61e55be has17middleware modules; laterrow_adc explicitly grows currentcount18 for required metering/safety functionality. Stagecount not finalcapacitylimit. | software_historical_source_pass |
| FND-01/3 | Actual historical61e55be has12HALfamilies; current12retained. | software_historical_source_pass |
| FND-01/4 | Authoritative four-artifact model includes3filesinside module + separate test/<m>/test_<m>.c. All22common historical modules haveexactlythose4paths andinitERR_OK; entryisspecial. Laterfunctionalfiles do not invalidate historicalskeleton. | software_historical_source_pass |
| FND-04/1 | Isolated exact1b8d5bc historicalFND04 source:actual cmake--presetsim/build/ctest--presetsim,22/22pass. Explicitlydoesnotcertifycurrent146testfirmware. Currentfocused27groups+later2groups pass separately. | software_historical_build_pass |
| FND-04/2 | CurrentactualESP SDKboardartifact produced and SHA checked against prior4-profile successfulSDKbuildmetadata; board1437072B/SHA77f4a62... unchanged aftertest-only edits. | software_SDK_build_pass |
| FND-04/3 | Current sourcecopy addsfoundation_added.c toapp/entry withoutCMakeedit; actualcmakebuildentry rebuilds andnm findsfoundation_added_source inarchive. | software_build_contract_pass |
| FND-05/1 | Actual isolatedclone ofexistinghistory, tagv0.1.0 createdonlythere/no newcommit:currentcodebuilds/runsbackbone_simandprintsbackbonefirmware0.1.0. Originalrepo tags/historyunchanged. | software_build_contract_pass |
| FND-05/2 | Deleteonlyisolatedtag,reconfigure/rebuild/run sameactualsim:backbonefirmware0.0.0. | software_build_contract_pass |
| FND-05/3 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / scheda caricata, monitor seriale (`idf.py -B build/board monitor`) / avvio / riga `backbone firmware 0.1.0` / | pending_physical_hardware |
| FND-06/1 | Actualcurrentroot cmake--presetsim inisolatedcopy withesp_log.h injectedinmiddleware/power/power.c failswithexactfile:line; restoredsourcekept. | software_build_contract_pass |
| FND-06/2 | Removeddeliberateinclude:actualcmake--presetsim configures successfully. | software_build_contract_pass |
| FND-06/3 | esp_log.h inisolatedplatform/esp32s3/foundation_sdk_probe.c passescheckerandactualESP5.5.4cmake--presetboardconfigure. Notlinked/usedasproduction. | software_build_contract_pass |
| FND-07/1 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / firmware `bench` sulla scheda / scrivi `hello` / `OK` / | pending_physical_hardware |
| FND-07/2 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / / scrivi `pippo` / `ERR unknown` / | pending_physical_hardware |
| FND-07/3 | CurrentSDKboardbinhasno benchready string; separatebenchbinhasit. SamecurrentSDKartifactSHA, no boardportopened. | software_SDK_binary_pass |
| FND-02/1 | IndependentYAML80entry catalogue compared togeneratedCeverycode/name/severityandallheadermacros; all10Pythoncasespass. | software_python_pass |
| FND-02/2 | Duplicate0x0101 refusesgeneration and namesbothROW_UNKNOWN/ROW_FORBIDDENanderrors.yaml. | software_python_pass |
| FND-02/3 | Changingpublishedbus_transferid0x0200->0x0205 refuseswithcompatibilityandservicename. | software_python_pass |
| FND-02/4 | GeneratedD15namedconstant citesdecisionID. | software_python_pass |
| FND-02/5 | Currentlimitdefault3000outsidebounds refuseswithuser_current_limit_makeyname. | software_python_pass |
| FND-03/1 | Currentworkflowconfigurespush/PR,actualsim/native/SDKjobsandartifactupload; currentuncommittedtreewasnotpushedorvalidatedbyhostedCI. | pending_hosted_CI_run |
| FND-03/2 | Currentworkflowconfigurespush/PR,actualsim/native/SDKjobsandartifactupload; currentuncommittedtreewasnotpushedorvalidatedbyhostedCI. | pending_hosted_CI_run |
| HAL-01/1 | All12HALheaders compiletogether withopaquequeues,ErrorCodeandCtypes; unit passesnormal/sanitized. | software_SIM_pass_normal_and_ASan_UBSan |
| HAL-01/2 | Actualcurrentrootcmake--presetsim rejectsdriver/gpio.h injectedintoHALpinheaderwithexactfile:line. | software_build_contract_pass |
| HAL-02/1 | Actualreset/advance1500us=>hal_time_us1500. | software_SIM_pass_normal_and_ASan_UBSan |
| HAL-02/2 | ActualsimI2Cregisterdevice0x48:after100uscompletion7/OKandbyte0x12. | software_SIM_pass_normal_and_ASan_UBSan |
| HAL-02/3 | Actualsimabsent0x49 completesHAL_NO_ACKafter100us. | software_SIM_pass_normal_and_ASan_UBSan |
| HAL-02/4 | KV0x11 two bytes survive actualsim_restart then sim_reset erases; no physicalNVSclaim. | software_SIM_pass_normal_and_ASan_UBSan |
| HAL-02/5 | 1000us timer,10000usadvance:exact10queueentries operationHAL_OPERATION_TIMER/0xFFFF. | software_SIM_pass_normal_and_ASan_UBSan |
| HAL-03/1 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / banco / `time` / differenza 1 000 000 ± 1000 / | pending_physical_hardware |
| HAL-03/2 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / banco / `wdt_starve` / dopo ~1 s la scheda si riavvia; poi `reason` stampa `WATCHDOG` / | pending_physical_hardware |
| HAL-03/3 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / banco / `restart`, poi `reason` / `COMMAND` / | pending_physical_hardware |
| HAL-03/4 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / banco / `timer 10` / 10 000 ± 1 / | pending_physical_hardware |
| CTX-01/1 | Strengthenedactualfirmwaretest observesexactoneoriginalHALtimerentryper1msinterval(total10), reinsertsunchangedFIFOentries onlyforobservation,thenrealSafetyroundsdrainqueue; extra11thtickobserved. No synthetictimerfabricated. | software_SIM_pass_normal_and_ASan_UBSan |
| CTX-01/2 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / firmware sulla scheda / 1 minuto acceso / nessun riavvio, `hal_cpu_load` < 5% / | pending_physical_hardware |
| HAL-08/1 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / `tools/usb_echo.py` / 10 KB mandati / 10 KB ricevuti uguali / | pending_physical_hardware |
| HAL-08/2 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / cavo staccato e riattaccato / coda del ricevitore / `USB_DISCONNECTED` poi `USB_CONNECTED` / | pending_physical_hardware |
| HAL-10/1 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / banco `kv_set 0x11 42` / spegni e riaccendi, `kv_get 0x11` / 42 / | pending_physical_hardware |
| HAL-10/2 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / `part_write 1 0 ciao` / `part_read 1 0 4` / `ciao` / | pending_physical_hardware |
| HAL-10/3 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / firmware scritto in `fw_1` e `hal_boot_slot(1, 1)` / riavvio senza conferma, poi altro riavvio / torna a `fw_0` / | pending_physical_hardware |
| HAL-10/4 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / `retained_write abc`, poi `starve` / dopo il riavvio `retained_read` / `abc` / | pending_physical_hardware |
| HAL-11/1 | CurrentBSPnormal/sanitized tests pass names16/bounds/uniqueness/limits. | software_SIM_pass_normal_and_ASan_UBSan |
| HAL-11/2 | Independentfixture transcribedfromVaulttable comparesall16names/expander/P/N/GPIO/ADCunit/channel, notonlyfirst/last oruniqueness. | software_SIM_pass_normal_and_ASan_UBSan |
| HAL-11/3 | Fullboard.c sourceconsistsonlyofconsttables/includes; actualobject __textsection size0; nm local ltmp0 is an empty-section compiler anchor, not a function. No guessedUARTpinvalidation asserted. | software_source_and_binary_pass |
| HAL-04/1 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / `PORT_A0` collegata a 3,3 V / banco `pin_read 0` / 1 / | pending_physical_hardware |
| HAL-04/2 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / `PORT_A1` a 1,65 V da alimentatore / banco `mv 1` / 1650 ± 30 / | pending_physical_hardware |
| HAL-04/3 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / banco `stream 1 10000 10000` / fine / 10 000 campioni, media 1650 ± 30 / | pending_physical_hardware |
| HAL-05/1 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / INA226 su I2C interno a 0x40 / banco `i2c 0 0x40 0xFF 2` / `0x22 0x60` (id del costruttore del datasheet) / Q-UARTunresolved:GPIO43/44assumedsharedSPI/UART/defaultUART0console; no physicalcoexistenceormissingpinmapinvented. | pending_physical_hardware |
| HAL-05/2 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / indirizzo senza chip / banco `i2c 1 0x55 0x00 1` / `ERR 0x0F03` (`HAL_NO_ACK`) / Q-UARTunresolved:GPIO43/44assumedsharedSPI/UART/defaultUART0console; no physicalcoexistenceormissingpinmapinvented. | pending_physical_hardware |
| HAL-05/3 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / transazione lunga in corso / banco `bus_return_time` / < 50 µs / Q-UARTunresolved:GPIO43/44assumedsharedSPI/UART/defaultUART0console; no physicalcoexistenceormissingpinmapinvented. | pending_physical_hardware |
| HAL-06/1 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / banco `pulse_square 0 10 500` / oscilloscopio / 1 kHz, 10 impulsi / | pending_physical_hardware |
| HAL-06/2 | ActualESPpulseconversioncompiledonhost:100000tick10msitem->exact4half-symbols/2words,sum100000,highlevelsandroundtriporiginalelement. | software_SIM_pass_normal_and_ASan_UBSan |
| HAL-06/3 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / DS18B20 sulla riga 0 / banco `onewire_reset 0` / risposta di presenza (basso 60–240 µs) negli elementi / | pending_physical_hardware |
| HAL-07/1 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / banco `pwm 0 1000 500` / oscilloscopio / 1 kHz ± 0,1%, duty 50% / | pending_physical_hardware |
| HAL-07/2 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / banco `pwm 0 1000000 500` / oscilloscopio / 1 MHz / | pending_physical_hardware |
| HAL-07/3 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / 10 kHz da generatore sulla riga 1 / banco `capture 1 10` / 200 ± 2 fronti / | pending_physical_hardware |
| HAL-07/4 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / banco `ref 1650` / multimetro sull'uscita del filtro / 1650 mV ± 50 / | pending_physical_hardware |
| HAL-09/1 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / due schede collegate / `can_send 1000` sulla prima / `can_count` sulla seconda = 1000 / | pending_physical_hardware |
| HAL-09/2 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / cavo staccato / `can_send 1` / `ERR` con codice, la scheda risponde ancora a `hello` / | pending_physical_hardware |
| HAL-12/1 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / pulsante sulla riga 2 / banco `irq 2` e pressione / evento con `network` `0x0012` e ora / | pending_physical_hardware |
| HAL-12/2 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / generatore a 100 kHz per 1 ms, nessuno legge / `irq_stats` / persi > 0, nell'anello 64 / | pending_physical_hardware |
| HAL-12/3 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / banco `irq_stats` / dopo 1000 fronti / durata massima < 5 µs / | pending_physical_hardware |
| HAL-13/1 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / banco `leds 255 0 0` / guarda la scheda / 16 LED rossi / | pending_physical_hardware |
| HAL-13/2 | Originalrowrequiresactualboard/fixture/instrumentation; softwaremodels/builds do notproveit. Requirement: / banco `leds_rainbow 10` / 10 s / nessun tremolio, carico < 5% / | pending_physical_hardware |
