// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
//
// Matcher Pass 0: exact (modelID, manufacturerName) fingerprint pairs.
//
// A def may list pairs in `fingerprints` (z2m `fingerprint: [{modelID,
// manufacturerName}]`). Pass 0 returns the first def, in registry order, with
// a pair that equals both strings exactly -- before any zigbee_models pass, so
// a plain-model sibling listed earlier cannot steal the device. A def can be
// fingerprint-only (`zigbee_models == nullptr`); every pass must cope.

#include <cassert>
#include <cstddef>

#include "zhc/runtime/definition.hpp"
#include "zhc/runtime/definition_runtime.hpp"

using namespace zhc;

namespace {

constexpr const char* kRgb[]     = { "RGB" };
constexpr const char* kDimmer[]  = { "Dimmer" };
constexpr FingerprintPair kFpA[] = { { "RGB", "DOMRAEM" } };

struct Registry {
    PreparedDefinition a{};   // fingerprint-only: RGB + DOMRAEM
    PreparedDefinition b{};   // plain zigbee_models {"RGB"}
    PreparedDefinition c{};   // unrelated
    const PreparedDefinition* ptrs[3];

    Registry() {
        a.model = "A"; a.fingerprints = kFpA; a.fingerprints_count = 1;
        b.model = "B"; b.zigbee_models = kRgb;    b.zigbee_models_count = 1;
        c.model = "C"; c.zigbee_models = kDimmer; c.zigbee_models_count = 1;
        ptrs[0] = &b;   // B before A: a model pass would pick B
        ptrs[1] = &a;
        ptrs[2] = &c;
    }
    const PreparedDefinition* find(const char* model, const char* manu) const {
        return find_definition(model, manu, ptrs);
    }
};

void pair_exact_match() {
    Registry r;
    assert(r.find("RGB", "DOMRAEM") == &r.a);   // Pass 0 beats earlier plain B
    assert(r.find("RGB", "Acme") == &r.b);      // other manufacturer: plain model
    assert(r.find("RGB", nullptr) == &r.b);     // no manufacturer: never a pair
}

void pair_needs_both() {
    Registry r;
    assert(r.find("RGB", "DOMRAEMX") != &r.a);
    assert(r.find("RGBX", "DOMRAEM") != &r.a);
    assert(r.find("RGB", "domraem") != &r.a);   // pairs are case-exact
    assert(r.find("rgb", "DOMRAEM") != &r.a);
}

void fp_only_def_survives_model_passes() {
    Registry r;
    assert(r.a.zigbee_models == nullptr && r.a.zigbee_models_count == 0);
    assert(r.find("R", "DOMRAEM") != &r.a);     // substring pass
    assert(r.find("rgb", "Acme") == &r.b);      // case-insensitive pass
    assert(r.find("RGBWWW", "Acme") != &r.a);
    // find_definition_by_model has no manufacturer: it must skip A too.
    assert(find_definition_by_model("RGB", r.ptrs) == &r.b);
    assert(find_definition_by_model("rgb", r.ptrs) == &r.b);
    assert(find_definition_by_model("RGBWWW", r.ptrs) != &r.a);
}

void registry_order_decides_between_pairs() {
    Registry r;
    PreparedDefinition a2{};
    a2.model = "A2"; a2.fingerprints = kFpA; a2.fingerprints_count = 1;
    const PreparedDefinition* ptrs[] = { &a2, &r.a, &r.b };
    assert(find_definition("RGB", "DOMRAEM", ptrs) == &a2);
}

}  // namespace

int main() {
    pair_exact_match();
    pair_needs_both();
    fp_only_def_survives_model_passes();
    registry_order_decides_between_pairs();
    return 0;
}
