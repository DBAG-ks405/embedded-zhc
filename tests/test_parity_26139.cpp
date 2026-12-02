// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
//
// zigbee-herdsman-converters v26.133.0 → v26.139.0 parity window (R11).
// Pins what was hand-written this window; triage in
// zhac-tools/parity/catchup_26133_26139/R11_TRIAGE.md.
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <span>
#include <string>
#include <vector>
#include "definitions/tuya/_shared.hpp"
#include "zhc/devices/adeo_registry.hpp"
#include "zhc/devices/adurosmart_registry.hpp"
#include "zhc/devices/aurora_lighting_registry.hpp"
#include "zhc/devices/bitron_registry.hpp"
#include "zhc/devices/bosch_registry.hpp"
#include "zhc/devices/candeo_registry.hpp"
#include "zhc/devices/develco_registry.hpp"
#include "zhc/devices/efekta_registry.hpp"
#include "zhc/devices/ewelink_registry.hpp"
#include "zhc/devices/feibit_registry.hpp"
#include "zhc/devices/gledopto_registry.hpp"
#include "zhc/devices/heiman_registry.hpp"
#include "zhc/devices/hive_registry.hpp"
#include "zhc/devices/ikea_registry.hpp"
#include "zhc/devices/iluminize_registry.hpp"
#include "zhc/devices/immax_registry.hpp"
#include "zhc/devices/innr_registry.hpp"
#include "zhc/devices/ledvance_registry.hpp"
#include "zhc/devices/legrand_registry.hpp"
#include "zhc/devices/lincukoo_registry.hpp"
#include "zhc/devices/lumi_registry.hpp"
#include "zhc/devices/moes_registry.hpp"
#include "zhc/devices/muller_licht_registry.hpp"
#include "zhc/devices/namron_registry.hpp"
#include "zhc/devices/nue_3a_registry.hpp"
#include "zhc/devices/orvibo_registry.hpp"
#include "zhc/devices/osram_registry.hpp"
#include "zhc/devices/owon_registry.hpp"
#include "zhc/devices/paulmann_registry.hpp"
#include "zhc/devices/philips_registry.hpp"
#include "zhc/devices/qa_registry.hpp"
#include "zhc/devices/robb_registry.hpp"
#include "zhc/devices/saswell_registry.hpp"
#include "zhc/devices/schneider_registry.hpp"
#include "zhc/devices/sengled_registry.hpp"
#include "zhc/devices/shelly_registry.hpp"
#include "zhc/devices/shinasystem_registry.hpp"
#include "zhc/devices/sinope_registry.hpp"
#include "zhc/devices/slacky_diy_registry.hpp"
#include "zhc/devices/smartthings_registry.hpp"
#include "zhc/devices/sonoff_registry.hpp"
#include "zhc/devices/sunricher_registry.hpp"
#include "zhc/devices/sylvania_registry.hpp"
#include "zhc/devices/third_reality_registry.hpp"
#include "zhc/devices/tier_e_registries.hpp"
#include "zhc/devices/tuya_registry.hpp"
#include "zhc/devices/yale_registry.hpp"
#include "zhc/devices/yokis_registry.hpp"
#include "zhc/devices/zemismart_registry.hpp"
#include "zhc/runtime/definition.hpp"
#include "zhc/runtime/definition_runtime.hpp"
#include "zhc/runtime/dispatch.hpp"
#include "zhc/types.hpp"
#include "zhc/zcl/decoder.hpp"
#include "test_ctx.hpp"

using namespace zhc;

namespace {

int g_failures = 0;
void check(bool cond, const char* what) {
    if (!cond) { std::printf("  FAIL: %s\n", what); ++g_failures; }
}
bool approx(float a, float b, float eps = 0.01f) { return std::fabs(a - b) <= eps; }

// The registries in zhc_adapter.cpp's order: vendor registries, tier E last.
const std::vector<const PreparedDefinition*>& registries() {
    static std::vector<const PreparedDefinition*> reg;
    if (!reg.empty()) return reg;
    auto add = [&](const PreparedDefinition* const* r, std::size_t n) { reg.insert(reg.end(), r, r + n); };
    add(devices::lumi::kLumiRegistry, devices::lumi::kLumiRegistryCount);
    add(devices::tuya::kTuyaRegistry, devices::tuya::kTuyaRegistryCount);
    add(devices::moes::kMoesRegistry, devices::moes::kMoesRegistryCount);
    add(devices::philips::kPhilipsRegistry, devices::philips::kPhilipsRegistryCount);
    add(devices::sonoff::kSonoffRegistry, devices::sonoff::kSonoffRegistryCount);
    add(devices::heiman::kHeimanRegistry, devices::heiman::kHeimanRegistryCount);
    add(devices::saswell::kSaswellRegistry, devices::saswell::kSaswellRegistryCount);
    add(devices::efekta::kEfektaRegistry, devices::efekta::kEfektaRegistryCount);
    add(devices::schneider::kSchneiderRegistry, devices::schneider::kSchneiderRegistryCount);
    add(devices::ikea::kIkeaRegistry, devices::ikea::kIkeaRegistryCount);
    add(devices::innr::kInnrRegistry, devices::innr::kInnrRegistryCount);
    add(devices::gledopto::kGledoptoRegistry, devices::gledopto::kGledoptoRegistryCount);
    add(devices::sunricher::kSunricherRegistry, devices::sunricher::kSunricherRegistryCount);
    add(devices::namron::kNamronRegistry, devices::namron::kNamronRegistryCount);
    add(devices::ledvance::kLedvanceRegistry, devices::ledvance::kLedvanceRegistryCount);
    add(devices::osram::kOsramRegistry, devices::osram::kOsramRegistryCount);
    add(devices::adeo::kAdeoRegistry, devices::adeo::kAdeoRegistryCount);
    add(devices::legrand::kLegrandRegistry, devices::legrand::kLegrandRegistryCount);
    add(devices::shinasystem::kShinasystemRegistry, devices::shinasystem::kShinasystemRegistryCount);
    add(devices::third_reality::kThirdRealityRegistry, devices::third_reality::kThirdRealityRegistryCount);
    add(devices::robb::kRobbRegistry, devices::robb::kRobbRegistryCount);
    add(devices::paulmann::kPaulmannRegistry, devices::paulmann::kPaulmannRegistryCount);
    add(devices::orvibo::kOrviboRegistry, devices::orvibo::kOrviboRegistryCount);
    add(devices::slacky_diy::kSlackyDiyRegistry, devices::slacky_diy::kSlackyDiyRegistryCount);
    add(devices::nue_3a::kNue3aRegistry, devices::nue_3a::kNue3aRegistryCount);
    add(devices::muller_licht::kMullerLichtRegistry, devices::muller_licht::kMullerLichtRegistryCount);
    add(devices::develco::kDevelcoRegistry, devices::develco::kDevelcoRegistryCount);
    add(devices::iluminize::kIluminizeRegistry, devices::iluminize::kIluminizeRegistryCount);
    add(devices::hive::kHiveRegistry, devices::hive::kHiveRegistryCount);
    add(devices::feibit::kFeibitRegistry, devices::feibit::kFeibitRegistryCount);
    add(devices::yale::kYaleRegistry, devices::yale::kYaleRegistryCount);
    add(devices::sengled::kSengledRegistry, devices::sengled::kSengledRegistryCount);
    add(devices::smartthings::kSmartthingsRegistry, devices::smartthings::kSmartthingsRegistryCount);
    add(devices::yokis::kYokisRegistry, devices::yokis::kYokisRegistryCount);
    add(devices::zemismart::kZemismartRegistry, devices::zemismart::kZemismartRegistryCount);
    add(devices::ewelink::kEwelinkRegistry, devices::ewelink::kEwelinkRegistryCount);
    add(devices::candeo::kCandeoRegistry, devices::candeo::kCandeoRegistryCount);
    add(devices::sylvania::kSylvaniaRegistry, devices::sylvania::kSylvaniaRegistryCount);
    add(devices::sinope::kSinopeRegistry, devices::sinope::kSinopeRegistryCount);
    add(devices::qa::kQaRegistry, devices::qa::kQaRegistryCount);
    add(devices::lincukoo::kLincukooRegistry, devices::lincukoo::kLincukooRegistryCount);
    add(devices::bitron::kBitronRegistry, devices::bitron::kBitronRegistryCount);
    add(devices::aurora_lighting::kAuroraLightingRegistry, devices::aurora_lighting::kAuroraLightingRegistryCount);
    add(devices::immax::kImmaxRegistry, devices::immax::kImmaxRegistryCount);
    add(devices::bosch::kBoschRegistry, devices::bosch::kBoschRegistryCount);
    add(devices::shelly::kShellyRegistry, devices::shelly::kShellyRegistryCount);
    add(devices::owon::kOwonRegistry, devices::owon::kOwonRegistryCount);
    add(devices::adurosmart::kAdurosmartRegistry, devices::adurosmart::kAdurosmartRegistryCount);
    for (std::size_t i = 0; i < devices::tier_e::kTierERegistriesCount; ++i)
        add(devices::tier_e::kTierERegistries[i].reg, devices::tier_e::kTierERegistries[i].count);
    return reg;
}
std::span<const PreparedDefinition* const> all() {
    return std::span<const PreparedDefinition* const>(registries().data(), registries().size());
}

struct Want { const char* zm; const char* manu; const char* model; };
void resolves(const Want& w) {
    const PreparedDefinition* d = find_definition(w.zm, w.manu, all());
    if (!d || std::strcmp(d->model, w.model) != 0) {
        std::printf("  %s/%s -> %s (want %s)\n", w.zm, w.manu, d ? d->model : "none", w.model);
        check(false, "resolves");
    }
}
const PreparedDefinition& def_for(const char* zm, const char* manu) {
    static const PreparedDefinition kNone{};
    const PreparedDefinition* d = find_definition(zm, manu, all());
    if (!d) { std::printf("  %s/%s resolves to nothing\n", zm, manu); check(false, "definition found"); }
    return d ? *d : kNone;
}
const Expose* find_expose(const PreparedDefinition& d, const char* name) {
    for (std::size_t i = 0; i < d.exposes_count; ++i)
        if (std::strcmp(d.exposes[i].name, name) == 0) return &d.exposes[i];
    return nullptr;
}
bool has_expose(const PreparedDefinition& d, const char* name) { return find_expose(d, name) != nullptr; }
bool has_option(const Expose* e, const char* value) {
    for (std::size_t i = 0; e && i < e->enum_count; ++i)
        if (std::strcmp(e->enum_values[i], value) == 0) return true;
    return false;
}
bool has_wl(const PreparedDefinition& d, const char* vendor, const char* model) {
    for (std::size_t i = 0; i < d.white_labels_count; ++i)
        if (std::strcmp(d.white_labels[i].vendor, vendor) == 0 && std::strcmp(d.white_labels[i].model, model) == 0)
            return true;
    return false;
}

// ── Tuya datapoint path ─────────────────────────────────────────────
const tuya::TuyaDatapointMap* map_of(const PreparedDefinition& def) {
    for (std::size_t i = 0; i < def.from_zigbee_count; ++i) {
        const FzConverter* c = def.from_zigbee[i];
        if (c && c->family == FrameFamily::TuyaDp && c->user_config)
            return static_cast<const tuya::TuyaDatapointMap*>(c->user_config);
    }
    return nullptr;
}
using Out = FixedPayload<ZHC_FIXED_PAYLOAD_CAP>;
Out run_dp(const PreparedDefinition& def, const TuyaDpRecord& rec) {
    Out out{};
    const auto* map = map_of(def);
    if (!map) return out;
    FzConverter cvt = tuya::kFzTuyaDatapoints;
    cvt.user_config = map;
    DecodedMessage msg{};
    // The payload's texts live in ctx, and the caller reads them after we return (tests/README.md).
    RuntimeContext& ctx = test_ctx();
    tuya::fz_tuya_datapoints(std::span<const TuyaDpRecord>(&rec, 1), msg, cvt, def, ctx, out);
    return out;
}
Out dp_bool(const PreparedDefinition& def, std::uint8_t dp, bool v) {
    const std::uint8_t b[] = { static_cast<std::uint8_t>(v ? 1 : 0) };
    return run_dp(def, {dp, 0x01, std::span<const std::uint8_t>(b, 1)});
}
Out dp_num(const PreparedDefinition& def, std::uint8_t dp, std::int32_t v) {
    const std::uint32_t u = static_cast<std::uint32_t>(v);
    const std::uint8_t b[] = { std::uint8_t(u >> 24), std::uint8_t(u >> 16), std::uint8_t(u >> 8), std::uint8_t(u) };
    return run_dp(def, {dp, 0x02, std::span<const std::uint8_t>(b, 4)});
}
Out dp_enum(const PreparedDefinition& def, std::uint8_t dp, std::uint8_t v) {
    const std::uint8_t b[] = { v };
    return run_dp(def, {dp, 0x04, std::span<const std::uint8_t>(b, 1)});
}
float float_of(const Out& p, const char* key) {
    const Value* v = p.find(key);
    if (!v) return -1e9f;
    if (v->type == ValueType::Float) return v->f;
    if (v->type == ValueType::Int)   return static_cast<float>(v->i);
    if (v->type == ValueType::Uint)  return static_cast<float>(v->u);
    return -1e9f;
}
bool str_is(const Out& p, const char* key, const char* want) {
    const Value* v = p.find(key);
    return v && v->type == ValueType::StringRef && v->str && std::strcmp(v->str, want) == 0;
}
bool bool_is(const Out& p, const char* key, bool want) {
    const Value* v = p.find(key);
    return v && v->type == ValueType::Bool && v->b == want;
}

// Outbound: encode one key through the definition's to_zigbee list.
struct Encoded { bool ok = false; std::uint16_t cluster = 0; std::vector<std::uint8_t> frame; };
Encoded encode(const PreparedDefinition& def, const char* key, const Value& v) {
    Encoded e{};
    RuntimeContext ctx{};
    std::uint8_t buf[96] = {};
    for (std::size_t i = 0; i < def.to_zigbee_count; ++i) {
        const TzConverter* c = def.to_zigbee[i];
        if (!c || (c->key && std::strcmp(c->key, key) != 0)) continue;   // null key = wildcard
        std::size_t n = 0;
        if (c->fn(key, v, *c, def, ctx, std::span<std::uint8_t>(buf, sizeof(buf)), n) && n) {
            e.ok = true; e.cluster = c->cluster_id;
            e.frame.assign(buf, buf + n);
            return e;
        }
    }
    return e;
}
Value num(double d)      { Value v{}; v.type = ValueType::Float; v.f = static_cast<float>(d); return v; }
Value str(const char* s) { Value v{}; v.type = ValueType::StringRef; v.str = s; return v; }
// ZCL writeAttributes frame [fc (manu lo hi) tsn 0x02 attr lo hi type value…].
bool is_write(const Encoded& e, std::uint16_t cluster, std::uint16_t attr, std::uint8_t type, std::uint32_t v,
              std::uint16_t manu = 0) {
    const std::size_t o = manu ? 2 : 0;
    if (!e.ok || e.cluster != cluster || e.frame.size() < 7 + o || e.frame[2 + o] != 0x02) return false;
    if (manu && (e.frame[1] != (manu & 0xFF) || e.frame[2] != (manu >> 8))) return false;
    std::uint32_t got = 0;
    for (std::size_t i = 6 + o; i < e.frame.size(); ++i) got |= std::uint32_t(e.frame[i]) << (8 * (i - 6 - o));
    return e.frame[3 + o] == (attr & 0xFF) && e.frame[4 + o] == (attr >> 8) && e.frame[5 + o] == type && got == v;
}
// Tuya setData frame [fc tsn cmd][seq:2][dp][type][len:2][value].
bool is_dp(const Encoded& e, std::uint8_t dp, std::uint8_t type, std::uint32_t v) {
    if (!e.ok || e.cluster != 0xEF00 || e.frame.size() < 10) return false;
    std::uint32_t got = 0;
    for (std::size_t i = 9; i < e.frame.size(); ++i) got = (got << 8) | e.frame[i];
    return e.frame[5] == dp && e.frame[6] == type && got == v;
}

// ── ZCL path ────────────────────────────────────────────────────────
DispatchResult dispatch(const PreparedDefinition& def, std::uint16_t cluster_id, std::uint8_t src_ep,
                        std::span<const std::uint8_t> bytes) {
    InboundApsFrame raw{};
    raw.cluster_id   = cluster_id;
    raw.src_endpoint = src_ep;
    raw.dst_endpoint = 1;
    raw.linkquality  = 0xC8;
    raw.data         = bytes;
    DecodedMessage msg{};
    assert(decode_frame(raw, {}, msg));
    return dispatch_from_zigbee(msg, {}, def, raw, test_ctx());
}
// Attribute report with a manufacturer code (frame control 0x1C).
struct Report {
    std::vector<std::uint8_t> v;
    explicit Report(std::uint16_t manu) : v{0x1C, std::uint8_t(manu & 0xFF), std::uint8_t(manu >> 8), 0x01, 0x0A} {}
    Report& u16(std::uint16_t attr, std::uint8_t type, std::uint16_t val) {
        v.insert(v.end(), {std::uint8_t(attr & 0xFF), std::uint8_t(attr >> 8), type,
                           std::uint8_t(val & 0xFF), std::uint8_t(val >> 8)}); return *this; }
    std::span<const std::uint8_t> span() const { return std::span<const std::uint8_t>(v.data(), v.size()); }
};
float r_float(const DispatchResult& r, const char* key) {
    const Value* v = r.merged.find(key);
    if (!v) return -1e9f;
    if (v->type == ValueType::Float) return v->f;
    if (v->type == ValueType::Int)   return static_cast<float>(v->i);
    if (v->type == ValueType::Uint)  return static_cast<float>(v->u);
    return -1e9f;
}

// ── Wave 1: Tuya S ports and wrong-today fixes ──────────────────────

// Owner regression pins: the owner's TS0505B_1 bulb and TS011F plug resolve to
// the same definition as at 8639f99 (model, expose keys, converter lists).
// These pass before AND after wave 1 by design — the one exception to the
// "a check must fail before the change" rule. Baselines recorded at 8639f99.
std::string sig(const PreparedDefinition& d) {
    std::string s = d.model ? d.model : "?";
    s += "|manus " + std::to_string(d.manufacturer_names_count) + "|exposes ";
    for (std::size_t i = 0; i < d.exposes_count; ++i) { s += d.exposes[i].name; s += ','; }
    s += "|fz ";
    for (std::size_t i = 0; i < d.from_zigbee_count; ++i) {
        const FzConverter* c = d.from_zigbee[i];
        if (!c) { s += "null,"; continue; }
        s += c->cluster ? c->cluster : "*";
        s += '/' + std::to_string(c->type_mask) + '/' + std::to_string(c->command_id) + '/' +
             std::to_string(c->attr_id) + ',';
    }
    s += "|tz ";
    for (std::size_t i = 0; i < d.to_zigbee_count; ++i) {
        const TzConverter* c = d.to_zigbee[i];
        if (!c) { s += "null,"; continue; }
        s += c->key ? c->key : "*";
        s += '@' + std::to_string(c->cluster_id) + '/' + std::to_string(c->command_id) + ',';
    }
    s += "|binds " + std::to_string(d.bindings_count) + " reports " + std::to_string(d.reports_count);
    return s;
}
void w1_owner_pins() {
    std::printf("W1 owner pins (TS0505B_1, TS011F)\n");
    const struct { const char* zm; const char* manu; const char* want; } pins[] = {
        {"TS0505B", "_TZ3210_klv2wul0",
         "TS0505B|manus 0|exposes state,brightness,color_temp,color_x,color_y,color_mode,effect,do_not_disturb,"
         "color_power_on_behavior,|fz genOnOff/3/65535/65535,genLevelCtrl/3/65535/65535,genLevelCtrl/3/65535/65535,"
         "lightingColorCtrl/3/65535/65535,lightingColorCtrl/3/65535/65535,|tz state@6/0,brightness@8/4,"
         "color_temp@768/10,*@768/7,effect@3/64,effect@768/1,do_not_disturb@768/250,color_power_on_behavior@768/249,"
         "|binds 3 reports 5"},
        {"TS011F", "_TZ3000_okaz9tjs",
         "TS011F|manus 1|exposes state,power_on_behavior,power,voltage,current,energy,|fz genOnOff/3/65535/65535,"
         "haElectricalMeasurement/3/65535/65535,seMetering/3/65535/65535,genOnOff/3/65535/65535,"
         "|tz state@6/0,power_on_behavior@6/2,|binds 3 reports 0"},
    };
    for (const auto& p : pins) {
        const std::string got = sig(def_for(p.zm, p.manu));
        if (got != p.want) {
            std::printf("  %s/%s\n    got  %s\n    want %s\n", p.zm, p.manu, got.c_str(), p.want);
            check(false, "owner device keeps its 8639f99 definition");
        }
    }
}

// PRE-EXISTING #1 / #2: `_TZE200_ikvncluo` decoded as a tubular-motor cover and
// `_TZE284_xpq2rzhq` matched nothing; upstream lists both in
// TS0601_smart_human_presence_sensor_1 (tuya.ts:17147, 17161).
void w1_presence_sensor_1() {
    std::printf("W1 TS0601_smart_human_presence_sensor_1\n");
    resolves({"TS0601", "_TZE200_ikvncluo", "TS0601_radar_presence"});
    resolves({"TS0601", "_TZE284_xpq2rzhq", "TS0601_radar_presence"});
    const PreparedDefinition& d = def_for("TS0601", "_TZE200_ikvncluo");
    check(bool_is(dp_bool(d, 1, true), "presence", true) && approx(float_of(dp_num(d, 9, 150), "target_distance"), 1.5f),
          "ikvncluo DP1 presence, DP9 target_distance /100");
    check(has_wl(d, "Tuya", "ZY-M100-L") && has_wl(d, "Moes", "ZSS-QY-HP"), "presence sensor white labels");
}

// PRE-EXISTING #3: ZG-204ZK + HOBEIAN fell by substring to ZG-204Z, AY-204ZX
// matched nothing, and the TS0601 fingerprint missed its own def.
void w1_zg_204zk() {
    std::printf("W1 ZG-204ZK\n");
    resolves({"ZG-204ZK", "HOBEIAN", "ZG-204ZK"});
    resolves({"AY-204ZX", "AOYAN", "ZG-204ZK"});
    resolves({"TS0601", "_TZE200_ka8l86iu", "ZG-204ZK"});
    resolves({"TS0601", "_TZE200_zbfmvj13", "ZG-204ZK"});
    const PreparedDefinition& d = def_for("ZG-204ZK", "HOBEIAN");
    check(approx(float_of(dp_num(d, 4, 250), "detection_distance"), 2.5f) &&
          float_of(dp_num(d, 123, 7), "motion_detection_sensitivity") == 7.0f, "ZG-204ZK DP4 /100, DP123");
    check(has_wl(def_for("AY-204ZX", "AOYAN"), "AOYAN", "AY-204ZX"), "AOYAN AY-204ZX white label");
}

// 65 + PRE-EXISTING #6: SBDV-00202's threshold exposes carried keys no
// converter fills or writes; z2m 26.139 bounds temperature_threshold 10..100.
void w1_sbdv_00202() {
    std::printf("W1 Sber SBDV-00202\n");
    const PreparedDefinition& d = def_for("SBDV-00202", "SDevices");
    const Expose* t = find_expose(d, "temperature_threshold");
    check(t && t->access == Access::StateSet && t->value_min == 10 && t->value_max == 100,
          "temperature_threshold 10..100");
    Report r(0x121B); r.u16(0x3014, 0x29, 60);
    check(r_float(dispatch(d, 0xFCCF, 1, r.span()), "temperature_threshold") == 60.0f, "0x3014 -> temperature_threshold");
    check(is_write(encode(d, "temperature_threshold", num(70)), 0xFCCF, 0x3014, 0x29, 70, 0x121B),
          "temperature_threshold write -> 0x3014 int16");
    const struct { const char* key; std::uint16_t attr; std::int32_t lo, hi; std::uint32_t v; } thr[] = {
        {"upper_voltage_threshold", 0x3011, 230000, 260000, 240000},
        {"lower_voltage_threshold", 0x3012, 100000, 230000, 180000},
        {"upper_current_threshold", 0x3013, 100, 16000, 10000},
    };
    for (const auto& x : thr) {
        const Expose* e = find_expose(d, x.key);
        if (!(e && e->value_min == x.lo && e->value_max == x.hi &&
              is_write(encode(d, x.key, num(x.v)), 0xFCCF, x.attr, 0x23, x.v, 0x121B))) {
            std::printf("  %s\n", x.key); check(false, "threshold expose matches its write");
        }
    }
    for (const char* old : {"v_threshold_hi", "v_threshold_lo", "i_threshold_hi", "t_threshold_hi"})
        if (has_expose(d, old)) { std::printf("  %s\n", old); check(false, "dead threshold key gone"); }
}

// PRE-EXISTING #13: ZMP1 exposed `state` but had no DP1 row (zemismart.ts:1233).
void w1_zmp1() {
    std::printf("W1 Zemismart ZMP1\n");
    const PreparedDefinition& d = def_for("TS0601", "_TZE284_6hrnp30w");
    check(str_is(dp_enum(d, 1, 2), "state", "CLOSE") && str_is(dp_enum(d, 1, 1), "state", "STOP"), "DP1 -> state");
    check(is_dp(encode(d, "state", str("OPEN")), 1, 0x04, 0) && is_dp(encode(d, "state", str("CLOSE")), 1, 0x04, 2),
          "state write -> DP1 enum");
    const Expose* s = find_expose(d, "state");
    check(s && s->type == ExposeType::Enum && has_option(s, "STOP"), "state is an OPEN/CLOSE/STOP enum");
}

// 9: TGM50-ZB `_TZE28C1000000_cvub6xbb` (z2m#33732); the cvub6xbb copies read
// DP19 /1, z2m divides by 10.
void w1_tgm50() {
    std::printf("W1 TGM50-ZB\n");
    for (const char* manu : {"_TZE204_cvub6xbb", "_TZE284_cvub6xbb", "_TZE28C1000000_cvub6xbb"}) {
        const PreparedDefinition& d = def_for("TS0601", manu);
        if (!approx(float_of(dp_num(d, 19, -15), "local_temperature_calibration"), -1.5f) ||
            ::zhc::tuya::time_start(d, manu, "TS0601") != 1) {
            std::printf("  %s\n", manu); check(false, "TGM50 DP19 /10 and timeStart 1970");
        }
    }
}

// 106 / 120: ZT08 temperatures are signed 16-bit with a junk upper word
// (0x0000FFF6 = -1.0 °C, 0xFFFF0000 = -0.0 °C).
void w1_zt08() {
    std::printf("W1 ZT08\n");
    for (const char* manu : {"_TZE284_hodyryli", "_TZE2841000000_hodyryli"}) {
        const PreparedDefinition& d = def_for("TS0601", manu);
        check(approx(float_of(dp_num(d, 1, 0xFFF6), "temperature"), -1.0f) &&
              approx(float_of(dp_num(d, 1, static_cast<std::int32_t>(0xFFFF0000u)), "temperature"), 0.0f) &&
              approx(float_of(dp_num(d, 1, 215), "temperature"), 21.5f), "DP1 temperature signed 16-bit /10");
        check(approx(float_of(dp_num(d, 38, 0xFF9C), "external_temperature"), -10.0f) &&
              approx(float_of(dp_num(d, 38, 55), "external_temperature"), 5.5f),
              "DP38 external_temperature signed 16-bit /10");
    }
}

// 10, 55, 56, 94, 101a, PRE-EXISTING #17: fingerprints that matched nothing
// (or the wrong def).
void w1_detections() {
    std::printf("W1 detections\n");
    for (const char* manu : {"_TZE204_fjms2pi9", "_TZE284_fjms2pi9", "_TZE28C1000000_fjms2pi9"})
        resolves({"TS0601", manu, "ZDMS16-2"});
    check(has_wl(def_for("TS0601", "_TZE204_o9gyszw2"), "Nova Digital", "MS-DM-ZB-2"), "Nova Digital MS-DM-ZB-2 white label");
    resolves({"TS0601", "_TZE284_q9xty0ad", "TS0601__TZE204_q9xty0ad"});
    resolves({"TS0601", "_TZE2841000000_s4ihi63r", "E6"});
    check(::zhc::tuya::time_start(def_for("TS0601", "_TZE2841000000_s4ihi63r"), "_TZE2841000000_s4ihi63r", "TS0601") == 1,
          "Nous E6 s4ihi63r timeStart 1970");
    resolves({"TS0601", "_TZE284_73llxjvf", "TS0601__TZE284_a14rjslz"});   // Ourtop ATMS10013Z3
    resolves({"TS0301", "_TZE210_yqwse3h5", "TS0301__TZE210_inpjmc0h"});   // TS0301_dual_rail
    resolves({"YKV24SAED", "Yooksmart", "TS0301__TZE210_inpjmc0h"});
    check(has_wl(def_for("TS0301", "_TZE210_inpjmc0h"), "Yooksmart", "YKV24SAED"), "Yooksmart YKV24SAED white label");
    resolves({"TS0601", "_TZE284_sdvbnmj5", "TS0601__TZE284_zm8zpwas"});   // Novato ZPV-01
}

// 72 (S part): HYSYIOT rebrands of HOBEIAN models (#13953).
void w1_hysyiot() {
    std::printf("W1 HYSYIOT rebrands\n");
    const struct { const char* zm; const char* model; } hs[] = {
        {"HS-IR01", "ZG-IR01"}, {"HS106Z", "TS0222"}, {"HS101ZD", "ZG-101ZD"},
        {"HS101Z_D_1", "ZG-101ZD"}, {"HS205ZL", "ZG-205ZL"},
    };
    for (const auto& h : hs) {
        resolves({h.zm, "HYSYIOT", h.model});
        if (!has_wl(def_for(h.zm, "HYSYIOT"), "HYSYIOT", h.zm)) { std::printf("  %s\n", h.zm); check(false, "HYSYIOT white label"); }
    }
}

// 39, 13, 42: published labels (CHANGELOG ### Changed).
void w1_labels() {
    std::printf("W1 labels\n");
    {   // 39: SZLR08T relay_mode was inverted (z2m#33765).
        const PreparedDefinition& d = def_for("TS0601", "_TZE204_b8vxct9l");
        check(str_is(dp_enum(d, 106, 0), "relay_mode", "manual") && str_is(dp_enum(d, 106, 1), "relay_mode", "auto") &&
              is_dp(encode(d, "relay_mode", str("auto")), 106, 0x04, 1), "SZLR08T relay_mode 0 manual / 1 auto");
    }
    for (const char* manu : {"_TZE284_3ctwoaip", "_TZE204_wwaeqnrf"}) {   // 13: ZMS-206EU-2, ZMS-206US-4
        const PreparedDefinition& d = def_for("TS0601", manu);
        if (!(str_is(dp_enum(d, 103, 7), "switch_color_on", "warm_white") &&
              str_is(dp_enum(d, 104, 8), "switch_color_off", "warm_yellow") &&
              str_is(dp_enum(d, 19, 7), "delay_off_schedule", "warm_white") &&
              is_dp(encode(d, "switch_color_on", str("warm_yellow")), 103, 0x04, 8) &&
              has_option(find_expose(d, "switch_color_on"), "warm_white") &&
              !has_option(find_expose(d, "switch_color_on"), "warmwhite"))) {
            std::printf("  %s\n", manu); check(false, "ZMS-206 colours warm_white / warm_yellow");
        }
    }
    {   // 42: TO-Q-SYS-JZT lcd_rotation FWD / REV.
        const PreparedDefinition& d = def_for("TS0601", "_TZE284_6ocnqlhn");
        const Expose* e = find_expose(d, "lcd_rotation");
        check(str_is(dp_enum(d, 143, 1), "lcd_rotation", "REV") && is_dp(encode(d, "lcd_rotation", str("REV")), 143, 0x04, 1) &&
              has_option(e, "REV") && !has_option(e, "RWD"), "TO-Q-SYS-JZT lcd_rotation REV");
    }
    {   // 42: PRO-900Z factory_reset is DP28 `lookup({factory_reset: true})`.
        const PreparedDefinition& d = def_for("TS0601", "_TZE204_tagezcph");
        check(has_option(find_expose(d, "factory_reset"), "factory_reset") &&
              is_dp(encode(d, "factory_reset", str("factory_reset")), 28, 0x01, 1), "PRO-900Z factory_reset -> DP28 true");
    }
    for (const char* manu : {"_TZ321C_fkzihax8", "_TZ321C_4slreunp"}) {   // 42: MTD085-ZB scene_preset
        const PreparedDefinition& d = def_for("TS0225", manu);
        const Expose* e = find_expose(d, "scene_preset");
        if (!(str_is(dp_enum(d, 111, 7), "scene_preset", "factory_default") &&
              is_dp(encode(d, "scene_preset", str("factory_default")), 111, 0x04, 7) &&
              has_option(e, "factory_default") && !has_option(e, "Factory default"))) {
            std::printf("  %s\n", manu); check(false, "MTD085-ZB scene_preset factory_default");
        }
    }
}

// 89, 90, 103, 104, 98: datapoint and configuration fixes.
void w1_dp_fixes() {
    std::printf("W1 DP fixes\n");
    for (const char* manu : {"_TZE200_wjk6rurm", "_TZE204_wjk6rurm", "_TZE284_wjk6rurm"}) {   // 89: SPM02V1-GT
        const Expose* e = find_expose(def_for("TS0601", manu), "update_frequency");
        if (!(e && e->value_min == 5 && e->value_max == 3600)) { std::printf("  %s\n", manu); check(false, "update_frequency 5..3600 s"); }
    }
    {   // 90: ZM16B click_control DP20.
        const PreparedDefinition& d = def_for("TS0601", "_TZE284_3mzb0sdz");
        const Expose* c = find_expose(d, "click_control");
        check(str_is(dp_enum(d, 20, 1), "click_control", "down") && is_dp(encode(d, "click_control", str("up")), 20, 0x04, 0) &&
              c && c->type == ExposeType::Enum && c->access == Access::StateSet && has_option(c, "down"),
              "ZM16B click_control DP20 up / down");
    }
    {   // 103: gnpflcoq sensitivity DP9 enum, fading_time DP12 10..180 s, both settable.
        const PreparedDefinition& d = def_for("TS0601", "_TZE284_gnpflcoq");
        check(str_is(dp_enum(d, 9, 2), "sensitivity", "high") && !dp_num(d, 2, 5).find("sensitivity"), "DP9 -> sensitivity, not DP2");
        check(float_of(dp_num(d, 12, 30), "fading_time") == 30.0f && !dp_num(d, 102, 30).find("fading_time"),
              "DP12 -> fading_time, not DP102");
        check(is_dp(encode(d, "sensitivity", str("middle")), 9, 0x04, 1) && is_dp(encode(d, "fading_time", num(60)), 12, 0x02, 60),
              "sensitivity / fading_time writes");
        const Expose* s = find_expose(d, "sensitivity");
        const Expose* f = find_expose(d, "fading_time");
        check(s && s->type == ExposeType::Enum && s->access == Access::StateSet && has_option(s, "middle") &&
              f && f->access == Access::StateSet && f->value_min == 10 && f->value_max == 180,
              "sensitivity enum, fading_time 10..180 s, both settable");
    }
    {   // 104: TS110E_1gang_1 neither binds nor reports (m.light configureReporting: false).
        const bool generic_reports = def_for("TS110E", "_TZ3210_unlisted").reports_count > 0;
        for (const char* manu : {"_TZ3210_zxbtub8r", "_TZ3210_cyuyd5az"}) {
            const PreparedDefinition& d = def_for("TS110E", manu);
            if (!(generic_reports && d.bindings_count == 0 && d.reports_count == 0 && has_expose(d, "brightness") &&
                  encode(d, "brightness", num(100)).ok)) {
                std::printf("  %s\n", manu); check(false, "TS110E_1gang_1 no bind / reporting, generic TS110E keeps them");
            }
        }
    }
    // 98: MiBoxer E3-ZR `_TZB210_wy1pyu1q` joins TS0505B_1's moveToLevelWithOnOffDisable list.
    check(&def_for("TS0505B", "_TZB210_wy1pyu1q") == &def_for("TS0505B", "_TZB210_uoiqhjqe"),
          "_TZB210_wy1pyu1q on the moveToLevel TS0505B def");
}

}  // namespace

int main() {
    std::printf("== z2m parity window v26.133.0 -> v26.139.0 ==\n");
    // Wave 1 (Tuya S)
    w1_owner_pins();
    w1_presence_sensor_1();
    w1_zg_204zk();
    w1_sbdv_00202();
    w1_zmp1();
    w1_tgm50();
    w1_zt08();
    w1_detections();
    w1_hysyiot();
    w1_labels();
    w1_dp_fixes();
    if (g_failures) { std::printf("FAILED: %d check(s)\n", g_failures); return 1; }
    std::printf("all parity-26139 checks passed\n");
    return 0;
}
