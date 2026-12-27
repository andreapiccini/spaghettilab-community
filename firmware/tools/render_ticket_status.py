#!/usr/bin/env python3
"""Render readable ticket status without changing evidence, hashes or verdicts.

Run from any directory. --check compares the committed rendering with the audit.
Unknown results fail closed; they must be classified explicitly after review.
This command checks documentation consistency, not firmware acceptance.
"""
import argparse
import collections
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOFTWARE = {
    "software_historical_source_pass",
    "software_historical_build_pass",
    "software_SDK_build_pass",
    "software_build_contract_pass",
    "software_SDK_binary_pass",
    "software_python_pass",
    "software_SIM_pass_normal_and_ASan_UBSan",
    "software_source_and_binary_pass",
    "software_SIM_pass",
}
PHYSICAL = {
    "pending_physical_hardware",
    "pending_physical_board",
    "pending_physical_measurement",
    "pending_physical_new_version_execution",
    "pending_physical_failed_image_boot_and_rollback",
    "pending_physical_new_version_confirmation",
    "pending_physical_spike_measurements",
}


def category(result):
    if result in {
        "physical_USB_pass",
        "physical_OTA_new_version_pass",
        "physical_OTA_rollback_pass",
    }:
        return "physical_proven"
    if result in SOFTWARE:
        return "software_stage_build"
    if result in PHYSICAL:
        return "physical_pending"
    if result in {"hosted_CI_expected_test_failure_pass", "hosted_CI_downloadable_artifact_pass"}:
        return "hosted_ci_proven"
    if result == "pending_hosted_CI_run":
        return "hosted_ci_pending"
    if result == "conflicting_authoritative_requirements":
        return "requirement_conflict"
    raise ValueError(f"Unclassified acceptance result: {result!r}")


def cell(value):
    return str(value).replace("|", "\\|").replace("\n", " ")


def render(audit):
    entries = []
    totals = collections.Counter()
    seen = set()
    for ticket in audit["tickets"]:
        tid = ticket["ticket"]
        if tid in seen:
            raise ValueError(f"Duplicate ticket: {tid}")
        seen.add(tid)
        review = ticket["software_acceptance_review"]
        # Keep the original software review immutable. Later observations
        # override only explicitly evidenced original rows in this rendering.
        rows = [dict(row) for row in review["acceptance_rows"]]
        updated = set()
        for field, proven in (
            ("physical_acceptance_review", "physical_proven"),
            ("hosted_ci_acceptance_review", "hosted_ci_proven"),
        ):
            for update in ticket.get(field, {}).get("acceptance_rows", []):
                number = update["row"]
                matches = [row for row in rows if row["row"] == number]
                if len(matches) != 1 or number in updated:
                    raise ValueError(f"Invalid observation row update: {tid}/{number}")
                pending = {
                    "physical_proven": "physical_pending",
                    "hosted_ci_proven": "hosted_ci_pending",
                }[proven]
                if category(matches[0]["result"]) != pending:
                    raise ValueError(f"Observation changes proof domain: {tid}/{number}")
                if category(update["result"]) != proven:
                    raise ValueError(f"Observation is not a measured {proven} pass: {tid}/{number}")
                matches[0].update(update)
                updated.add(number)
        counts = collections.Counter(category(row["result"]) for row in rows)
        totals.update(counts)
        entries.append(
            {
                "ticket": tid,
                "title": ticket["title"],
                "source": ticket["source"],
                "source_sha256": ticket["source_sha256"],
                "original_rows": len(rows),
                "counts": dict(counts),
                "completion_proven": ticket["completion_proven"],
                "rows": [
                    {
                        "row": r["row"],
                        "result": r["result"],
                        "test_file": r.get("test_file", ""),
                        "test": r.get("test", ""),
                    }
                    for r in rows
                ],
            }
        )
    summary = {
        "scope": "Rendering of acceptance_audit.json; not new acceptance evidence",
        "tickets": len(entries),
        "original_rows": sum(e["original_rows"] for e in entries),
        "counts": dict(totals),
        "whole_tickets_proven": sum(e["completion_proven"] is True for e in entries),
        "entries": entries,
    }
    lines = [
        "# Stato corrente dei ticket",
        "",
        *(line for note in audit.get("status_updates", []) for line in (note, "")),
        "Generato da `tools/acceptance_audit.json` con `tools/render_ticket_status.py`.",
        "Le specifiche e gli hash originali sono conservati nello snapshot del manuale;",
        "le annotazioni successive nel Vault non ne sostituiscono il testo.",
        "",
        f"**{len(entries)} ticket / {summary['original_rows']} righe originali**: "
        f"{totals['software_stage_build']} righe con prove software, di build o storiche; "
        f"{totals['physical_proven']} riga fisica e {totals['hosted_ci_proven']} di CI superate; "
        f"{totals['physical_pending']} fisiche e {totals['hosted_ci_pending']} di CI ancora aperte; "
        f"{totals['requirement_conflict']} conflitto di requisito.",
        "",
        f"Ticket con accettazione integrale provata: **{summary['whole_tickets_proven']}**. "
        "Anche quando tutte le righe specifiche hanno prove software, valgono ancora",
        "i criteri comuni e le verifiche fisiche applicabili. Non leggere questa tabella",
        "come elenco di ticket chiusi. Il checkpoint storico 102/106 è superato.",
        "",
        "[Guida di sviluppo](../../CONTRIBUTING.md) · "
        "[Architettura](../architecture/README.md) · "
        "[Prove finali](../../tools/FINAL_VERIFICATION.md) · "
        "[Piano fisico](../../tools/PHYSICAL_ACCEPTANCE.md)",
        "",
        audit.get("can_transition_followup_2026_12_19", {}).get("status_note", "")
        + " [ConfrontoB–C](../../tools/CAN_TRANSITION_BOARD_2026-12-19.md).",
        "",
        audit.get("can_diag_followup_2026_12_19", {}).get("status_note", "")
        + " [ProvaCAN](../../tools/CAN_DIAGNOSTIC_BOARD_2026-12-19.md).",
        "",
        audit.get("cpu_tasks_followup_2026_12_19", {}).get("status_note", "")
        + " [CPU per attività](../../tools/CPU_TASKS_BOARD_2026-12-19.md).",
        "",
        audit.get("power_10hz_followup_2026_12_19", {}).get("status_note", "")
        + " [Prova10Hz](../../tools/POWER_10HZ_BOARD_2026-12-19.md) · [Ripresa](../../tools/RESUME_2026-12-19.md).",
        "",
        audit.get("cpu_profile_followup_2026_12_18", {}).get(
            "status_note", "Consultare la ripresa corrente per gli ultimi risultati."
        )
        + " [RapportoCPU](../../tools/CPU_PROFILE_BOARD_2026-12-18.md) · [Ripresa corrente](../../tools/RESUME_2026-12-18.md).",
        "",
        "## Cronologia delle verifiche precedenti",
        "",
        "Le prove si riferiscono alla campagna del 16 dicembre 2026. La versione è stata",
        "poi salvata localmente in `2b00657` e preparata per il repository community.",
        "Per la pubblicazione vedere [PUBLISHING.md](../../PUBLISHING.md).",
        "Un push da solo non chiude la CI: servono gli esiti e tutti i criteri richiesti.",
        "",
        "Aggiornamento CPU240 + USB30ms approvati: CI150/38/1,600s continui, uscita Safe,60s senza Flow, USB10KiB e riavvio fisico superati. CTX-01/2 non soddisfatto: CPU70–76%, requisito sotto5%. Nessuna nuova riga originale chiusa; HAL-08/1 revalidata. [Prove e ripresa](../../tools/USB_LINK_2026-12-16.md).",
        "",
        "Collaudo OTA successivo: watchdog System dopo7 pezzi confermati; FW-01/FW-02 restano aperti, rollback negativo non eseguito. [Rapporto](../../tools/OTA_BOARD_2026-12-16.md). [Revisione priorità approvata; candidato in verifica](../architecture/PROPOSED_SYSTEM_FAIRNESS.md).",
        "",
        "Rilettura HAL map approvata: software/CI, risorse, OTA sana con riavvio confermato, rollback automatico e ripristino superati. [Rapporto](../../tools/FW_READBACK_MMAP_2026-12-17.md), [piano](../architecture/PROPOSED_FW_READBACK_MMAP.md), [ripresa](../../tools/RESUME_2026-12-17.md). FW-01/1 e FW-02/1 provate fisicamente;49 righe fisiche ancora aperte, nessun ticket intero dichiarato completo.",
        "",
        "FND-03/2 verificata sul commitd64ead1/run50231936341:sim153/38/1 eboard verdi,binario e rapporto realmente scaricati,hash e formato verificati. [Prova CI](../../tools/CI_DOWNLOADABLE_ARTIFACTS_2026-12-18.md). Nessuna nuova prova fisica o ticket intero chiuso.",
        "",
        "## Riepilogo",
        "",
        "La prova USB HAL-08/1 è successiva alla campagna software: vedere",
        "[report sulla scheda senza crossbar](../../tools/HARDWARE_USB_2026-12-16.md).",
        "",
        "| Ticket | Obiettivo | Righe | SW/build/storiche | Banco superato | Banco aperto | CI superata | CI aperta | Conflitti |",
        "|---|---|---:|---:|---:|---:|---:|---:|---:|",
    ]
    for e in entries:
        c = e["counts"]
        lines.append(
            f"| [{e['ticket']}](#{e['ticket'].lower()}) | {cell(e['title'])} | "
            f"{e['original_rows']} | {c.get('software_stage_build', 0)} | "
            f"{c.get('physical_proven', 0)} | "
            f"{c.get('physical_pending', 0)} | {c.get('hosted_ci_proven', 0)} | "
            f"{c.get('hosted_ci_pending', 0)} | "
            f"{c.get('requirement_conflict', 0)} |"
        )
    lines += [
        "",
        "## Dettaglio delle righe",
        "",
        "I risultati sotto sono classificazioni delle prove esistenti, non nuove",
        "esecuzioni. Per asserzioni, limiti, motivazioni e hash rivedere la matrice JSON.",
        "",
    ]
    for e in entries:
        lines += [
            f"### {e['ticket']}",
            "",
            e["title"],
            "",
            f"[Specifica originale](../architecture/reference/{e['source']}) · "
            f"Accettazione integrale: **{'provata' if e['completion_proven'] else 'non provata'}**.",
            "",
            "| Riga originale | Risultato registrato | Test o riferimento |",
            "|---:|---|---|",
        ]
        for r in e["rows"]:
            ref = (
                f"[`{r['test_file']}`](../../{r['test_file']})"
                if r["test_file"]
                else "Revisione storica/build o criterio aperto: vedi matrice"
            )
            if r["test"]:
                ref += f" — `{cell(r['test'])}`"
            lines.append(f"| {r['row']} | `{r['result']}` | {ref} |")
        lines += [""]
    lines += [
        "## Aggiornamenti futuri",
        "",
        "Modificare i verdetti soltanto dopo revisione e prove, conservando quelli",
        "storici e i requisiti originari. Non aggiornare automaticamente gli hash",
        "delle evidenze. Poi eseguire `python3 tools/render_ticket_status.py` e",
        "`python3 tools/render_ticket_status.py --check`.",
        "",
        "Questo renderer rifiuta risultati sconosciuti e non esegue test firmware.",
        "Nuovi ticket e nuovi stati richiedono criteri espliciti, non una deduzione",
        "dal numero di file, da un commit o da una build riuscita.",
        "",
    ]
    return {
        "STATUS.md": "\n".join(lines),
        "status.json": json.dumps(summary, ensure_ascii=False, indent=2) + "\n",
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    payloads = render(json.loads((ROOT / "tools/acceptance_audit.json").read_text()))
    output = ROOT / "docs/backlog"
    if args.check:
        bad = [
            name
            for name, value in payloads.items()
            if not (output / name).is_file() or (output / name).read_text() != value
        ]
        if bad:
            parser.exit(1, "Ticket documentation out of date: " + ", ".join(bad) + "\n")
        print("Ticket documentation matches the acceptance audit; no runtime claim.")
    else:
        output.mkdir(parents=True, exist_ok=True)
        for name, value in payloads.items():
            (output / name).write_text(value)
        print("Rendered ticket documentation; no evidence or verdict changed.")


if __name__ == "__main__":
    main()
