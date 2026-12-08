#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
# SPDX-License-Identifier: Apache-2.0
"""
Self-test for audit_collisions.py: plain asserts over toy definitions
written into a temp dir, run through the audit's CLI (--root/--allowlist).

Run:
    python3 tools/test_audit_collisions.py
"""
from __future__ import annotations
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

AUDIT = Path(__file__).resolve().parent / "audit_collisions.py"


def toy_def(sym: str, vendor: str, models=(), manus=(), pairs=(),
            prefix: str | None = None) -> str:
    """A minimal device cpp in the shape the real defs use."""
    q = lambda xs: ", ".join(f'"{x}"' for x in xs)
    out = []
    if models:
        out.append(f"constexpr const char* kModels_{sym}[] = {{ {q(models)} }};")
    if manus:
        out.append(f"constexpr const char* kManu_{sym}[] = {{ {q(manus)} }};")
    if pairs:
        body = ", ".join(f'{{"{m}", "{n}"}}' for m, n in pairs)
        out.append(f"constexpr FingerprintPair kFp_{sym}[] = {{ {body} }};")
    zm = f"kModels_{sym}" if models else "nullptr"
    mn = f"kManu_{sym}" if manus else "nullptr"
    fp = f"kFp_{sym}" if pairs else "nullptr"
    pre = f'"{prefix}"' if prefix else "nullptr"
    out.append(
        f"extern const PreparedDefinition kDef_{sym}{{\n"
        f"    .zigbee_models={zm}, .zigbee_models_count={len(models)},\n"
        f"    .manufacturer_name_prefix={pre},\n"
        f"    .manufacturer_names={mn}, .manufacturer_names_count={len(manus)},\n"
        f'    .model="{sym}", .vendor="{vendor}",\n'
        f"    .fingerprints={fp}, .fingerprints_count={len(pairs)},\n"
        f"}};\n")
    return "\n".join(out)


def run_audit(defs: dict[str, str], allowlist: str = "") -> tuple[int, str]:
    """defs: {sym: cpp text}; each lands in its own vendor dir. Returns
    (exit code, stderr)."""
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp) / "definitions"
        for sym, text in defs.items():
            d = root / sym.lower()
            d.mkdir(parents=True)
            (d / f"{sym}.cpp").write_text(text)
            syms = re.findall(r"extern const PreparedDefinition (kDef\w+)", text)
            (d / "registry.cpp").write_text("".join(f"    &{x},\n" for x in syms))
        allow = Path(tmp) / "allow.txt"
        allow.write_text(allowlist)
        env = dict(os.environ, ZHC_ADAPTER_CPP=str(Path(tmp) / "none.cpp"))
        p = subprocess.run(
            [sys.executable, str(AUDIT), "--root", str(root),
             "--allowlist", str(allow)],
            capture_output=True, text=True, env=env)
        return p.returncode, p.stderr


def test_cross_vendor_plain_fails():
    rc, err = run_audit({"A": toy_def("A", "VendA", models=["X"]),
                         "B": toy_def("B", "VendB", models=["X"])})
    assert rc == 1, err
    assert "cross-vendor" in err and "X" in err, err


def test_same_vendor_plain_passes():
    rc, err = run_audit({"A": toy_def("A", "VendA", models=["X"]),
                         "B": toy_def("B", "VendA", models=["X"])})
    assert rc == 0, err


def test_pair_is_gated():
    # Same modelID: a pair in one vendor, plain in another -> no collision.
    rc, err = run_audit(
        {"A": toy_def("A", "VendA", pairs=[("X", "manuA")]),
         "B": toy_def("B", "VendB", models=["X"])})
    assert rc == 0, err
    # Two pairs of different vendors on one modelID do not collide either.
    rc, err = run_audit(
        {"A": toy_def("A", "VendA", pairs=[("X", "manuA")]),
         "B": toy_def("B", "VendB", pairs=[("X", "manuB")])})
    assert rc == 0, err


def test_manufacturer_gated_def_is_not_plain():
    rc, err = run_audit(
        {"A": toy_def("A", "VendA", models=["X"], manus=["manuA"]),
         "B": toy_def("B", "VendB", models=["X"])})
    assert rc == 0, err


def test_prefix_gated_def_is_not_plain():
    rc, err = run_audit(
        {"A": toy_def("A", "VendA", models=["X"], prefix="_TZ3000_"),
         "B": toy_def("B", "VendB", models=["X"])})
    assert rc == 0, err


def test_second_def_in_a_file_is_scanned():
    # Some cpps hold several defs; the second one must not hide a collision.
    rc, err = run_audit(
        {"A": toy_def("A", "VendA", models=["X"]) +
              toy_def("A2", "VendA", models=["Y"]),
         "B": toy_def("B", "VendB", models=["Y"])})
    assert rc == 1 and "'Y'" in err, err


def test_adjacent_literals_join():
    # C concatenation: "X" "\xBD" is one modelID, not two.
    rc, err = run_audit(
        {"A": toy_def("A", "VendA", models=['X" "\\xBD']),
         "B": toy_def("B", "VendB", models=["\\xBD"])})
    assert rc == 0, err


def test_allowlisted_collision_passes():
    allow = "# header\n\nX\tz2m: A and B both list X; told apart by endpoints\n"
    rc, err = run_audit({"A": toy_def("A", "VendA", models=["X"]),
                         "B": toy_def("B", "VendB", models=["X"])}, allow)
    assert rc == 0, err


def test_allowlist_needs_reason():
    defs = {"A": toy_def("A", "VendA", models=["X"]),
            "B": toy_def("B", "VendB", models=["X"])}
    for allow in ("X\n", "X\t\n", "X\t   \n"):
        rc, err = run_audit(defs, allow)
        assert rc == 1 and "no reason" in err, (allow, err)


def test_stale_allowlist_fails():
    rc, err = run_audit({"A": toy_def("A", "VendA", models=["X"]),
                         "B": toy_def("B", "VendA", models=["X"])},
                        "X\tz2m: reason\n")
    assert rc == 1 and "stale" in err, err


def main() -> int:
    tests = sorted((n, f) for n, f in globals().items()
                   if n.startswith("test_") and callable(f))
    failed = 0
    for name, fn in tests:
        try:
            fn()
            print(f"PASS {name}")
        except AssertionError as e:
            failed += 1
            print(f"FAIL {name}\n{e}")
    print(f"{len(tests) - failed}/{len(tests)} passed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
