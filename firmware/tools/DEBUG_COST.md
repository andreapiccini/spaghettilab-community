# Disabled-debug host instruction measurement —16December2026

This completes the previously open DBG01software measurement, not an ESP timing
measurement. The isolated test includes the unmodified production interpreter.c
translation unit to expose its static run_fast as direct baseline. Candidate is
that same source's public interpreter_run_turn with emptydebug. No production
API, macroconditional or firmwareinstrumentation was added. These test-compiled
functions are not claimed bit-identical to the deployed firmware ELF.

Default CTest executes exactly1million NOP/JMP instructions through each path,
checks final contexts identical and no debug activity/hook. It deliberately
asserts no timing threshold in ordinary CI. The explicit --measure invocation
additionally performs21alternating paired samples,1million instructions/path
per sample, using process CPUtime to avoid charging other processes' scheduling.
It checks exact work/state each sample and requiresabsmedianpaired delta<1%.
No threshold relaxation, discarded failed run or sample suppression is applied.
All21raw pairs are retained in the working audit JSON. Host performance, caches
and compilation context remain limits; physical ESPtiming is unproven.

| Profile | Median paired delta | Criterion |
|---|---|---|
| sim | 0.445124% | absolute delta <1%: pass |
| asan | -0.311526% | absolute delta <1%: pass |

Reproduction after host configure/build:

```
ctest --test-dir build/sim -R '^debug_cost$' --output-on-failure
build/sim/test/test_debug_cost --measure
UBSAN_OPTIONS=halt_on_error=1 build/asan-clt21/test/test_debug_cost --measure
```

Run measurements without concurrent native suites/SDK builds; report failures
rather than changing safety/workload thresholds. Ordinary ASan/UBSan and target
SDK builds retain their own scopes. No board port/flash/eFuse/commit/push used.
