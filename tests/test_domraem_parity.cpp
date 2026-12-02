// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
//
// Parity tests for the Domraem DOM-Z-105P "5 in 1" LED controller family.
// Every variant is a plain z2m m.light(...) device, but the auto-generator
// collapses m.light() to on/off + brightness only, dropping the colorTemp
// and/or color axes. z2m wires the full set per modelID:
//
//   RGB    m.light({color:{modes:["hs"]}})                  -> + hue/saturation
//   RGBW   m.light({colorTemp:[158,495], color:{xy,hs}})    -> + CT + xy + hs
//   RGBWC  m.light({colorTemp:[158,495], color:{xy,hs}})    -> + CT + xy + hs
//   CCT    m.light({colorTemp:[158,495]})                   -> + color_temp
//   WW/CW  m.light({colorTemp:[158,500]})                   -> + color_temp
//   DIMMER m.light()                                        -> on/off + level (clean)
//
// This fixture pins that the restored converters decode the regained axes and
// that each variant carries exactly the axes z2m declares (RGB has no
// color_temp; CCT/WW-CW have no hue/color_x).

#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <span>
#include <vector>

#include "definitions/_generic/_shared.hpp"
#include "zhc/devices/lumi_registry.hpp"
#include "zhc/devices/tuya_registry.hpp"
#include "zhc/devices/moes_registry.hpp"
#include "zhc/devices/philips_registry.hpp"
#include "zhc/devices/sonoff_registry.hpp"
#include "zhc/devices/heiman_registry.hpp"
#include "zhc/devices/saswell_registry.hpp"
#include "zhc/devices/efekta_registry.hpp"
#include "zhc/devices/schneider_registry.hpp"
#include "zhc/devices/ikea_registry.hpp"
#include "zhc/devices/innr_registry.hpp"
#include "zhc/devices/gledopto_registry.hpp"
#include "zhc/devices/sunricher_registry.hpp"
#include "zhc/devices/namron_registry.hpp"
#include "zhc/devices/ledvance_registry.hpp"
#include "zhc/devices/osram_registry.hpp"
#include "zhc/devices/adeo_registry.hpp"
#include "zhc/devices/legrand_registry.hpp"
#include "zhc/devices/shinasystem_registry.hpp"
#include "zhc/devices/third_reality_registry.hpp"
#include "zhc/devices/robb_registry.hpp"
#include "zhc/devices/paulmann_registry.hpp"
#include "zhc/devices/orvibo_registry.hpp"
#include "zhc/devices/slacky_diy_registry.hpp"
#include "zhc/devices/nue_3a_registry.hpp"
#include "zhc/devices/muller_licht_registry.hpp"
#include "zhc/devices/develco_registry.hpp"
#include "zhc/devices/iluminize_registry.hpp"
#include "zhc/devices/hive_registry.hpp"
#include "zhc/devices/feibit_registry.hpp"
#include "zhc/devices/yale_registry.hpp"
#include "zhc/devices/sengled_registry.hpp"
#include "zhc/devices/smartthings_registry.hpp"
#include "zhc/devices/yokis_registry.hpp"
#include "zhc/devices/zemismart_registry.hpp"
#include "zhc/devices/ewelink_registry.hpp"
#include "zhc/devices/candeo_registry.hpp"
#include "zhc/devices/sylvania_registry.hpp"
#include "zhc/devices/sinope_registry.hpp"
#include "zhc/devices/qa_registry.hpp"
#include "zhc/devices/lincukoo_registry.hpp"
#include "zhc/devices/bitron_registry.hpp"
#include "zhc/devices/aurora_lighting_registry.hpp"
#include "zhc/devices/immax_registry.hpp"
#include "zhc/devices/bosch_registry.hpp"
#include "zhc/devices/shelly_registry.hpp"
#include "zhc/devices/owon_registry.hpp"
#include "zhc/devices/adurosmart_registry.hpp"
#include "zhc/devices/tier_e_registries.hpp"
#include "zhc/runtime/definition.hpp"
#include "zhc/runtime/definition_runtime.hpp"
#include "zhc/runtime/dispatch.hpp"
#include "zhc/types.hpp"
#include "zhc/zcl/decoder.hpp"

namespace zhc::devices::domraem {
extern const PreparedDefinition kDef_DOM_Z_105P_RGB;     // hs color, no CT
extern const PreparedDefinition kDef_DOM_Z_105P_RGBW;    // CT + xy + hs
extern const PreparedDefinition kDef_DOM_Z_105P_RGBCCT;  // CT + xy + hs (modelID RGBWC)
extern const PreparedDefinition kDef_DOM_Z_105P_CCT;     // CT only
extern const PreparedDefinition kDef_DOM_Z_105P_WW_CW;   // CT only
}  // namespace zhc::devices::domraem

using namespace zhc;

namespace {

InboundApsFrame make_frame(std::uint16_t cluster, std::uint8_t src_ep,
                           std::span<const std::uint8_t> bytes) {
    InboundApsFrame f{};
    f.cluster_id   = cluster;
    f.src_endpoint = src_ep;
    f.dst_endpoint = 1;
    f.linkquality  = 0xC8;
    f.data         = bytes;
    return f;
}

bool def_exposes(const PreparedDefinition& def, const char* key) {
    for (std::size_t i = 0; i < def.exposes_count; ++i)
        if (def.exposes[i].name && std::strcmp(def.exposes[i].name, key) == 0) return true;
    return false;
}

bool def_binds(const PreparedDefinition& def, std::uint8_t ep, std::uint16_t cluster) {
    for (std::size_t i = 0; i < def.bindings_count; ++i)
        if (def.bindings[i].endpoint == ep && def.bindings[i].cluster_id == cluster) return true;
    return false;
}

bool has_fz(const PreparedDefinition& def, const FzConverter* conv) {
    for (std::size_t i = 0; i < def.from_zigbee_count; ++i)
        if (def.from_zigbee[i] == conv) return true;
    return false;
}

bool has_tz(const PreparedDefinition& def, const TzConverter* conv) {
    for (std::size_t i = 0; i < def.to_zigbee_count; ++i)
        if (def.to_zigbee[i] == conv) return true;
    return false;
}

DispatchResult dispatch_zcl_ep(RuntimeContext& ctx, const PreparedDefinition& def,
                               std::uint16_t cluster_id, std::uint8_t src_ep,
                               const char* cluster_name,
                               std::span<const std::uint8_t> bytes) {
    auto raw = make_frame(cluster_id, src_ep, bytes);
    DecodedMessage msg{};
    assert(decode_frame(raw, {}, msg));
    msg.cluster = cluster_name;
    return dispatch_from_zigbee(msg, {}, def, raw, ctx);
}

// ZCL attribute report builder (fc=0x18 S->C, tsn, cmd=0x0A, one record).
std::vector<std::uint8_t> attr_report(std::uint16_t attr_id, std::uint8_t type,
                                      std::span<const std::uint8_t> value) {
    std::vector<std::uint8_t> v{0x18, 0x42, 0x0A};
    v.push_back(static_cast<std::uint8_t>(attr_id & 0xFF));
    v.push_back(static_cast<std::uint8_t>(attr_id >> 8));
    v.push_back(type);
    for (auto b : value) v.push_back(b);
    return v;
}

// lightingColorCtrl (0x0300) colorTemperature (0x0007, u16 mireds) -> color_temp.
void check_color_temp(const PreparedDefinition& def) {
    assert(def_exposes(def, "color_temp"));
    assert(def_binds(def, 1, 0x0300));
    assert(has_fz(def, &::zhc::generic::kFzColorTemperature));
    assert(has_tz(def, &::zhc::generic::kTzColorTemp));

    RuntimeContext c{};
    const std::array<std::uint8_t, 2> ct = {0x9A, 0x01};  // 410 mireds LE
    auto r = dispatch_zcl_ep(c, def, 0x0300, 1, "lightingColorCtrl",
                             attr_report(0x0007, 0x21,
                                         std::span<const std::uint8_t>(ct.data(), ct.size())));
    assert(r.any_matched);
    assert(r.merged.find("color_temp") != nullptr);
}

// lightingColorCtrl currentHue (0x0000) + currentSaturation (0x0001) -> hue/saturation.
void check_hue_sat(const PreparedDefinition& def) {
    assert(def_exposes(def, "hue"));
    assert(def_exposes(def, "saturation"));
    assert(def_binds(def, 1, 0x0300));
    assert(has_fz(def, &::zhc::generic::kFzColor));
    assert(has_tz(def, &::zhc::generic::kTzColor));

    RuntimeContext c1{};
    const std::array<std::uint8_t, 1> h = {0x80};  // hue 128
    auto hr = dispatch_zcl_ep(c1, def, 0x0300, 1, "lightingColorCtrl",
                              attr_report(0x0000, 0x20,
                                          std::span<const std::uint8_t>(h.data(), h.size())));
    assert(hr.any_matched);
    assert(hr.merged.find("hue") != nullptr);

    RuntimeContext c2{};
    const std::array<std::uint8_t, 1> s = {0xC0};  // saturation 192
    auto sr = dispatch_zcl_ep(c2, def, 0x0300, 1, "lightingColorCtrl",
                              attr_report(0x0001, 0x20,
                                          std::span<const std::uint8_t>(s.data(), s.size())));
    assert(sr.any_matched);
    assert(sr.merged.find("saturation") != nullptr);
}

// lightingColorCtrl currentX (0x0003) + currentY (0x0004) -> color_x/color_y.
void check_xy(const PreparedDefinition& def) {
    assert(def_exposes(def, "color_x"));
    assert(def_exposes(def, "color_y"));

    RuntimeContext c1{};
    const std::array<std::uint8_t, 2> x = {0x00, 0x80};  // 0x8000 LE
    auto xr = dispatch_zcl_ep(c1, def, 0x0300, 1, "lightingColorCtrl",
                              attr_report(0x0003, 0x21,
                                          std::span<const std::uint8_t>(x.data(), x.size())));
    assert(xr.any_matched);
    assert(xr.merged.find("color_x") != nullptr);

    RuntimeContext c2{};
    const std::array<std::uint8_t, 2> y = {0x00, 0x40};  // 0x4000 LE
    auto yr = dispatch_zcl_ep(c2, def, 0x0300, 1, "lightingColorCtrl",
                              attr_report(0x0004, 0x21,
                                          std::span<const std::uint8_t>(y.data(), y.size())));
    assert(yr.any_matched);
    assert(yr.merged.find("color_y") != nullptr);
}

// Every variant keeps the base on/off + brightness surface + bindings.
void check_base(const PreparedDefinition& def) {
    assert(def_exposes(def, "state"));
    assert(def_exposes(def, "brightness"));
    assert(def_binds(def, 1, 0x0006));
    assert(def_binds(def, 1, 0x0008));
}

void test_rgb() {
    using namespace zhc::devices::domraem;
    const auto& def = kDef_DOM_Z_105P_RGB;
    check_base(def);
    check_hue_sat(def);
    // RGB is hs-only: NO colorTemp, NO xy axes.
    assert(!def_exposes(def, "color_temp"));
    assert(!def_exposes(def, "color_x"));
    assert(!has_fz(def, &::zhc::generic::kFzColorTemperature));
}

void test_rgbw() {
    using namespace zhc::devices::domraem;
    for (const PreparedDefinition* defp : {&kDef_DOM_Z_105P_RGBW, &kDef_DOM_Z_105P_RGBCCT}) {
        const auto& def = *defp;
        check_base(def);
        check_color_temp(def);
        check_hue_sat(def);
        check_xy(def);
    }
}

void test_cct() {
    using namespace zhc::devices::domraem;
    for (const PreparedDefinition* defp : {&kDef_DOM_Z_105P_CCT, &kDef_DOM_Z_105P_WW_CW}) {
        const auto& def = *defp;
        check_base(def);
        check_color_temp(def);
        // Tunable-white only: NO color axes.
        assert(!def_exposes(def, "hue"));
        assert(!def_exposes(def, "saturation"));
        assert(!def_exposes(def, "color_x"));
        assert(!has_fz(def, &::zhc::generic::kFzColor));
    }
}


// The registry as the hub orders it: zhac-components/components/zhc_adapter/
// src/zhc_adapter.cpp merge_registries() (:485-:594) adds the named vendors in
// this exact order (Paulmann at :534) and then loops kTierERegistries (:590).
// find_definition's Pass 0 / Pass 2 return the FIRST hit, so the order is part
// of what these tests pin. Keep in step with merge_registries().
std::vector<const PreparedDefinition*> merged_registry() {
    std::vector<const PreparedDefinition*> v;
    const auto add = [&v](const PreparedDefinition* const* src, std::size_t n) {
        v.insert(v.end(), src, src + n);
    };
    add(zhc::devices::lumi::kLumiRegistry, zhc::devices::lumi::kLumiRegistryCount);
    add(zhc::devices::tuya::kTuyaRegistry, zhc::devices::tuya::kTuyaRegistryCount);
    add(zhc::devices::moes::kMoesRegistry, zhc::devices::moes::kMoesRegistryCount);
    add(zhc::devices::philips::kPhilipsRegistry, zhc::devices::philips::kPhilipsRegistryCount);
    add(zhc::devices::sonoff::kSonoffRegistry, zhc::devices::sonoff::kSonoffRegistryCount);
    add(zhc::devices::heiman::kHeimanRegistry, zhc::devices::heiman::kHeimanRegistryCount);
    add(zhc::devices::saswell::kSaswellRegistry, zhc::devices::saswell::kSaswellRegistryCount);
    add(zhc::devices::efekta::kEfektaRegistry, zhc::devices::efekta::kEfektaRegistryCount);
    add(zhc::devices::schneider::kSchneiderRegistry, zhc::devices::schneider::kSchneiderRegistryCount);
    add(zhc::devices::ikea::kIkeaRegistry, zhc::devices::ikea::kIkeaRegistryCount);
    add(zhc::devices::innr::kInnrRegistry, zhc::devices::innr::kInnrRegistryCount);
    add(zhc::devices::gledopto::kGledoptoRegistry, zhc::devices::gledopto::kGledoptoRegistryCount);
    add(zhc::devices::sunricher::kSunricherRegistry, zhc::devices::sunricher::kSunricherRegistryCount);
    add(zhc::devices::namron::kNamronRegistry, zhc::devices::namron::kNamronRegistryCount);
    add(zhc::devices::ledvance::kLedvanceRegistry, zhc::devices::ledvance::kLedvanceRegistryCount);
    add(zhc::devices::osram::kOsramRegistry, zhc::devices::osram::kOsramRegistryCount);
    add(zhc::devices::adeo::kAdeoRegistry, zhc::devices::adeo::kAdeoRegistryCount);
    add(zhc::devices::legrand::kLegrandRegistry, zhc::devices::legrand::kLegrandRegistryCount);
    add(zhc::devices::shinasystem::kShinasystemRegistry, zhc::devices::shinasystem::kShinasystemRegistryCount);
    add(zhc::devices::third_reality::kThirdRealityRegistry, zhc::devices::third_reality::kThirdRealityRegistryCount);
    add(zhc::devices::robb::kRobbRegistry, zhc::devices::robb::kRobbRegistryCount);
    add(zhc::devices::paulmann::kPaulmannRegistry, zhc::devices::paulmann::kPaulmannRegistryCount);
    add(zhc::devices::orvibo::kOrviboRegistry, zhc::devices::orvibo::kOrviboRegistryCount);
    add(zhc::devices::slacky_diy::kSlackyDiyRegistry, zhc::devices::slacky_diy::kSlackyDiyRegistryCount);
    add(zhc::devices::nue_3a::kNue3aRegistry, zhc::devices::nue_3a::kNue3aRegistryCount);
    add(zhc::devices::muller_licht::kMullerLichtRegistry, zhc::devices::muller_licht::kMullerLichtRegistryCount);
    add(zhc::devices::develco::kDevelcoRegistry, zhc::devices::develco::kDevelcoRegistryCount);
    add(zhc::devices::iluminize::kIluminizeRegistry, zhc::devices::iluminize::kIluminizeRegistryCount);
    add(zhc::devices::hive::kHiveRegistry, zhc::devices::hive::kHiveRegistryCount);
    add(zhc::devices::feibit::kFeibitRegistry, zhc::devices::feibit::kFeibitRegistryCount);
    add(zhc::devices::yale::kYaleRegistry, zhc::devices::yale::kYaleRegistryCount);
    add(zhc::devices::sengled::kSengledRegistry, zhc::devices::sengled::kSengledRegistryCount);
    add(zhc::devices::smartthings::kSmartthingsRegistry, zhc::devices::smartthings::kSmartthingsRegistryCount);
    add(zhc::devices::yokis::kYokisRegistry, zhc::devices::yokis::kYokisRegistryCount);
    add(zhc::devices::zemismart::kZemismartRegistry, zhc::devices::zemismart::kZemismartRegistryCount);
    add(zhc::devices::ewelink::kEwelinkRegistry, zhc::devices::ewelink::kEwelinkRegistryCount);
    add(zhc::devices::candeo::kCandeoRegistry, zhc::devices::candeo::kCandeoRegistryCount);
    add(zhc::devices::sylvania::kSylvaniaRegistry, zhc::devices::sylvania::kSylvaniaRegistryCount);
    add(zhc::devices::sinope::kSinopeRegistry, zhc::devices::sinope::kSinopeRegistryCount);
    add(zhc::devices::qa::kQaRegistry, zhc::devices::qa::kQaRegistryCount);
    add(zhc::devices::lincukoo::kLincukooRegistry, zhc::devices::lincukoo::kLincukooRegistryCount);
    add(zhc::devices::bitron::kBitronRegistry, zhc::devices::bitron::kBitronRegistryCount);
    add(zhc::devices::aurora_lighting::kAuroraLightingRegistry, zhc::devices::aurora_lighting::kAuroraLightingRegistryCount);
    add(zhc::devices::immax::kImmaxRegistry, zhc::devices::immax::kImmaxRegistryCount);
    add(zhc::devices::bosch::kBoschRegistry, zhc::devices::bosch::kBoschRegistryCount);
    add(zhc::devices::shelly::kShellyRegistry, zhc::devices::shelly::kShellyRegistryCount);
    add(zhc::devices::owon::kOwonRegistry, zhc::devices::owon::kOwonRegistryCount);
    add(zhc::devices::adurosmart::kAdurosmartRegistry, zhc::devices::adurosmart::kAdurosmartRegistryCount);
    for (std::size_t i = 0; i < zhc::devices::tier_e::kTierERegistriesCount; ++i) {
        const auto& e = zhc::devices::tier_e::kTierERegistries[i];
        add(e.reg, e.count);
    }
    return v;
}

// find_definition through the merged registry; the def's z2m `model`, or
// nullptr when nothing matches.
const char* resolve(const char* model_id, const char* manufacturer) {
    static const auto reg = merged_registry();
    const auto* d = find_definition(model_id, manufacturer, reg);
    return d ? d->model : nullptr;
}

bool same(const char* a, const char* b) {
    return a && b ? std::strcmp(a, b) == 0 : a == b;
}

// R14: defs that z2m tells apart only by keys the hub cannot check (endpoints, dateCode ...) keep the resolution they had
// before the sweep: the first def in registry order that held the modelID as a plain model (the pair goes to those
// only), or nothing when none did. Expected values: what find_definition returned on the pre-sweep defs (704c62f).
void test_shared_sibling_resolution() {
    assert(same(resolve("66666",             "eWeLink"),   "SNZB-03"));                 // not SNZB-02 (sonoff.ts:9296 / :9753)
    assert(same(resolve("EcoDim-Zigbee 3.0", "EcoDim BV"), "Eco-Dim.07/Eco-Dim.10"));  // not the Eco-Dim.05 duo
    assert(same(resolve("GL-C-007",          "GLEDOPTO"),  nullptr));                   // seven Gledopto defs, none held it
    assert(same(resolve("GLEDOPTO",          "GLEDOPTO"),  nullptr));
}

// Spec 2026-12-02 section 3: fingerprint-only z2m defs resolve by the exact
// (modelID, manufacturerName) pair, nothing else claims their modelIDs.
// Expected values checked against zhc v26.139.0 src/devices/:
//   domraem.ts:6/13/41  RGB, RGBW, DIMMER x "DOMRAEM" (fingerprint-only)
//   paulmann.ts:377     RGB x "Paulmann Licht GmbH" -> 150257
//   paulmann.ts:104/139/228  RGBW x "Paulmann Licht GmbH" on three defs
//                       (948.47/29165, 500.47, 924.70). Only the first has
//                       the bare pair; the other two also need a
//                       softwareBuildID, so z2m falls back to the first for
//                       a device without those keys and ZHAC gives the pair
//                       to that def alone (R11/R12)
//   ctm.ts:1935         DIMMER x "NorLum Dim OP" -> 4503145
//   RGB / DIMMER are plain zigbeeModel of no upstream def (gledopto.ts:1305
//   is an enum value), so an unknown manufacturer resolves to nothing.
void test_resolution() {
    assert(same(resolve("RGB",    "DOMRAEM"),             "DOM-Z-105P_RGB"));
    assert(same(resolve("RGB",    "Paulmann Licht GmbH"), "150257"));
    assert(same(resolve("RGB",    "Acme"),                nullptr));
    assert(same(resolve("RGBW",   "DOMRAEM"),             "DOM-Z-105P_RGBW"));
    // R12: the softwareBuildID-qualified 500.47 / 924.70 entries carry no pair (R11); the unqualified pair of
    // paulmann.ts:104 is z2m's pick (first match at equal priority, in index order).
    assert(same(resolve("RGBW",   "Paulmann Licht GmbH"), "948.47/29165"));
    assert(same(resolve("DIMMER", "DOMRAEM"),             "DOM-Z-105P_DIMMER"));
    assert(same(resolve("DIMMER", "NorLum Dim OP"),       "4503145"));
    assert(same(resolve("DIMMER", "Acme"),                nullptr));
}

// R15: three ZHAC defs held a modelID plain although z2m gates it by manufacturerName, so a bare `TS011F` / `TS0222`
// took the wrong def. Expected values from zhc v26.139.0 src/devices/:
//   lidl.ts:227-235     HG06337: {TS011F x _TZ3000_plyvnuf5 / _wamqdr3f / _00mk2xzy / _upjrsxh1} plus the
//                       manufacturerName-only entries _TZ3000_kdi2o9m6 and _TZ3000_00mk2xzy (z2m reaches the def
//                       through the TS011F index bucket, so they apply to TS011F). The generic plug is
//                       tuya.ts:13514 (`zigbeeModel: ["TS011F"]`), the only plain TS011F.
//   konke.ts:109        KK-ES-J01W: {TS0222 x _TYZB01_fi5yftwv} and the ungated {modelID: 3AFE090103021000}
//   tuya.ts:16264       TS0222 x six manufacturers -> Tuya TS0222
//   hobeian.ts:971      `ZG-106Z` / `HS106Z` stay plain zigbeeModel of the (not ported) ZG-106Z, held by Tuya TS0222
void test_tuya_styled_gates() {
    for (const char* manu : {"_TZ3000_kdi2o9m6", "_TZ3000_plyvnuf5", "_TZ3000_wamqdr3f",
                             "_TZ3000_00mk2xzy", "_TZ3000_upjrsxh1"})
        assert(same(resolve("TS011F", manu), "HG06337"));
    // Any other Tuya plug stays on the generic def (model "TS011F"), not the Lidl one.
    assert(same(resolve("TS011F", "_TZ3000_zzzzzzzz"), "TS011F"));

    assert(same(resolve("TS0222", "_TYZB01_fi5yftwv"), "KK-ES-J01W"));
    // z2m's ungated entry: Konke's own modelID resolves for any manufacturer.
    assert(same(resolve("3AFE090103021000", "Konke"), "KK-ES-J01W"));
    for (const char* manu : {"_TYZB01_4mdqxxnn", "_TYZB01_m6ec2pgj", "_TZ3000_do6txrcw",
                             "_TZ3000_7kscdesh", "_TZ3000_hy6ncvmw", "_TZ3000_7y90pany"})
        assert(same(resolve("TS0222", manu), "TS0222"));
    // The HOBEIAN ZG-106Z aliases ride on the same def and must not be gated away.
    assert(same(resolve("ZG-106Z", "HOBEIAN"), "TS0222"));
    assert(same(resolve("HS106Z", "HYSYIOT"), "TS0222"));
    // An unlisted TS0222 manufacturer takes neither Konke nor the Tuya illuminance def (z2m: no match).
    assert(same(resolve("TS0222", "Acme"), nullptr));

    // TS0219: immax.ts:343 is the only plain zigbeeModel, so a TS0219 siren of any other brand resolves to it
    // (R15a: ZHAC's own "panic button v2" def had no upstream twin and is gone); Cleverio and Woox gate by
    // manufacturerName (cleverio.ts:13, woox.ts:70).
    assert(same(resolve("TS0219", "_TZ3000_anything"), "07504L"));
    assert(same(resolve("TS0219", "_TZ3000_vdfwjopk"), "SA100"));
    for (const char* manu : {"_TYZB01_ynsiasng", "_TYZB01_bwsijaty", "_TYZB01_rs7ff6o7"})
        assert(same(resolve("TS0219", manu), "R7051"));
}

}  // namespace

int main() {
    test_rgb();
    test_rgbw();
    test_cct();
    test_shared_sibling_resolution();
    test_resolution();
    test_tuya_styled_gates();
    return 0;
}
