#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
# SPDX-License-Identifier: Apache-2.0
"""
Fingerprint-collision audit for the ZHAC registry.

Walks every `definitions/<ns>/[generated/]*.cpp`, extracts
(zigbee_models, manufacturer_names, fz/tz/cfg/exposes axes), and
reports any case where two cpps claim the same matcher key without a
manu-name disambiguator — or where the first-found cpp for a
collision has fewer wired axes than a later candidate.

Exits non-zero when any real collision is found (same key, no manu
disambiguation). Soft warnings go to stderr but don't fail.

Cross-vendor plain modelIDs also fail: a modelID listed in `zigbee_models`
of defs (no manufacturer gating) of different `.vendor` strings must be in
tools/collision_allowlist.txt (`modelID<TAB>reason`, `#` comments), with
the upstream reason. Allowlist lines without a reason and entries that no
longer collide fail too. A modelID held only as a `FingerprintPair`, or on
a manufacturer-gated def, is never a plain claim.

Run:
    python3 embedded/zhc/tools/audit_collisions.py [--root DIR] [--allowlist FILE]
"""
from __future__ import annotations
import argparse
import os
import re
import sys
from pathlib import Path
from collections import defaultdict

ROOT = Path(__file__).resolve().parent.parent / "definitions"
ALLOWLIST = Path(__file__).resolve().parent / "collision_allowlist.txt"

STR_LIT = r'"(?:[^"\\]|\\.)*"'     # one C string literal, escapes kept raw
ARR_RE = re.compile(
    r"(?:constexpr\s+)?const\s+char\s*\*(?:\s+const)?\s+"
    rf"(\w+)\s*\[\s*\]\s*=\s*\{{((?:{STR_LIT}|[^}}\"])*)\}}",
)
ELEM_RE = re.compile(rf"(?:{STR_LIT}\s*)+")   # adjacent literals = one element
PAIR_ARR_RE = re.compile(
    r"(?:constexpr\s+)?(?:const\s+)?FingerprintPair\s+(\w+)\s*\[\s*\]\s*=\s*"
    r"\{(.*?)\}\s*;", re.DOTALL)
PAIR_RE = re.compile(
    rf'\{{\s*"((?:[^"\\]|\\.)*)"\s*,\s*"((?:[^"\\]|\\.)*)"\s*\}}')
FIELD_PTR_RE = re.compile(r"\.(\w+)\s*=\s*([A-Za-z_][A-Za-z0-9_]*)")
MODEL_RE     = re.compile(r'\.model\s*=\s*"([^"]+)"')
VENDOR_RE    = re.compile(r'\.vendor\s*=\s*"([^"]*)"')
DEF_RE       = re.compile(r"extern const PreparedDefinition (kDef\w+)")


def extract_cpp(cpp: Path) -> list[dict]:
    """One info dict per `extern const PreparedDefinition kDef*` in the file
    (some cpps hold several). Arrays are file-wide; fields are read from the
    def's own initializer only."""
    t = cpp.read_text(errors="replace")
    arrays = {}
    for m in ARR_RE.finditer(t):
        # C joins adjacent literals: "a" "\xBD" "b" is the single string a\xBDb.
        vals = ["".join(re.findall(r'"((?:[^"\\]|\\.)*)"', e))
                for e in ELEM_RE.findall(m.group(2))]
        vals = [v for v in vals if v]
        if vals:
            arrays[m.group(1)] = vals

    pair_arrays = {m.group(1): PAIR_RE.findall(m.group(2))
                   for m in PAIR_ARR_RE.finditer(t)}

    starts = list(DEF_RE.finditer(t))
    out = []
    for i, dm in enumerate(starts):
        seg = t[dm.start(): starts[i + 1].start() if i + 1 < len(starts)
                else len(t)]
        out.append(_extract_def(cpp, dm.group(1), seg, arrays, pair_arrays))
    return out


def _extract_def(cpp: Path, sym: str, t: str, arrays: dict,
                 pair_arrays: dict) -> dict:
    def arr(field: str, table=arrays) -> list:
        for m in FIELD_PTR_RE.finditer(t):
            if m.group(1) == field:
                return table.get(m.group(2), [])
        return []

    def has(field: str) -> bool:
        m = re.search(rf"\.{field}\s*=\s*[^n0]", t)
        return bool(m)

    def nullptr(field: str) -> bool:
        return bool(re.search(rf"\.{field}\s*=\s*nullptr", t))

    axes = {
        "fz":       has("from_zigbee") and not nullptr("from_zigbee"),
        "tz":       has("to_zigbee")   and not nullptr("to_zigbee"),
        "cfg":      (has("configure")  and not nullptr("configure"))
                    or ("bindings_count" in t and
                        not re.search(r"bindings_count\s*=\s*0\b", t))
                    or ("reports_count"  in t and
                        not re.search(r"reports_count\s*=\s*0\b",  t)),
        "exposes":  (has("exposes") and not nullptr("exposes") and
                     not re.search(r"exposes_count\s*=\s*0\b", t)),
    }
    model_m = MODEL_RE.search(t)
    vendor_m = VENDOR_RE.search(t)
    prefix_m = re.search(
        r"\.manufacturer_name_prefix\s*=\s*(?!nullptr\b|NULL\b|0\b)[^\s,}]", t)
    manu = arr("manufacturer_names")
    return {
        "path":              cpp,
        "sym":               sym,
        "zigbee_models":     arr("zigbee_models"),
        "manufacturer_names": manu,
        "gated":             bool(manu or prefix_m),
        "fingerprints":      arr("fingerprints", pair_arrays),
        "vendor_name":       vendor_m.group(1) if vendor_m else "",
        "model":             model_m.group(1) if model_m else "",
        "axes":              axes,
        "axes_count":        sum(axes.values()),
    }


def _registry_symbol_order(ns_dir: Path) -> list[str]:
    """Return kDef* symbols in the order they appear in the vendor's
    registry.cpp — this matches runtime `find_definition` traversal."""
    reg = ns_dir / "registry.cpp"
    if not reg.exists(): return []
    txt = reg.read_text(errors="replace")
    # Match `    &kDefXXX,` lines within the registry array body.
    return re.findall(r"&(kDef\w+)\s*,", txt)


def _adapter_vendor_order() -> list[str]:
    """Parse zhc_adapter.cpp's merge_registries() so the audit
    mirrors the exact order used at runtime. Falls back to filesystem
    alpha order when the file cannot be parsed.

    Post-split layout: zhc_adapter lives in the sibling `zhac-components`
    repo. From `embedded-zhc/tools/audit_collisions.py`, the sibling
    sits at `../../../zhac-components/components/zhc_adapter/src/`. The
    env var `ZHC_ADAPTER_CPP` overrides for users with non-standard
    workspace layouts."""
    env_override = os.environ.get("ZHC_ADAPTER_CPP")
    if env_override:
        adapter = Path(env_override)
    else:
        adapter = (Path(__file__).resolve().parent.parent.parent
                    / "zhac-components" / "components" / "zhc_adapter"
                    / "src" / "zhc_adapter.cpp")
    if not adapter.exists():
        return sorted(d.name for d in ROOT.iterdir()
                       if d.is_dir() and not d.name.startswith("_"))
    txt = adapter.read_text(errors="replace")
    # Match `add(zhc::devices::<ns>::k<Name>Registry,`
    order = re.findall(r"add\(\s*zhc::devices::(\w+)::", txt)
    # Keep first occurrence order, drop duplicates.
    seen, out = set(), []
    for ns in order:
        if ns in seen: continue
        seen.add(ns); out.append(ns)
    # Tier E aggregator — include the remaining vendors alphabetically.
    tail = sorted(d.name for d in ROOT.iterdir()
                   if d.is_dir() and not d.name.startswith("_") and
                   d.name not in seen)
    return out + tail


def scan() -> tuple[list[dict], dict[str, str]]:
    """Enumerate every cpp and return (ordered_infos, sym→vendor)."""
    sym_to_info: dict[str, dict] = {}
    sym_to_vendor: dict[str, str] = {}
    for cpp in ROOT.rglob("*.cpp"):
        name = cpp.name
        if name in ("registry.cpp", "_shared.cpp"): continue
        if name.startswith("_"): continue
        for info in extract_cpp(cpp):
            if not (info["zigbee_models"] or info["manufacturer_names"]
                    or info["fingerprints"]):
                continue
            sym_to_info[info["sym"]] = info
            sym_to_vendor[info["sym"]] = cpp.relative_to(ROOT).parts[0]

    vendor_order = _adapter_vendor_order()
    ordered = []
    for ns in vendor_order:
        ns_dir = ROOT / ns
        if not ns_dir.is_dir(): continue
        for sym in _registry_symbol_order(ns_dir):
            info = sym_to_info.get(sym)
            if info:
                info["vendor"] = ns
                ordered.append(info)
    return ordered, sym_to_vendor


def load_allowlist(path: Path) -> tuple[dict[str, str], list[str]]:
    """Parse `modelID<TAB>reason` lines (`#` comments and blanks skipped).
    Returns ({modelID: reason}, errors). A missing file is an empty list."""
    allow: dict[str, str] = {}
    errs: list[str] = []
    if not path.exists():
        return allow, errs
    for n, line in enumerate(path.read_text().splitlines(), 1):
        if not line.strip() or line.startswith("#"):
            continue
        model, _, reason = line.partition("\t")
        if not reason.strip():
            errs.append(f"allowlist line {n}: {model!r} has no reason")
        elif model in allow:
            errs.append(f"allowlist line {n}: {model!r} listed twice")
        else:
            allow[model] = reason.strip()
    return allow, errs


def main(argv=None):
    global ROOT
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[1])
    ap.add_argument("--root", type=Path, default=ROOT,
                    help="definitions/ directory to scan")
    ap.add_argument("--allowlist", type=Path, default=ALLOWLIST,
                    help="cross-vendor plain modelID allowlist")
    args = ap.parse_args(argv)
    ROOT = args.root.resolve()

    defs, sym_to_vendor = scan()
    print(f"scanned {len(defs)} device cpps", file=sys.stderr)

    # Bucket by (zigbee_model) for non-Tuya, (zigbee_model, manu) for Tuya.
    tuya_buckets = defaultdict(list)
    plain_buckets = defaultdict(list)
    for d in defs:
        if d["manufacturer_names"]:
            for zm in d["zigbee_models"] or [""]:
                for mn in d["manufacturer_names"]:
                    tuya_buckets[(zm, mn)].append(d)
        elif not d["gated"]:   # prefix-only defs are gated, not plain
            for zm in d["zigbee_models"]:
                plain_buckets[zm].append(d)

    hard = []   # real collisions — same matcher key, no disambiguator
    weak_hard = []   # first-found has fewer axes, same vendor (bug)
    weak_soft = []   # first-found worse, cross vendor (inherent)

    def same_vendor(group):
        vs = {g.get("vendor") for g in group}
        return len(vs) == 1

    for key, group in tuya_buckets.items():
        if len(group) < 2: continue
        best_axes = max(g["axes_count"] for g in group)
        first = group[0]
        hard.append(("tuya", key, group))
        if first["axes_count"] < best_axes:
            bucket = weak_hard if same_vendor(group) else weak_soft
            bucket.append(("tuya", key, group))

    for key, group in plain_buckets.items():
        if len(group) < 2: continue
        best_axes = max(g["axes_count"] for g in group)
        first = group[0]
        hard.append(("plain", key, group))
        if first["axes_count"] < best_axes:
            bucket = weak_hard if same_vendor(group) else weak_soft
            bucket.append(("plain", key, group))
    weak = weak_hard

    print(f"\n== Collision summary ==", file=sys.stderr)
    print(f"  Tuya  (zigbeeModel + manuName) collisions: "
          f"{sum(1 for k in hard if k[0]=='tuya')}", file=sys.stderr)
    print(f"  Plain (zigbeeModel)          collisions: "
          f"{sum(1 for k in hard if k[0]=='plain')}", file=sys.stderr)
    print(f"  Weak picks — same vendor    (FAIL)     : "
          f"{len(weak_hard)}", file=sys.stderr)
    print(f"  Weak picks — cross vendor   (warn)     : "
          f"{len(weak_soft)}", file=sys.stderr)

    # Verbose detail for weak picks — these risk wrong-dispatch regressions.
    if weak:
        print(f"\n== Weak first-pick entries ==", file=sys.stderr)
        for kind, key, group in weak[:20]:
            print(f"  {kind} {key}", file=sys.stderr)
            for g in group:
                rel = g["path"].relative_to(ROOT)
                ax = g["axes"]
                sym = (f"fz={int(ax['fz'])} tz={int(ax['tz'])} "
                        f"cfg={int(ax['cfg'])} expo={int(ax['exposes'])}")
                mark = "  [FIRST-PICK]" if g is group[0] else ""
                print(f"    {rel}   {sym}{mark}", file=sys.stderr)

    if weak_soft:
        print(f"\n== Cross-vendor weak picks (informational) ==",
              file=sys.stderr)
        for kind, key, group in weak_soft[:10]:
            vendors = "/".join(g.get("vendor", "?") for g in group)
            print(f"  {kind} {key} — vendors: {vendors}",
                  file=sys.stderr)

    # Cross-vendor plain modelIDs: each must be allowlisted with a reason.
    def vendor_of(d):
        return d["vendor_name"] or d["vendor"]

    cross = {k: g for k, g in plain_buckets.items()
             if len({vendor_of(d) for d in g}) > 1}
    allow, errs = load_allowlist(args.allowlist)
    print(f"  Plain cross-vendor modelIDs (allowlist): "
          f"{len(cross)} ({len(allow)} allowlisted)", file=sys.stderr)
    for key in sorted(cross.keys() - allow.keys()):
        who = ", ".join(sorted({f"{vendor_of(d)} ({d['path'].name})"
                                for d in cross[key]}))
        errs.append(f"cross-vendor plain modelID {key!r} is not allowlisted: "
                    f"{who}")
    for key in sorted(allow.keys() - cross.keys()):
        errs.append(f"stale allowlist entry {key!r}: no longer a "
                    f"cross-vendor plain collision")

    # Fail on same-vendor weak picks (dispatch bugs) and allowlist errors.
    fail = len(weak_hard) > 0 or bool(errs)

    if errs:
        print("\n== Collision allowlist ==", file=sys.stderr)
        for e in errs:
            print(f"  {e}", file=sys.stderr)
    if fail:
        print("\n[FAIL] fingerprint-collision audit", file=sys.stderr)
        return 1
    print("[PASS] fingerprint-collision audit", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
