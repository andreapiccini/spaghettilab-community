#!/usr/bin/env python3
"""CAN-01: pinned Nunavut generation with a content cache, offline after install."""
import hashlib
import json
import pathlib
import subprocess
import sys
import tempfile


def generate(root, out):
    standard = root / "lib/public_regulated_data_types/uavcan"
    custom = root / "definitions/dsdl/spaghetti"
    inputs = sorted(standard.rglob("*.dsdl")) + sorted(custom.rglob("*.dsdl"))
    digest = hashlib.sha256(b"nunavut=2.3.1;c11;support=always;can01-v1")
    digest.update(pathlib.Path(__file__).read_bytes())
    for path in inputs:
        digest.update(str(path.relative_to(root)).encode())
        digest.update(path.read_bytes())
    signature = digest.hexdigest()
    stamp = out / ".dsdl-inputs"
    try:
        cache = json.loads(stamp.read_text())
        if (
            cache["input"] == signature
            and cache["outputs"]
            and all(
                (out / "include" / name).is_file()
                and hashlib.sha256((out / "include" / name).read_bytes()).hexdigest() == sha
                for name, sha in cache["outputs"].items()
            )
        ):
            return
    except (OSError, ValueError, KeyError, TypeError):
        pass
    try:
        import nunavut

        if nunavut.__version__ != "2.3.1":
            raise RuntimeError("requires nunavut==2.3.1")
    except (ImportError, RuntimeError) as error:
        raise RuntimeError(
            "CAN-01: install nunavut==2.3.1 in the build Python environment"
        ) from error
    with tempfile.TemporaryDirectory(prefix="sbb-dsdl-") as name:
        generated = pathlib.Path(name)
        for namespace in (standard, custom):
            subprocess.run(
                [
                    sys.executable,
                    "-m",
                    "nunavut",
                    "--target-language",
                    "c",
                    "--language-standard",
                    "c11",
                    "--generate-support",
                    "always",
                    "--allow-unregulated-fixed-port-id",
                    "--lookup-dir",
                    str(standard),
                    "--outdir",
                    str(generated),
                    str(namespace),
                ],
                check=True,
            )
        outputs = {}
        for path in generated.rglob("*.h"):
            target = out / "include" / path.relative_to(generated)
            target.parent.mkdir(parents=True, exist_ok=True)
            payload = path.read_bytes()
            outputs[str(path.relative_to(generated))] = hashlib.sha256(payload).hexdigest()
            if not target.exists() or target.read_bytes() != payload:
                with tempfile.NamedTemporaryFile(dir=target.parent, delete=False) as staged:
                    staged.write(payload)
                    temporary = pathlib.Path(staged.name)
                temporary.chmod(0o644)
                temporary.replace(target)
    stamp.write_text(json.dumps(dict(input=signature, outputs=outputs), sort_keys=True) + "\n")
