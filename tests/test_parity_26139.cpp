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
#include "zhc/cluster_names.hpp"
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
#include "zhc/runtime/store.hpp"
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
// Attribute report, plain (frame control 0x18) or with a manufacturer code (0x1C).
struct Report {
    std::vector<std::uint8_t> v;
    Report() : v{0x18, 0x01, 0x0A} {}
    explicit Report(std::uint16_t manu) : v{0x1C, std::uint8_t(manu & 0xFF), std::uint8_t(manu >> 8), 0x01, 0x0A} {}
    Report& u8(std::uint16_t attr, std::uint8_t type, std::uint8_t val) {
        v.insert(v.end(), {std::uint8_t(attr & 0xFF), std::uint8_t(attr >> 8), type, val}); return *this; }
    Report& u16(std::uint16_t attr, std::uint8_t type, std::uint16_t val) {
        v.insert(v.end(), {std::uint8_t(attr & 0xFF), std::uint8_t(attr >> 8), type,
                           std::uint8_t(val & 0xFF), std::uint8_t(val >> 8)}); return *this; }
    // Any width: the value bytes little-endian (u24, u48, single float).
    Report& raw(std::uint16_t attr, std::uint8_t type, std::initializer_list<std::uint8_t> val) {
        v.insert(v.end(), {std::uint8_t(attr & 0xFF), std::uint8_t(attr >> 8), type});
        v.insert(v.end(), val); return *this; }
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

// ── Wave 2: ZCL vendors and generic libs ────────────────────────────

bool r_str(const DispatchResult& r, const char* key, const char* want) {
    const Value* v = r.merged.find(key);
    return v && v->type == ValueType::StringRef && v->str && std::strcmp(v->str, want) == 0;
}
bool r_bool(const DispatchResult& r, const char* key, bool want) {
    const Value* v = r.merged.find(key);
    return v && v->type == ValueType::Bool && v->b == want;
}
Value flag(bool b) { Value v{}; v.type = ValueType::Bool; v.b = b; return v; }
// First published key that starts with `prefix` (endpoint-suffixed keys such as `state_1`).
const Value* find_prefix(const DispatchResult& r, const char* prefix) {
    for (std::uint8_t i = 0; i < r.merged.count; ++i)
        if (std::strncmp(r.merged.items[i].key, prefix, std::strlen(prefix)) == 0) return &r.merged.items[i].value;
    return nullptr;
}
bool has_bind(const PreparedDefinition& d, std::uint8_t ep, std::uint16_t cluster) {
    for (std::size_t i = 0; i < d.bindings_count; ++i)
        if (d.bindings[i].endpoint == ep && d.bindings[i].cluster_id == cluster) return true;
    return false;
}
const ReportingSpec* find_report(const PreparedDefinition& d, std::uint8_t ep, std::uint16_t cluster,
                                 std::uint16_t attr) {
    for (std::size_t i = 0; i < d.reports_count; ++i)
        if (d.reports[i].endpoint == ep && d.reports[i].cluster_id == cluster && d.reports[i].attr_id == attr)
            return &d.reports[i];
    return nullptr;
}
bool has_report(const PreparedDefinition& d, std::uint8_t ep, std::uint16_t cluster, std::uint16_t attr) {
    return find_report(d, ep, cluster, attr) != nullptr;
}
bool is_enum(const PreparedDefinition& d, const char* name, std::size_t count) {
    const Expose* e = find_expose(d, name);
    return e && e->type == ExposeType::Enum && e->enum_count == count;
}

// Prerequisite for R028 / R053. dispatch.cpp cluster_match() passes every converter when the
// frame's cluster has no name, so an unlabelled custom cluster reached kFzOnOff (attr 0 →
// `state`) and kFzMetering (attr 0 → `energy`). Both clusters are labelled now, keyed on the
// manufacturer code, so only the converter written for them decodes them.
void w2_cluster_labels() {
    std::printf("W2 cluster labels 0xFCA0 / 0xFF03\n");
    for (const char* zm : {"RBSH-MMR-ZB-EU", "RBSH-SP-ZB-EU", "RBSH-SP2-ZB-EU"}) {
        Report m(0x1209); m.u8(0x0000, 0x30, 1);   // boschEnergyDevice deviceMode (ENUM8)
        const DispatchResult r = dispatch(def_for(zm, "BOSCH"), 0xFCA0, 1, m.span());
        if (find_prefix(r, "state") || find_prefix(r, "energy")) {
            std::printf("  %s\n", zm); check(false, "0xFCA0 attr 0 (mfg 0x1209) no longer reaches kFzOnOff / kFzMetering");
        }
    }
    Report m(0x1407); m.u8(0x0000, 0x20, 1);   // 3rDualPlugSpecialcluster attr 0 (resetTotalEnergy on the dual plug)
    const DispatchResult sp = dispatch(def_for("3RSP02064Z", "Third Reality, Inc"), 0xFF03, 1, m.span());
    check(!find_prefix(sp, "state") && !find_prefix(sp, "energy"),
          "3RSP02064Z: 0xFF03 attr 0 (mfg 0x1407) no longer reaches kFzOnOff / kFzMetering");
    // The dual plug publishes per endpoint (`_1`); its own converter must still see the frame.
    const DispatchResult dp = dispatch(def_for("3RDP01072Z", "Third Reality, Inc"), 0xFF03, 1, m.span());
    const Value* rv = find_prefix(dp, "reset_total_energy");
    check(rv && rv->type == ValueType::StringRef && rv->str && std::strcmp(rv->str, "Reset") == 0 &&
              !find_prefix(dp, "state") && !find_prefix(dp, "energy"),
          "3RDP01072Z: 0xFF03 attr 0 decodes only as reset_total_energy");
}

// P:danfoss/014G2461 + R115: the 0x404a..0x404e ids were off by one, so the writes hit the
// wrong attribute. Every model on the shared def (Danfoss, Hive, Popp) is checked.
void w2_danfoss() {
    std::printf("W2 Danfoss / Hive / Popp eTRV\n");
    const PreparedDefinition& d = def_for("eTRV0100", "Danfoss");
    for (const char* zm : {"eTRV0100", "eTRV0101", "eTRV0103", "TRV001", "TRV003", "eT093WRO", "eT093WRG"}) {
        const PreparedDefinition& t = def_for(zm, "Danfoss");
        const bool ok =
            &t == &d &&
            is_write(encode(t, "regulation_setpoint_offset", num(-2.5)), 0x0201, 0x404B, 0x28, 0xE7, 0x1246) &&
            is_write(encode(t, "adaptation_run_control", str("initiate_adaptation")), 0x0201, 0x404C, 0x30, 1, 0x1246) &&
            is_write(encode(t, "adaptation_run_settings", flag(true)), 0x0201, 0x404E, 0x18, 1, 0x1246);
        if (!ok) {
            std::printf("  %s\n", zm);
            check(false, "writes: regulation_setpoint_offset 0x404b INT8 x10, adaptation_run_control 0x404c ENUM8, "
                         "adaptation_run_settings 0x404e BITMAP8, mfg 0x1246");
        }
    }
    check(!encode(d, "regulation_setpoint_offset", num(3)).ok, "regulation_setpoint_offset refuses 3 (z2m -2.5..2.5)");
    check(!encode(d, "adaption_run_control", num(1)).ok, "old adaption_run_control key gone (it wrote 0x404e)");
    Report st(0x1246); st.u8(0x404D, 0x18, 4);
    check(r_str(dispatch(d, 0x0201, 1, st.span()), "adaptation_run_status", "lost"),
          "0x404d 4 -> adaptation_run_status lost (R115: lost 3 -> 4)");
    Report st5(0x1246); st5.u8(0x404D, 0x18, 5);
    check(r_str(dispatch(d, 0x0201, 1, st5.span()), "adaptation_run_status", "lost_in_progress"),
          "0x404d 5 -> lost_in_progress (R115)");
    Report le(0x1246); le.u16(0x404A, 0x29, 0xFFF6);
    check(approx(r_float(dispatch(d, 0x0201, 1, le.span()), "load_estimate"), -10.0f), "0x404a INT16 -> load_estimate");
    Report off(0x1246); off.u8(0x404B, 0x28, 0xF1);
    check(approx(r_float(dispatch(d, 0x0201, 1, off.span()), "regulation_setpoint_offset"), -1.5f),
          "0x404b -15 -> regulation_setpoint_offset -1.5");
    Report ctl(0x1246); ctl.u8(0x404C, 0x30, 2);
    check(r_str(dispatch(d, 0x0201, 1, ctl.span()), "adaptation_run_control", "cancel_adaptation"),
          "0x404c 2 -> adaptation_run_control cancel_adaptation");
    Report set(0x1246); set.u8(0x404E, 0x18, 1);
    check(r_bool(dispatch(d, 0x0201, 1, set.span()), "adaptation_run_settings", true), "0x404e 1 -> adaptation_run_settings");
    const Expose* off_e = find_expose(d, "regulation_setpoint_offset");
    check(is_enum(d, "adaptation_run_status", 5) && is_enum(d, "adaptation_run_control", 3) &&
              find_expose(d, "adaptation_run_settings") &&
              find_expose(d, "adaptation_run_settings")->type == ExposeType::Binary &&
              off_e && off_e->unit && std::strcmp(off_e->unit, "\xC2\xB0""C") == 0 && !has_expose(d, "adaption_run_status"),
          "Danfoss exposes: adaptation_run_* enums / binary, offset in °C");
}

// R100a-d + P:nodon: valve position is 0..250 (x2.5), manufacturer code NXP 0x1037.
void w2_nodon() {
    std::printf("W2 NodOn TRV-4-1-00\n");
    const PreparedDefinition& d = def_for("TRV-4-1-00", "NodOn");
    check(is_write(encode(d, "valve_position", num(40)), 0x0201, 0x4001, 0x20, 100, 0x1037),
          "valve_position 40 % -> 0x4001 raw 100, mfg 0x1037");
    check(is_write(encode(d, "valve_position", num(100)), 0x0201, 0x4001, 0x20, 250, 0x1037), "valve_position 100 % -> raw 250");
    check(is_write(encode(d, "trv_mode", str("manual")), 0x0201, 0x4000, 0x30, 2, 0x1037), "trv_mode mfg 0x1037");
    Report vp(0x1037); vp.u8(0x4001, 0x20, 250);
    check(approx(r_float(dispatch(d, 0x0201, 1, vp.span()), "valve_position"), 100.0f), "raw 250 -> valve_position 100 %");
    Report vp2(0x1037); vp2.u8(0x4001, 0x20, 75);
    check(approx(r_float(dispatch(d, 0x0201, 1, vp2.span()), "valve_position"), 30.0f), "raw 75 -> valve_position 30 %");
    Report pi; pi.u8(0x0008, 0x20, 42);
    check(approx(r_float(dispatch(d, 0x0201, 1, pi.span()), "pi_heating_demand"), 42.0f), "0x0008 42 -> pi_heating_demand 42 (raw)");
    Report e1(0x1037); e1.u8(0x4002, 0x20, 0x30);
    Report e2(0x1037); e2.u8(0x4002, 0x20, 0x09);
    Report e3(0x1037); e3.u8(0x4002, 0x20, 0x00);
    check(r_str(dispatch(d, 0x0201, 1, e1.span()), "error_status", "valve_blocked") &&
              r_str(dispatch(d, 0x0201, 1, e2.span()), "error_status", "adaptation_failed") &&
              r_str(dispatch(d, 0x0201, 1, e3.span()), "error_status", "ok"),
          "0x4002 error_status: most severe bit wins, 0 -> ok");
    Report h1(0x1037); h1.raw(0x4008, 0x22, {0x82, 0x00, 0x00});
    Report h0(0x1037); h0.raw(0x4008, 0x22, {0x00, 0x00, 0x00});
    const DispatchResult r1 = dispatch(d, 0x0201, 1, h1.span());
    const DispatchResult r0 = dispatch(d, 0x0201, 1, h0.span());
    check(r_str(r1, "child_lock", "LOCK") && r_str(r1, "mirror_display", "ON") && r_str(r0, "child_lock", "UNLOCK") &&
              r_str(r0, "mirror_display", "OFF"),
          "0x4008 hostFlags: 0x80 -> child_lock, 0x02 -> mirror_display");
    const ReportingSpec* hf = find_report(d, 1, 0x0201, 0x4008);
    check(hf && hf->attr_type == 0x22 && hf->manufacturer_code == 0x1037 && has_report(d, 1, 0x0201, 0x0008) &&
              has_report(d, 1, 0x0201, 0x0000) && has_report(d, 1, 0x0001, 0x0021),
          "NodOn configure reports (temperature, demand, hostFlags, battery)");
    check(has_expose(d, "pi_heating_demand") && is_enum(d, "error_status", 5) && has_expose(d, "child_lock") &&
              has_expose(d, "mirror_display"),
          "NodOn exposes pi_heating_demand, error_status, child_lock, mirror_display");
}

// R116: SPZB0001 / CoZB_dha pIHeatingDemand 0..255 -> 0..100 %; COZB0001 stays raw.
void w2_eurotronic() {
    std::printf("W2 Eurotronic\n");
    Report full; full.u8(0x0008, 0x20, 255);
    Report half; half.u8(0x0008, 0x20, 128);
    for (const char* zm : {"SPZB0001", "CoZB_dha"}) {
        const PreparedDefinition& d = def_for(zm, "Eurotronic");
        if (!(approx(r_float(dispatch(d, 0x0201, 1, full.span()), "pi_heating_demand"), 100.0f) &&
              approx(r_float(dispatch(d, 0x0201, 1, half.span()), "pi_heating_demand"), 50.0f))) {
            std::printf("  %s\n", zm); check(false, "pIHeatingDemand 255 -> 100 %, 128 -> 50 %");
        }
    }
    check(approx(r_float(dispatch(def_for("COZB0001", "Eurotronic"), 0x0201, 1, half.span()), "pi_heating_demand"), 128.0f) &&
              approx(r_float(dispatch(def_for("SPZB0001", "Eurotronic"), 0x0201, 1, full.span()), "pi_heating_demand"), 100.0f),
          "COZB0001 keeps raw demand while SPZB0001 maps it");
}

// R064 / R004 / R016: Plugwise Emma 170-01.
void w2_plugwise() {
    std::printf("W2 Plugwise 170-01\n");
    const PreparedDefinition& d = def_for("170-01", "Plugwise");
    Report o; o.u16(0x0001, 0x29, 25100);   // -5.00 °C as the device sends it (+256 °C)
    check(approx(r_float(dispatch(d, 0x0201, 1, o.span()), "outdoor_temperature"), -5.0f), "outdoor 25100 -> -5.0 °C");
    Report w(0x1172); w.u8(0x0048, 0x30, 0x10);
    check(r_str(dispatch(d, 0x0201, 1, w.span()), "weather_icon", "shower_rain"), "0x0048 0x10 -> shower_rain");
    Report p(0x1172); p.u8(0x0051, 0x30, 4);
    check(r_str(dispatch(d, 0x0201, 1, p.span()), "preset", "no_frost"), "0x0051 4 -> preset no_frost");
    Report s(0x1172); s.u16(0x0060, 0x29, 800);
    check(approx(r_float(dispatch(d, 0x0201, 1, s.span()), "no_frost_heating_setpoint"), 8.0f), "0x0060 -> no_frost_heating_setpoint");
    Report ov(0x1172); ov.u16(0x0050, 0x29, 0xFDDA);
    check(approx(r_float(dispatch(d, 0x0201, 1, ov.span()), "override_outdoor_temperature"), -5.5f),
          "0x0050 -> override_outdoor_temperature");
    check(is_write(encode(d, "override_outdoor_temperature", num(-5.5)), 0x0201, 0x0050, 0x29, 0xFDDA, 0x1172) &&
              is_write(encode(d, "weather_icon", str("snow")), 0x0201, 0x0048, 0x30, 0x11, 0x1172) &&
              is_write(encode(d, "preset", str("vacation")), 0x0201, 0x0051, 0x30, 3, 0x1172) &&
              is_write(encode(d, "away_cooling_setpoint", num(24.5)), 0x0201, 0x0057, 0x29, 2450, 0x1172) &&
              !encode(d, "home_heating_setpoint", num(31)).ok,
          "Plugwise home-screen / preset writes, mfg 0x1172");
    int setpoints = 0;
    for (const char* k : {"home_heating_setpoint", "home_cooling_setpoint", "asleep_heating_setpoint",
                          "asleep_cooling_setpoint", "away_heating_setpoint", "away_cooling_setpoint",
                          "vacation_heating_setpoint", "vacation_cooling_setpoint", "no_frost_heating_setpoint",
                          "no_frost_cooling_setpoint"})
        setpoints += has_expose(d, k) ? 1 : 0;
    check(setpoints == 10 && is_enum(d, "preset", 5) && is_enum(d, "weather_icon", 12) &&
              has_expose(d, "override_outdoor_temperature"),
          "Plugwise exposes preset, weather_icon, override and ten preset setpoints");
}

// R015 / R063 / 4512735 / 4512765: Namron.
void w2_namron() {
    std::printf("W2 Namron\n");
    const PreparedDefinition& d = def_for("4512788", "Namron AS");
    Report p; p.u16(0x050B, 0x29, 1234);
    Report v; v.u16(0x0505, 0x21, 2301);
    Report c; c.u16(0x0508, 0x21, 150);
    Report e; e.raw(0x0000, 0x25, {0x39, 0x30, 0x00, 0x00, 0x00, 0x00});
    check(approx(r_float(dispatch(d, 0x0B04, 1, p.span()), "power"), 123.4f) &&
              approx(r_float(dispatch(d, 0x0B04, 1, v.span()), "voltage"), 230.1f) &&
              approx(r_float(dispatch(d, 0x0B04, 1, c.span()), "current"), 1.5f) &&
              approx(r_float(dispatch(d, 0x0702, 1, e.span()), "energy"), 123.45f),
          "4512788 power /10, voltage /10, current /100, energy /100");
    Report ds; ds.u8(0x0014, 0x20, 7);
    Report dm; dm.u8(0xB000, 0x30, 1);
    check(approx(r_float(dispatch(d, 0x0008, 1, ds.span()), "dimming_speed"), 7.0f) &&
              r_str(dispatch(d, 0x0008, 1, dm.span()), "dimmer_mode", "leading_edge") &&
              is_write(encode(d, "dimming_speed", num(5)), 0x0008, 0x0014, 0x20, 5) &&
              is_write(encode(d, "dimmer_mode", str("trailing_edge")), 0x0008, 0xB000, 0x30, 0),
          "4512788 dimming_speed / dimmer_mode");
    check(has_bind(d, 1, 0x0B04) && has_report(d, 1, 0x0B04, 0x050B) && has_report(d, 1, 0x0702, 0x0000) &&
              has_report(d, 1, 0x0006, 0x0000) && has_report(d, 1, 0x0008, 0x0000) && has_expose(d, "voltage") &&
              has_expose(d, "current"),
          "4512788 binds / reports electricity + light");
    const ReportingSpec* t = find_report(def_for("4566702", "Namron AS"), 1, 0x0702, 0x0000);
    check(t && t->attr_type == 0x25 && t->max_interval == 300 && (t->flags & kReportFlagOptional),
          "4566702 reports currentSummDelivered (optional, as upstream's try/catch)");
    const PreparedDefinition& m = def_for("4512735", "Namron AS");
    Report on; on.u8(0x0000, 0x10, 1);
    check(r_bool(dispatch(m, 0x0006, 4, on.span()), "state_l4", true) && has_bind(m, 5, 0x0006) &&
              has_report(m, 5, 0x0006, 0x0000) && m.power_source_override == 0x01,
          "4512735 five outlets l1..l5, mains");
    const PreparedDefinition& h = def_for("4512765", "Namron AS");
    Report th; th.u16(0x0000, 0x29, 2150);
    Report hu; hu.u16(0x0000, 0x21, 5530);
    check(approx(r_float(dispatch(h, 0x0402, 1, th.span()), "temperature"), 21.5f) &&
              approx(r_float(dispatch(h, 0x0405, 1, hu.span()), "humidity"), 55.3f) && has_bind(h, 1, 0x0402) &&
              has_report(h, 1, 0x0405, 0x0000) && has_expose(h, "temperature") && has_expose(h, "humidity"),
          "4512765 temperature + humidity");
}

// R005 / R066 / R086 / R096: SONOFF.
void w2_sonoff() {
    std::printf("W2 SONOFF\n");
    const PreparedDefinition& d = def_for("MINI-ZB2GS-L", "SONOFF");
    Report dc; dc.u8(0x0028, 0x20, 2);
    Report s; s.u8(0x0000, 0x10, 1);
    check(r_str(dispatch(d, 0xFC11, 1, dc.span()), "action_l1", "double_click") &&
              r_bool(dispatch(d, 0x0006, 2, s.span()), "state_l2", true) && is_enum(d, "action", 5) &&
              has_bind(d, 2, 0xFC11) && has_report(d, 2, 0x0006, 0x0000),
          "MINI-ZB2GS-L: l1/l2 relays + external switch actions (as MINI-ZB2GS)");
    check(def_for("ZBCurtain", "SONOFF").power_source_override == 0x03, "ZBCurtain power source Battery");
    const PreparedDefinition& t = def_for("TRVZB", "SONOFF");
    Report so; so.u8(0x0021, 0x20, 0);
    check(r_str(dispatch(t, 0xFC11, 1, so.span()), "screen_orientation", "flipped") &&
              is_write(encode(t, "screen_orientation", str("standard")), 0xFC11, 0x0021, 0x20, 2) &&
              is_enum(t, "screen_orientation", 2),
          "TRVZB screen_orientation (0xFC11 0x0021: standard 2, flipped 0)");
    resolves({"SNZT-02B", "SONOFF", "SNZB-02B"});
    const PreparedDefinition& b = def_for("SNZB-02B", "SONOFF");
    Report th; th.u16(0x0000, 0x29, 2150);
    check(has_wl(b, "SONOFF", "SNZT-02B") && approx(r_float(dispatch(b, 0x0402, 1, th.span()), "temperature"), 21.5f) &&
              has_expose(b, "humidity") && has_bind(b, 1, 0x0405) && has_report(b, 1, 0x0402, 0x0000),
          "SNZB-02B / SNZT-02B temperature + humidity");
}

// R060 / S2-E / R095 / R018: detections.
void w2_detections() {
    std::printf("W2 detections\n");
    resolves({"S1-E", "HEIMAN", "S1-E"});
    resolves({"S1-TL", "HEIMAN", "S1-E"});
    resolves({"S2-E Edge", "HEIMAN", "S2-E"});
    resolves({"HK-LN-SOCKET-EU", "Sunricher", "SR-ZG9023A-EU"});
    for (const char* id : {"100050312600", "100050312700", "100050312800", "100050312900", "100050313000", "100050313100"}) {
        resolves({id, "Atlantic Group", "100052992400"});
        if (!has_wl(def_for(id, "Atlantic Group"), "Atlantic", id)) { std::printf("  %s\n", id); check(false, "Atlantic white label"); }
    }
    for (const char* id : {"100051841900", "100051842100", "100051842200"}) {
        resolves({id, "Atlantic Group", "100052994200"});
        if (!has_wl(def_for(id, "Atlantic Group"), "Atlantic", id)) { std::printf("  %s\n", id); check(false, "Atlantic white label"); }
    }
}

// R053 / R028: Third Reality overload protection, Bosch auto-off.
void w2_custom_cluster_controls() {
    std::printf("W2 Third Reality / Bosch custom clusters\n");
    const PreparedDefinition& t = def_for("3RSP02064Z", "Third Reality, Inc");
    Report op(0x1407); op.u8(0x0060, 0x20, 1);
    check(r_bool(dispatch(t, 0xFF03, 1, op.span()), "overload_protection", true) &&
              is_write(encode(t, "overload_protection", str("OFF")), 0xFF03, 0x0060, 0x20, 0, 0x1407) &&
              is_write(encode(t, "overload_protection", flag(true)), 0xFF03, 0x0060, 0x20, 1, 0x1407) &&
              has_expose(t, "overload_protection"),
          "3RSP02064Z overload_protection (0xFF03 0x0060, mfg 0x1407)");
    for (const char* zm : {"RBSH-MMR-ZB-EU", "RBSH-SP-ZB-EU", "RBSH-SP2-ZB-EU"}) {
        const PreparedDefinition& d = def_for(zm, "BOSCH");
        Report en(0x1209); en.u8(0x0006, 0x10, 1);
        Report tm(0x1209); tm.u16(0x0007, 0x21, 600);
        const bool ok = r_bool(dispatch(d, 0xFCA0, 1, en.span()), "auto_off_enabled", true) &&
                        approx(r_float(dispatch(d, 0xFCA0, 1, tm.span()), "auto_off_time"), 10.0f) &&
                        is_write(encode(d, "auto_off_time", num(15)), 0xFCA0, 0x0007, 0x21, 900, 0x1209) &&
                        !encode(d, "auto_off_time", num(721)).ok &&
                        is_write(encode(d, "auto_off_enabled", str("ON")), 0xFCA0, 0x0006, 0x10, 1, 0x1209) &&
                        has_bind(d, 1, 0xFCA0) && has_expose(d, "auto_off_enabled") && has_expose(d, "auto_off_time");
        if (!ok) { std::printf("  %s\n", zm); check(false, "Bosch auto_off_enabled / auto_off_time (0xFCA0, mfg 0x1209)"); }
    }
}

// R029 (+ the lifted helper's Lumi users) / R030 / R107 / R085.
void w2_sensors() {
    std::printf("W2 Ecolink / Hive / Wirenboard / Schneider\n");
    const PreparedDefinition& e = def_for("4655BC0-R", "Ecolink");
    Report b; b.u8(0x0020, 0x20, 28);
    const DispatchResult r = dispatch(e, 0x0001, 1, b.span());
    Report lb; lb.u8(0x0020, 0x20, 29);
    const DispatchResult rl = dispatch(def_for("lumi.magnet.ac01", "LUMI"), 0x0001, 1, lb.span());
    check(approx(r_float(r, "voltage"), 2800.0f) && approx(r_float(r, "battery"), 78.0f) &&
              approx(r_float(rl, "voltage"), 2900.0f) && approx(r_float(rl, "battery"), 33.0f),
          "4655BC0-R 2800 mV -> 78 % (2100..3000), MCCGQ13LM keeps 2900 mV -> 33 % (2850..3000)");
    check(has_bind(e, 1, 0x0001) && has_report(e, 1, 0x0001, 0x0020) && has_expose(e, "battery") && has_expose(e, "voltage"),
          "4655BC0-R binds / reports batteryVoltage");
    const PreparedDefinition& s = def_for("SLT2", "Computime");
    Report t; t.u16(0x0000, 0x29, 1950);
    check(approx(r_float(dispatch(s, 0x0402, 9, t.span()), "temperature"), 19.5f) && has_expose(s, "temperature") &&
              has_bind(s, 9, 0x0402) && has_report(s, 9, 0x0402, 0x0000),
          "SLT2 temperature on EP9");
    const Expose* off = find_expose(def_for("WB-MSW-ZIGBEE v.4", "Wirenboard"), "temperature_offset");
    check(off && off->description && std::strcmp(off->description, "Offset added to the raw temperature reading") == 0,
          "WB-MSW v4 temperature_offset description");
    const PreparedDefinition& k = def_for("EKO07259", "Schneider Electric");
    check(has_bind(k, 2, 0x0402) && has_bind(k, 3, 0x0402) && has_report(k, 2, 0x0402, 0x0000) &&
              has_report(k, 3, 0x0402, 0x0000),
          "EKO07259 binds + reports msTemperatureMeasurement on EP2 / EP3");
}

// P:efekta + zFlora_S / zFlora_S_Max vpd.
void w2_efekta() {
    std::printf("W2 efekta\n");
    Report s; s.u16(0x0000, 0x21, 4550);
    for (const char* zm : {"EFEKTA_eFlora", "EFEKTA_eFlora_Max_Pro", "EFEKTA_eFlora_Pro", "zFlora_Pro", "zFlora_ProMax",
                           "EFEKTA_PWS", "EFEKTA_PWS_Max", "EFEKTA_PWS_MaxPro", "EFEKTA_eFlower_Pro", "EFEKTA_ePWS",
                           "EFEKTA_miniPWS", "Egony_Flower", "MODKAM_Flower", "zFlora_S", "zFlora_S_Max", "zFlora_X_Max"})
        if (!approx(r_float(dispatch(def_for(zm, "EfektaLab"), 0x0408, 1, s.span()), "soil_moisture"), 45.5f)) {
            std::printf("  %s\n", zm); check(false, "msSoilMoisture -> soil_moisture");
        }
    Report c; c.raw(0x0000, 0x39, {0x00, 0x00, 0x00, 0x3A});   // 2^-11 mole fraction = 488 ppm
    for (const char* zm : {"EFEKTA_AQ_Smart_Monitor", "EFEKTA_AQ_Smart_Monitor_Gen2", "EFEKTA_Air_Monitor",
                           "EFEKTA_Air_Quality_Station", "EFEKTA_CO2_Smart_Monitor", "EFEKTA_CO2_Smart_Monitor_Gen2",
                           "EFEKTA_Pixel_Open_Air", "EFEKTA_Pixel_Open_Air_II", "EFEKTA_Smart_AQ_Box_R3",
                           "EFEKTA_eAir_Monitor", "EFEKTA_iAQ_S_III", "Netuya_CO2_Smart_Box"})
        if (!approx(r_float(dispatch(def_for(zm, "EfektaLab"), 0x040D, 1, c.span()), "co2"), 488.0f)) {
            std::printf("  %s\n", zm); check(false, "msCO2 -> co2");
        }
    // These three map EP1 as "1" / EP2 as "2"; since wave 4 their endpoint skip list keeps co2 bare
    // (z2m: m.co2 has no endpointNames). Wave 4 pins the rest (w4_skip_list).
    for (const char* zm : {"EFEKTA_iAQ", "EFEKTA_iAQ3", "EFEKTA_iAQ_S_II"})
        if (!approx(r_float(dispatch(def_for(zm, "EfektaLab"), 0x040D, 1, c.span()), "co2"), 488.0f)) {
            std::printf("  %s\n", zm); check(false, "msCO2 -> co2 (endpoint-mapped def, skip list)");
        }
    Report p; p.raw(0x0000, 0x39, {0x00, 0x00, 0x48, 0x41});   // 12.5 µg/m³
    for (const char* zm : {"Open_PM_Monitor", "EFEKTA_Air_Quality_Station", "EFEKTA_Smart_AQ_Box_R3"})
        if (!approx(r_float(dispatch(def_for(zm, "EfektaLab"), 0x042A, 1, p.span()), "pm25"), 12.5f)) {
            std::printf("  %s\n", zm); check(false, "pm25Measurement -> pm25");
        }
    Report v; v.u16(0x0340, 0x29, 125);
    for (const char* zm : {"zFlora_S", "zFlora_S_Max"}) {
        const PreparedDefinition& d = def_for(zm, "EfektaLab");
        const Expose* x = find_expose(d, "vpd");
        if (!(approx(r_float(dispatch(d, 0x0408, 1, v.span()), "vpd"), 1.25f) && x && x->unit &&
              std::strcmp(x->unit, "kPa") == 0)) {
            std::printf("  %s\n", zm); check(false, "msSoilMoisture 0x0340 -> vpd kPa");
        }
    }
}

// ── Wave 3: Aqara/Lumi and lighting ─────────────────────────────────

std::string merged_sig(const DispatchResult& r) {
    std::string s;
    for (std::uint8_t i = 0; i < r.merged.count; ++i) {
        const KeyValue& kv = r.merged.items[i];
        s += kv.key; s += '=';
        switch (kv.value.type) {
            case ValueType::StringRef: s += kv.value.str ? kv.value.str : "(null)"; break;
            case ValueType::Uint:      s += std::to_string(kv.value.u); break;
            case ValueType::Int:       s += std::to_string(kv.value.i); break;
            case ValueType::Bool:      s += kv.value.b ? "true" : "false"; break;
            case ValueType::Float:     s += std::to_string(kv.value.f); break;
            default:                   s += '?'; break;
        }
        s += ';';
    }
    return s;
}
// moveToColorTemp mireds the definition sends for `color_temp` (-1 = refused).
int ct_sent(const PreparedDefinition& d, double mireds) {
    const Encoded e = encode(d, "color_temp", num(mireds));
    if (!e.ok || e.cluster != 0x0300 || e.frame.size() < 5 || e.frame[2] != 0x0A) return -1;
    return e.frame[3] | (e.frame[4] << 8);
}
bool ct_range(const PreparedDefinition& d, int lo, int hi) {
    const Expose* ct = find_expose(d, "color_temp");
    return ct && ct->value_min == lo && ct->value_max == hi && ct_sent(d, lo - 1) == lo && ct_sent(d, hi + 1) == hi &&
           ct_sent(d, (lo + hi) / 2) == (lo + hi) / 2;
}
// house m.light: on/off, brightness, colour temperature, xy + hue/saturation, power_on_behavior (0x4003).
bool house_light(const PreparedDefinition& d) {
    Report pob; pob.u8(0x4003, 0x30, 0xFF);
    Report ct; ct.u16(0x0007, 0x21, 300);
    return has_expose(d, "state") && has_expose(d, "brightness") && has_expose(d, "color_x") && has_expose(d, "hue") &&
           is_enum(d, "power_on_behavior", 4) && has_option(find_expose(d, "power_on_behavior"), "toggle") &&
           find_expose(d, "power_on_behavior")->category == ExposeCategory::Config &&
           r_str(dispatch(d, 0x0006, 1, pob.span()), "power_on_behavior", "previous") &&
           is_write(encode(d, "power_on_behavior", str("previous")), 0x0006, 0x4003, 0x30, 0xFF) &&
           approx(r_float(dispatch(d, 0x0300, 1, ct.span()), "color_temp"), 300.0f) &&
           encode(d, "hue", num(120)).cluster == 0x0300 && encode(d, "brightness", num(100)).ok;
}

// Owner regression pin: the QBKG11LM rocker decodes through the shared
// kFzLumiActionMultistate exactly as at 8639f99 (the W100 actions stay def-local).
// Passes before AND after wave 3 by design. Baseline recorded at 17cf880, where
// QBKG11LM.cpp, fz_lumi_action_multistate and src/runtime are unchanged since 8639f99.
void w3_owner_pin_qbkg11lm() {
    std::printf("W3 owner pin (QBKG11LM)\n");
    const struct { std::uint16_t raw; const char* want; } frames[] = {
        {0, "action=hold;"}, {1, "action=single;"}, {2, "action=double;"}, {3, "action=triple;"},
        {255, "action=release;"},
    };
    for (const char* zm : {"lumi.ctrl_ln1", "lumi.ctrl_ln1.aq1"}) {
        const PreparedDefinition& d = def_for(zm, "LUMI");
        check(d.model && std::strcmp(d.model, "QBKG11LM") == 0, "QBKG11LM resolves");
        for (const auto& f : frames) {
            Report r; r.u16(0x0055, 0x21, f.raw);
            const std::string got = merged_sig(dispatch(d, 0x0012, 1, r.span()));
            if (got != f.want) {
                std::printf("  %s presentValue %u: got %s want %s\n", zm, unsigned(f.raw), got.c_str(), f.want);
                check(false, "QBKG11LM button frame decodes as at 8639f99");
            }
        }
    }
}

// L5 / L6 / E1: Aqara W100 (TH-S04D).
void w3_w100() {
    std::printf("W3 Aqara W100 (TH-S04D)\n");
    const PreparedDefinition& d = def_for("lumi.sensor_ht.agl001", "LUMI");
    // L5: m.temperature / m.humidity, reporting 1 s .. 1 h, change 1.
    Report t; t.u16(0x0000, 0x29, 2150);
    Report h; h.u16(0x0000, 0x21, 5530);
    check(approx(r_float(dispatch(d, 0x0402, 1, t.span()), "temperature"), 21.5f) &&
              approx(r_float(dispatch(d, 0x0405, 1, h.span()), "humidity"), 55.3f),
          "W100 temperature / humidity decode");
    const Expose* te = find_expose(d, "temperature");
    const Expose* he = find_expose(d, "humidity");
    check(te && te->unit && std::strcmp(te->unit, "\xC2\xB0""C") == 0 && he && he->unit && std::strcmp(he->unit, "%") == 0,
          "W100 temperature °C / humidity % exposes");
    const ReportingSpec* rt = find_report(d, 1, 0x0402, 0x0000);
    const ReportingSpec* rh = find_report(d, 1, 0x0405, 0x0000);
    check(rt && rt->attr_type == 0x29 && rt->min_interval == 1 && rt->max_interval == 3600 && rt->reportable_change == 1 &&
              rh && rh->attr_type == 0x21 && rh->min_interval == 1 && rh->max_interval == 3600 && rh->reportable_change == 1 &&
              has_bind(d, 1, 0x0402) && has_bind(d, 1, 0x0405),
          "W100 binds + reports msTemperatureMeasurement / msRelativeHumidity (1, 3600, 1)");
    // L6: z2m 26.139 binds manuSpecificLumi ("0x0174 and 0x00F7 are only reported when bound").
    check(has_bind(d, 1, 0xFCC0), "W100 binds 0xFCC0");
    // E1: plus / center / minus on EP 1 / 2 / 3, genMultistateInput {hold 0, single 1, double 2, release 255}.
    const struct { std::uint8_t ep; std::uint16_t raw; const char* want; } acts[] = {
        {1, 1, "single_plus"}, {2, 2, "double_center"}, {3, 255, "release_minus"}, {1, 0, "hold_plus"},
        {3, 1, "single_minus"},
    };
    for (const auto& a : acts) {
        Report r; r.u16(0x0055, 0x21, a.raw);
        if (!r_str(dispatch(d, 0x0012, a.ep, r.span()), "action", a.want)) {
            std::printf("  ep %u value %u\n", unsigned(a.ep), unsigned(a.raw)); check(false, "W100 action");
        }
    }
    Report tr; tr.u16(0x0055, 0x21, 3);
    Report on; on.u16(0x0055, 0x21, 1);
    check(!dispatch(d, 0x0012, 1, tr.span()).merged.find("action") &&
              r_str(dispatch(d, 0x0012, 1, on.span()), "action", "single_plus"),
          "W100: presentValue 3 is no action (not in z2m's lookup), 1 is");
    const Expose* ae = find_expose(d, "action");
    check(ae && ae->type == ExposeType::Enum && ae->enum_count == 12 && has_option(ae, "hold_center") &&
              has_option(ae, "release_minus") && !has_option(ae, "single"),
          "W100 action expose: {hold, single, double, release} x {plus, center, minus}");
    // E1: manuSpecificLumi settings, code 0x115F.
    {
        Report s(0x115F);
        s.u16(0x0167, 0x29, 2650).u16(0x0166, 0x29, 0xFE0C).u16(0x016E, 0x29, 8000).u16(0x016D, 0x29, 2000)
         .u8(0x0170, 0x20, 3).raw(0x0162, 0x23, {0xDC, 0x05, 0x00, 0x00}).u8(0x0165, 0x20, 3)
         .raw(0x0163, 0x23, {0x60, 0xEA, 0x00, 0x00}).u16(0x0164, 0x21, 20).u8(0x016C, 0x20, 1)
         .raw(0x016A, 0x23, {0xC0, 0x27, 0x09, 0x00}).u16(0x016B, 0x21, 250).u8(0x0173, 0x10, 0);
        const DispatchResult r = dispatch(d, 0xFCC0, 1, s.span());
        check(approx(r_float(r, "high_temperature"), 26.5f) && approx(r_float(r, "low_temperature"), -5.0f) &&
                  approx(r_float(r, "high_humidity"), 80.0f) && approx(r_float(r, "low_humidity"), 20.0f),
              "W100 alert thresholds decode (int16 /100)");
        check(r_str(r, "sampling", "high") && r_str(r, "temp_report_mode", "threshold_period") &&
                  r_str(r, "humi_report_mode", "threshold"),
              "W100 sampling / report modes decode");
        check(approx(r_float(r, "period"), 1.5f) && approx(r_float(r, "temp_period"), 60.0f) &&
                  approx(r_float(r, "humi_period"), 600.0f) && approx(r_float(r, "temp_threshold"), 0.2f) &&
                  approx(r_float(r, "humi_threshold"), 2.5f),
              "W100 periods (u32 /1000) and thresholds (u16 /100) decode");
        check(r_bool(r, "auto_hide_middle_line", true), "W100 auto_hide_middle_line: 0 -> true (inverted)");
        Report s1(0x115F); s1.u8(0x0173, 0x10, 1);
        check(r_bool(dispatch(d, 0xFCC0, 1, s1.span()), "auto_hide_middle_line", false), "W100 auto_hide_middle_line: 1 -> false");
    }
    const struct { const char* key; Value v; std::uint16_t attr; std::uint8_t type; std::uint32_t wire; } writes[] = {
        {"high_temperature", num(30.5), 0x0167, 0x29, 3050},
        {"low_temperature", num(-20), 0x0166, 0x29, 0xF830},
        {"high_humidity", num(65), 0x016E, 0x29, 6500},
        {"low_humidity", num(0), 0x016D, 0x29, 0},
        {"sampling", str("custom"), 0x0170, 0x20, 4},
        {"period", num(0.5), 0x0162, 0x23, 500},
        {"temp_report_mode", str("no"), 0x0165, 0x20, 0},
        {"temp_period", num(600), 0x0163, 0x23, 600000},
        {"temp_threshold", num(0.2), 0x0164, 0x21, 20},
        {"humi_report_mode", str("period"), 0x016C, 0x20, 2},
        {"humi_period", num(1), 0x016A, 0x23, 1000},
        {"humi_threshold", num(10), 0x016B, 0x21, 1000},
        {"auto_hide_middle_line", flag(true), 0x0173, 0x10, 0},
        {"auto_hide_middle_line", flag(false), 0x0173, 0x10, 1},
    };
    for (const auto& w : writes) {
        if (!is_write(encode(d, w.key, w.v), 0xFCC0, w.attr, w.type, w.wire, 0x115F)) {
            std::printf("  %s\n", w.key); check(false, "W100 setting write (0xFCC0, mfg 0x115F)");
        }
        const Expose* e = find_expose(d, w.key);
        if (!(e && e->access == Access::StateSet && e->category == ExposeCategory::Config)) {
            std::printf("  %s\n", w.key); check(false, "W100 setting expose (StateSet, Config)");
        }
    }
    // Each bound is accepted and the value just past it refused (z2m valueMin..valueMax x scale).
    const struct { const char* key; double lo, hi, step; } ranges[] = {
        {"high_temperature", 26, 60, 0.5}, {"low_temperature", -20, 20, 0.5}, {"high_humidity", 65, 100, 1},
        {"low_humidity", 0, 30, 1},        {"period", 0.5, 600, 0.5},        {"temp_period", 1, 600, 1},
        {"temp_threshold", 0.2, 3, 0.1},   {"humi_period", 1, 600, 1},       {"humi_threshold", 2, 10, 0.5},
    };
    for (const auto& g : ranges) {
        if (!(encode(d, g.key, num(g.lo)).ok && encode(d, g.key, num(g.hi)).ok &&
              !encode(d, g.key, num(g.lo - g.step)).ok && !encode(d, g.key, num(g.hi + g.step)).ok)) {
            std::printf("  %s\n", g.key); check(false, "W100 setting takes z2m's range, refuses past it");
        }
    }
    check(encode(d, "sampling", str("low")).ok && !encode(d, "sampling", str("fast")).ok,
          "W100 sampling refuses an unknown label");
    check(is_enum(d, "sampling", 4) && is_enum(d, "temp_report_mode", 4) && is_enum(d, "humi_report_mode", 4),
          "W100 enum settings carry z2m's options");
}

// P1 / N34-N36: Philips.
void w3_philips() {
    std::printf("W3 Philips\n");
    {   // P1: 929003053801 joins 4096730U9 on the Cher ceiling light.
        const PreparedDefinition* a = find_definition("929003053801", "Signify Netherlands B.V.", all());
        const PreparedDefinition* b = find_definition("4096730U9", "Signify Netherlands B.V.", all());
        check(a && a == b && std::strcmp(a->model, "046677803087") == 0, "929003053801 / 4096730U9 -> 046677803087");
    }
    resolves({"929003693901", "Signify Netherlands B.V.", "929003693901"});   // N34 Hue Signe
    resolves({"929003736801_01", "Signify Netherlands B.V.", "929003736801"});   // N35 Datura
    resolves({"929003736801_02", "Signify Netherlands B.V.", "929003736801"});
    resolves({"LCA024", "Signify Netherlands B.V.", "9290038538A"});   // N36
    const struct { const char* zm; int lo, hi; } lights[] = {
        {"929003693901", 153, 500}, {"929003736801_01", 153, 500}, {"LCA024", 50, 1000}};
    for (const auto& l : lights) {
        const PreparedDefinition& d = def_for(l.zm, "Signify Netherlands B.V.");
        if (!(ct_range(d, l.lo, l.hi) && house_light(d) && d.bindings_count == 0 && d.reports_count == 0)) {
            std::printf("  %s\n", l.zm); check(false, "Philips light: CT range, colour, power_on_behavior, no binds");
        }
    }
}

// R1 / R2: Innr RB 287 C / RS 242 C colour + CT 50..1000.
void w3_innr() {
    std::printf("W3 Innr RB 287 C / RS 242 C\n");
    for (const char* zm : {"RB 287 C", "RS 242 C"}) {
        const PreparedDefinition& d = def_for(zm, "innr");
        Report ct; ct.u16(0x0007, 0x21, 900);
        if (!(ct_range(d, 50, 1000) && approx(r_float(dispatch(d, 0x0300, 1, ct.span()), "color_temp"), 900.0f) &&
              has_expose(d, "color_xy") && has_expose(d, "color_hs") && encode(d, "color_xy", str("0.3,0.4")).cluster == 0x0300 &&
              has_bind(d, 1, 0x0300))) {
            std::printf("  %s\n", zm); check(false, "Innr colour light, colour temperature 50..1000 mired");
        }
    }
}

// T1: teelicht radio_power (0xFC00 0x0004 ENUM8).
void w3_teelicht() {
    std::printf("W3 teelicht radio_power\n");
    const PreparedDefinition& d = def_for("teelicht-c6", "teelicht");
    Report r; r.u8(0x0004, 0x30, 2);
    const Expose* e = find_expose(d, "radio_power");
    check(r_str(dispatch(d, 0xFC00, 1, r.span()), "radio_power", "boost") &&
              is_write(encode(d, "radio_power", str("eco")), 0xFC00, 0x0004, 0x30, 0) &&
              is_write(encode(d, "radio_power", str("normal")), 0xFC00, 0x0004, 0x30, 1) &&
              e && e->type == ExposeType::Enum && e->enum_count == 3 && has_option(e, "boost") &&
              e->access == Access::StateSet && e->category == ExposeCategory::Config,
          "teelicht radio_power {eco 0, normal 1, boost 2}");
}

// N28-N30: Aqara T1 / T2 colour lights.
void w3_lumi_lights() {
    std::printf("W3 Aqara lights\n");
    resolves({"lumi.models.4447_6207", "Aqara", "LB-L18D"});
    resolves({"lumi.models.4447_6213", "Aqara", "LS-L08D"});
    resolves({"lumi.models.4447_6212", "Aqara", "LS-L05E"});
    for (const char* zm : {"lumi.models.4447_6207", "lumi.models.4447_6213", "lumi.models.4447_6212"}) {
        const PreparedDefinition& d = def_for(zm, "Aqara");
        if (!(ct_range(d, 111, 500) && house_light(d) && d.bindings_count == 0 && d.reports_count == 0 &&
              d.vendor && std::strcmp(d.vendor, "Aqara") == 0)) {
            std::printf("  %s\n", zm); check(false, "Aqara light: CT 111..500, colour, power_on_behavior, no binds");
        }
    }
    check(has_wl(def_for("lumi.models.4447_6213", "Aqara"), "Aqara", "LS-L08E"), "LS-L08D white label LS-L08E");
}

// ── Wave 4: new ZCL devices, the asteroid vendor and the endpoint skip list ──

DispatchResult w4_frame(const PreparedDefinition& d, std::uint16_t cluster, std::uint8_t ep,
                        std::initializer_list<std::uint8_t> bytes) {
    const std::vector<std::uint8_t> v(bytes);
    return dispatch(d, cluster, ep, std::span<const std::uint8_t>(v.data(), v.size()));
}
// ssIasZone zoneStatusChangeNotification (server -> client) carrying `status`.
DispatchResult w4_zone(const PreparedDefinition& d, std::uint16_t status) {
    return w4_frame(d, 0x0500, 1, {0x09, 0x01, 0x00, std::uint8_t(status & 0xFF), std::uint8_t(status >> 8),
                                   0x00, 0x01, 0x00, 0x00});
}
bool w4_exposes(const PreparedDefinition& d, std::initializer_list<const char*> names) {
    bool ok = true;
    for (const char* n : names)
        if (!has_expose(d, n)) { std::printf("  %s: no expose %s\n", d.model ? d.model : "?", n); ok = false; }
    return ok;
}
bool w4_has(const DispatchResult& r, const char* key) { return r.merged.find(key) != nullptr; }

// EFEKTA iAQ / iAQ3 / iAQ_S_II: z2m deviceEndpoints {1, 2} with temperature / humidity declared per
// endpoint (temperature_1 / _2) and co2 / illuminance / pressure without endpointNames (bare from any
// endpoint). The opt-in skip list keeps the bare ones bare; other endpoint_map defs still suffix.
void w4_skip_list() {
    std::printf("W4 endpoint-suffix skip list\n");
    Report co2; co2.raw(0x0000, 0x39, {0x00, 0x00, 0x00, 0x3A});   // 488 ppm
    Report lux; lux.u16(0x0000, 0x21, 30001);
    Report t; t.u16(0x0000, 0x29, 2150);
    Report h; h.u16(0x0000, 0x21, 5550);
    for (const char* zm : {"EFEKTA_iAQ", "EFEKTA_iAQ3", "EFEKTA_iAQ_S_II"}) {
        const PreparedDefinition& d = def_for(zm, "EfektaLab");
        const DispatchResult c2 = dispatch(d, 0x040D, 2, co2.span());
        const DispatchResult il = dispatch(d, 0x0400, 1, lux.span());
        if (!(approx(r_float(c2, "co2"), 488.0f) && !w4_has(c2, "co2_2") && w4_has(il, "illuminance") &&
              !w4_has(il, "illuminance_1"))) {
            std::printf("  %s\n", zm); check(false, "co2 / illuminance stay bare from either endpoint");
        }
        // temperature_N / humidity_N were already published; the exposes now say so.
        if (!(approx(r_float(dispatch(d, 0x0402, 1, t.span()), "temperature_1"), 21.5f) &&
              approx(r_float(dispatch(d, 0x0402, 2, t.span()), "temperature_2"), 21.5f) &&
              approx(r_float(dispatch(d, 0x0405, 2, h.span()), "humidity_2"), 55.5f) &&
              w4_exposes(d, {"co2", "illuminance", "temperature_1", "temperature_2", "humidity_1", "humidity_2"}) &&
              !has_expose(d, "temperature") && !has_expose(d, "humidity"))) {
            std::printf("  %s\n", zm);
            check(false, "temperature / humidity stay per endpoint (z2m endpointNames) and the exposes match");
        }
    }
    Report p; p.u16(0x0000, 0x29, 1013);
    const DispatchResult pr = dispatch(def_for("EFEKTA_iAQ_S_II", "EfektaLab"), 0x0403, 1, p.span());
    // The skip list is opt-in: an endpoint_map def without one still suffixes every non-global key.
    Report on; on.u8(0x0000, 0x10, 1);
    const DispatchResult sw = dispatch(def_for("ZB-SW02", "eWeLink"), 0x0006, 2, on.span());
    check(w4_has(pr, "pressure") && !w4_has(pr, "pressure_1") && w4_has(sw, "state_right") && !w4_has(sw, "state"),
          "EFEKTA_iAQ_S_II pressure bare while eWeLink ZB-SW02 (no skip list) still publishes state_right");
}

void w4_detections() {
    std::printf("W4 detections\n");
    for (const Want& w : std::initializer_list<Want>{
             {"ZB-Keyfob-D0000", "ADEO", "ZB-Keyfob-D0000"},
             {"Sensor Unit T1 Z", "AsteroID", "Sensor Unit T1 Z"},
             {"Sensor Unit TP1 Z", "AsteroID", "Sensor Unit TP1 Z"},
             {"100050768800", "Atlantic Group", "100050768800"},
             {"ZHOT201", "Develco", "ZHOT201"},
             {"ZHOT101 - ZigBee Occupancy, Temperature & Light Sensor", "Develco", "ZHOT201"},
             {"ZB-MPL01", "easyiot", "ZB-MPL01"},
             {"ZB-WC02", "easyiot", "ZB-WC02"},
             {"EFEKTA_MS_V1_A", "EfektaLab", "EFEKTA_MS_V1_A"},
             {"EFEKTA_T2_v3", "EfektaLab", "EFEKTA_T2_v3"},
             {"EFEKTA_T2_v3_LR", "EfektaLab", "EFEKTA_T2_v3_LR"},
             {"EFEKTA_TH_Combo", "EfektaLab", "EFEKTA_TH_Combo"},
             {"EFEKTA_TH_Combo_lr", "EfektaLab", "EFEKTA_TH_Combo_lr"},
             {"EFEKTA_TH_Max", "EfektaLab", "EFEKTA_TH_Max"},
             {"EFEKTA_TH_Max_LR", "EfektaLab", "EFEKTA_TH_Max_LR"},
             {"H1-E", "HEIMAN", "H1-E"},
             {"L1-E", "HEIMAN", "L1-E"},
             {" MGSC - Contact Sensor", "Legrand", "069062"},
             {" MGSI - Indoor Sensor", "Legrand", "CB0450"},
             {"RST-2GCCZG", "Repenic", "RST-2GCCZG"},
             {"CCM-300-WZ", "ShinaSystem", "CCM-300-WZ"},
             {"CAM-Router", "SONOFF", "CAM-Router"},
         })
        resolves(w);
    // Wrong definition before wave 4 (Pass 2 model-only / Pass 3 substring): each now resolves to its
    // own def, and the def it used to hit still owns its own fingerprint.
    auto to = [](const Want& w) {
        const PreparedDefinition* d = find_definition(w.zm, w.manu, all());
        if (d && std::strcmp(d->model, w.model) == 0) return true;
        std::printf("  %s/%s -> %s (want %s)\n", w.zm, w.manu, d ? d->model : "none", w.model);
        return false;
    };
    struct Pair { Want now; Want before; };
    for (const Pair& p : std::initializer_list<Pair>{
             {{"DS01", "easyiot", "ZB-DS01"}, {"DS01", "eWeLink", "SNZB-04"}},
             {{"ZB-DS01", "easyiot", "ZB-DS01"}, {"DS01", "eWeLink", "SNZB-04"}},
             {{"MS01", "easyiot", "ZB-MS01"}, {"MS01", "eWeLink", "SNZB-03"}},
             {{"ZB-MS01", "easyiot", "ZB-MS01"}, {"MS01", "eWeLink", "SNZB-03"}},
             {{"WS01", "easyiot", "ZB-WS01"}, {"WS01", "eWeLink", "WS01"}},
             {{"ZB-WS01", "easyiot", "ZB-WS01"}, {"WS01", "eWeLink", "WS01"}},
             {{"ZB-SW01", "easyiot", "ZB-SW01_easyiot"}, {"ZB-SW01", "eWeLink", "ZB-SW01"}},
             {{"ZB-SW02", "easyiot", "ZB-SW02_easyiot"}, {"ZB-SW02", "eWeLink", "ZB-SW02"}},
             {{"ZB-SW03", "easyiot", "ZB-SW03_easyiot"}, {"ZB-SW03", "eWeLink", "ZB-SW03"}},
             {{"ZB-SW04", "easyiot", "ZB-SW04_easyiot"}, {"ZB-SW04", "eWeLink", "ZB-SW04"}},
             {{"ZB-SW01", "Lerlink", "ZB-SW01_Lerlink"}, {"ZB-SW01", "eWeLink", "ZB-SW01"}},
             {{"ZB-SW02", "Lerlink", "ZB-SW02_Lerlink"}, {"ZB-SW02", "eWeLink", "ZB-SW02"}},
             {{"ZB-SW03", "Lerlink", "ZB-SW03_Lerlink"}, {"ZB-SW03", "eWeLink", "ZB-SW03"}},
             {{"ZB-SW04", "Lerlink", "ZB-SW04_Lerlink"}, {"ZB-SW04", "eWeLink", "ZB-SW04"}},
             {{"OS_Thermostat_r01", "Slacky-DIY", "OS_Thermostat_r01"}, {"Thermostat", "Schneider Electric", "CCTFR6400"}},
             {{"OS_Thermostat_r02", "Slacky-DIY", "OS_Thermostat_r01"}, {"Thermostat", "Schneider Electric", "CCTFR6400"}},
             {{"OS_Thermostat_r03", "Slacky-DIY", "OS_Thermostat_r01"}, {"Thermostat", "Schneider Electric", "CCTFR6400"}},
             {{"OS_Thermostat_r05", "Slacky-DIY", "OS_Thermostat_r01"}, {"Thermostat", "Schneider Electric", "CCTFR6400"}},
             {{"OS_Thermostat_rK1", "Slacky-DIY", "OS_Thermostat_rK1"}, {"Thermostat", "Schneider Electric", "CCTFR6400"}},
             {{"OS_Thermostat_r0b", "Slacky-DIY", "OS_Thermostat_r0b"}, {"Thermostat", "Schneider Electric", "CCTFR6400"}},
             {{"HK-LN-SOCKET-A", "Sunricher", "SR-ZG9021A"}, {"HK-LN-SOCKET-A", "LED-Trading", "9134"}},
             {{"EFEKTA_TH_DUO_Max", "EfektaLab", "EFEKTA_TH_DUO_Max"}, {"EFEKTA_TH_DUO", "EfektaLab", "EFEKTA_TH_DUO"}},
             {{"EFEKTA_TH_DUO_Max_LR", "EfektaLab", "EFEKTA_TH_DUO_Max_LR"},
              {"EFEKTA_TH_DUO", "EfektaLab", "EFEKTA_TH_DUO"}},
         }) {
        const bool now = to(p.now);
        const bool before = to(p.before);
        check(now && before, "wrong-def detection fixed, the old def keeps its own fingerprint");
    }
    const PreparedDefinition& r01 = def_for("OS_Thermostat_r01", "Slacky-DIY");
    check(has_wl(r01, "SlackyDiy", "OS_Thermostat_r02") && has_wl(r01, "SlackyDiy", "OS_Thermostat_r03") &&
              has_wl(r01, "SlackyDiy", "OS_Thermostat_r05"),
          "OS_Thermostat_r01 white labels r02 / r03 / r05");
}

// N01 ADEO key fob: ssIasAce arm / panic commands -> action.
void w4_adeo_keyfob() {
    std::printf("W4 ADEO ZB-Keyfob-D0000\n");
    const PreparedDefinition& d = def_for("ZB-Keyfob-D0000", "ADEO");
    check(r_str(w4_frame(d, 0x0501, 1, {0x01, 0x01, 0x00, 0x01, 0x00, 0x00}), "action", "arm_day_zones") &&
              r_str(w4_frame(d, 0x0501, 1, {0x01, 0x02, 0x04}), "action", "panic"),
          "keyfob arm mode 1 -> arm_day_zones, panic -> panic");
    const Expose* a = find_expose(d, "action");
    check(is_enum(d, "action", 4) && has_option(a, "arm_day_zones") && has_option(a, "arm_all_zones") &&
              has_option(a, "disarm") && has_option(a, "panic") && has_bind(d, 1, 0x0501),
          "keyfob action enum [panic, disarm, arm_day_zones, arm_all_zones], ssIasAce bound");
}

// N02 / N03 asteroid sensor units.
void w4_asteroid() {
    std::printf("W4 asteroid Sensor Unit T1 Z / TP1 Z\n");
    Report t; t.u16(0x0000, 0x29, 2150);
    Report ok; ok.u8(0x0055, 0x10, 1);
    Report err; err.u8(0x0055, 0x10, 0);
    Report off; off.raw(0x0055, 0x39, {0x00, 0x00, 0xC0, 0x3F});    // 1.5
    Report poff; poff.raw(0x0055, 0x39, {0x00, 0x00, 0x80, 0x3E});  // 0.25
    const PreparedDefinition& t1 = def_for("Sensor Unit T1 Z", "AsteroID");
    check(t1.vendor && std::strcmp(t1.vendor, "AsteroID") == 0 &&
              approx(r_float(dispatch(t1, 0x0402, 1, t.span()), "temperature"), 21.5f) &&
              r_str(dispatch(t1, 0x000F, 1, ok.span()), "sensor_status", "OK") &&
              r_str(dispatch(t1, 0x000F, 1, err.span()), "sensor_status", "ERROR") &&
              approx(r_float(dispatch(t1, 0x000D, 1, off.span()), "temperature_offset"), 1.5f),
          "T1 Z: temperature, sensor_status OK/ERROR, temperature_offset read");
    check(is_write(encode(t1, "reset_pairing", str("RESET")), 0x0010, 0x0055, 0x10, 1) &&
              !encode(t1, "temperature_offset", num(1.5)).ok,
          "T1 Z: reset_pairing RESET -> genBinaryOutput presentValue 1; temperature_offset write deferred (float32)");
    check(w4_exposes(t1, {"temperature", "sensor_status", "temperature_offset", "reset_pairing"}) &&
              find_expose(t1, "temperature_offset")->access == Access::State &&
              find_expose(t1, "reset_pairing")->access == Access::Set &&
              has_report(t1, 1, 0x0402, 0x0000) && has_report(t1, 1, 0x000F, 0x0055),
          "T1 Z: exposes, temperature + sensor_status reporting");
    const PreparedDefinition& tp = def_for("Sensor Unit TP1 Z", "AsteroID");
    Report pr; pr.u16(0x0000, 0x29, 1500);
    const DispatchResult t_1 = dispatch(tp, 0x0402, 1, t.span());
    const DispatchResult p_2 = dispatch(tp, 0x0403, 2, pr.span());
    const DispatchResult s_2 = dispatch(tp, 0x000F, 2, ok.span());
    check(approx(r_float(t_1, "temperature"), 21.5f) && w4_has(p_2, "pressure") && !w4_has(p_2, "pressure_2") &&
              r_str(s_2, "sensor_status", "OK"),
          "TP1 Z: temperature, pressure, sensor_status bare (no endpointNames upstream)");
    const DispatchResult o1 = dispatch(tp, 0x000D, 1, off.span());
    const DispatchResult o2 = dispatch(tp, 0x000D, 2, poff.span());
    check(approx(r_float(o1, "temperature_offset_1"), 1.5f) && approx(r_float(o2, "pressure_offset_2"), 0.25f) &&
              !w4_has(o1, "pressure_offset_1") && !w4_has(o2, "temperature_offset_2"),
          "TP1 Z: genAnalogOutput EP1 -> temperature_offset_1, EP2 -> pressure_offset_2");
    check(r_bool(dispatch(tp, 0x0010, 1, ok.span()), "display_1", true) &&
              !w4_has(dispatch(tp, 0x0010, 2, ok.span()), "display_2") &&
              is_write(encode(tp, "display", str("OFF")), 0x0010, 0x0055, 0x10, 0) &&
              is_write(encode(tp, "reset_pairing", str("RESET")), 0x0010, 0x0055, 0x10, 1),
          "TP1 Z: display_1 (EP1 genBinaryOutput) read/write, reset_pairing write");
    check(w4_exposes(tp, {"temperature", "pressure", "sensor_status", "temperature_offset_1", "pressure_offset_2",
                          "display_1", "reset_pairing_2"}),
          "TP1 Z: exposes");
}

// N04 Atlantic Divali Neo: Atlantic Plus radiator (vertical) plus a light on EP 233.
void w4_atlantic() {
    std::printf("W4 Atlantic 100050768800\n");
    const PreparedDefinition& d = def_for("100050768800", "Atlantic Group");
    Report t; t.u16(0x0000, 0x29, 2150);
    Report on; on.u8(0x0000, 0x10, 1);
    Report lvl; lvl.u8(0x0000, 0x20, 128);
    check(approx(r_float(dispatch(d, 0x0201, 1, t.span()), "local_temperature"), 21.5f) &&
              w4_has(dispatch(d, 0x0006, 233, on.span()), "state_233") &&
              approx(r_float(dispatch(d, 0x0008, 233, lvl.span()), "brightness_233"), 128.0f),
          "100050768800: thermostat bare, light state_233 / brightness_233");
    check(w4_exposes(d, {"local_temperature", "current_heating_setpoint", "system_mode", "occupancy", "energy",
                         "state_233", "brightness_233", "power_on_behavior_233"}) &&
              encode(d, "brightness", num(100)).cluster == 0x0008 && encode(d, "state", str("ON")).ok,
          "100050768800: exposes, light writes");
}

// N06 Develco ZHOT201.
void w4_develco_zhot201() {
    std::printf("W4 Develco ZHOT201\n");
    const PreparedDefinition& d = def_for("ZHOT201", "Develco");
    Report occ; occ.u8(0x0000, 0x18, 1);
    Report t; t.u16(0x0000, 0x29, 2150);
    check(r_bool(dispatch(d, 0x0406, 1, occ.span()), "occupancy", true) &&
              approx(r_float(dispatch(d, 0x0402, 1, t.span()), "temperature"), 21.5f) &&
              r_bool(w4_zone(d, 0x0004), "tamper", true),
          "ZHOT201: occupancy, temperature, tamper from the zone status");
    check(is_write(encode(d, "occupancy_timeout", num(30)), 0x0406, 0x0010, 0x21, 30) &&
              is_write(encode(d, "pir_uto_threshold", num(2)), 0x0406, 0x0012, 0x20, 2) &&
              w4_exposes(d, {"occupancy", "occupancy_timeout", "pir_uto_delay", "pir_uto_threshold", "temperature",
                             "illuminance", "tamper", "battery_low"}),
          "ZHOT201: pirConfig writes, exposes");
}

// N07 / N08 / X01-X11 easyiot.
void w4_easyiot() {
    std::printf("W4 easyiot\n");
    Report on; on.u8(0x0000, 0x10, 1);
    Report lock; lock.u8(0x8010, 0x10, 1);
    Report mode; mode.u8(0x8011, 0x10, 0);
    const PreparedDefinition& mpl = def_for("ZB-MPL01", "easyiot");
    check(r_bool(dispatch(mpl, 0x0006, 1, lock.span()), "child_safety_lock", true) &&
              is_write(encode(mpl, "child_safety_lock", str("ON")), 0x0006, 0x8010, 0x10, 1) &&
              is_write(encode(mpl, "power_on_behavior", str("previous")), 0x0006, 0x4003, 0x30, 0xFF) &&
              w4_exposes(mpl, {"state", "power_on_behavior", "child_safety_lock", "power", "energy", "voltage",
                               "current"}),
          "ZB-MPL01: child_safety_lock 0x8010, power_on_behavior, metering");
    const PreparedDefinition& wc = def_for("ZB-WC02", "easyiot");
    check(w4_has(dispatch(wc, 0x0102, 1, Report().u8(0x0008, 0x20, 30).span()), "position") &&
              has_bind(wc, 1, 0x0102) && has_report(wc, 1, 0x0102, 0x0008),
          "ZB-WC02: lift position, closuresWindowCovering bound and reported");
    for (const char* zm : {"ZB-DS01", "ZB-MS01", "ZB-WS01"}) {
        const PreparedDefinition& d = def_for(zm, "easyiot");
        if (!(r_bool(w4_zone(d, 0x0001), "alarm_1", true) && w4_exposes(d, {"alarm_1", "battery_low", "battery"}))) {
            std::printf("  %s\n", zm); check(false, "easyiot IAS sensor: alarm_1, battery_low, battery");
        }
    }
    struct Sw { const char* manu; const char* zm; std::uint8_t gangs; const char* vendor; };
    for (const Sw& s : {Sw{"easyiot", "ZB-SW01", 1, "Easyiot"}, Sw{"easyiot", "ZB-SW02", 2, "Easyiot"},
                        Sw{"easyiot", "ZB-SW03", 3, "Easyiot"}, Sw{"easyiot", "ZB-SW04", 4, "Easyiot"},
                        Sw{"Lerlink", "ZB-SW01", 1, "Lerlink"}, Sw{"Lerlink", "ZB-SW02", 2, "Lerlink"},
                        Sw{"Lerlink", "ZB-SW03", 3, "Lerlink"}, Sw{"Lerlink", "ZB-SW04", 4, "Lerlink"}}) {
        const PreparedDefinition& d = def_for(s.zm, s.manu);
        char st[16], cl[32], sm[32];
        std::snprintf(st, sizeof(st), "state_l%u", unsigned(s.gangs));
        std::snprintf(cl, sizeof(cl), "child_safety_lock_l%u", unsigned(s.gangs));
        std::snprintf(sm, sizeof(sm), "switch_mode_l%u", unsigned(s.gangs));
        if (!(d.endpoint_map_count == s.gangs && w4_has(dispatch(d, 0x0006, s.gangs, on.span()), st) &&
              r_bool(dispatch(d, 0x0006, s.gangs, lock.span()), cl, true) &&
              r_bool(dispatch(d, 0x0006, s.gangs, mode.span()), sm, false) &&
              is_write(encode(d, "switch_mode", str("ON")), 0x0006, 0x8011, 0x10, 1) &&
              is_write(encode(d, "child_safety_lock", flag(false)), 0x0006, 0x8010, 0x10, 0) &&
              w4_exposes(d, {st, cl, sm}) && d.bindings_count == 0 && d.vendor &&
              std::strcmp(d.vendor, s.vendor) == 0)) {
            std::printf("  %s/%s\n", s.zm, s.manu);
            check(false, "ZB-SW0n: l1..ln state / child_safety_lock / switch_mode, no binds, vendor");
        }
    }
}

// N09-N17 EFEKTA.
void w4_efekta() {
    std::printf("W4 EFEKTA\n");
    Report t; t.u16(0x0000, 0x29, 2150);
    Report h; h.u16(0x0000, 0x21, 5550);
    Report bat; bat.u8(0x0021, 0x20, 200);
    Report life; life.raw(0x0006, 0x23, {0x20, 0x1C, 0x00, 0x00});   // standardTime, 7200 s
    Report tx4; tx4.u8(0x0236, 0x28, 4);
    Report tx19; tx19.u8(0x0236, 0x28, 19);
    Report on; on.u8(0x0220, 0x10, 1);
    // TH_Max (single endpoint).
    for (const char* zm : {"EFEKTA_TH_Max", "EFEKTA_TH_Max_LR"}) {
        const PreparedDefinition& d = def_for(zm, "EfektaLab");
        const bool lr = std::strstr(zm, "_LR") != nullptr;
        Report ah; ah.u16(0x0342, 0x29, 1234);
        Report ss; ss.u8(0x0216, 0x10, 1);
        if (!(approx(r_float(dispatch(d, 0x0402, 1, t.span()), "temperature"), 21.5f) &&
              approx(r_float(dispatch(d, 0x0402, 1, ah.span()), "absolute_humidity"), 12.34f) &&
              approx(r_float(dispatch(d, 0x000A, 1, life.span()), "uptime"), 2.0f) &&
              r_bool(dispatch(d, 0x0001, 1, ss.span()), "smart_sleep", true) &&
              r_str(dispatch(d, 0x0001, 1, (lr ? tx19 : tx4).span()), "tx_radio_power", lr ? "19dbm" : "4dbm") &&
              is_write(encode(d, "high_humidity", num(60)), 0x0405, 0x0221, 0x29, 60) &&
              is_write(encode(d, "reading_interval", num(30)), 0x0001, 0x0201, 0x21, 30) &&
              is_write(encode(d, "invert_logic_temperature", str("ON")), 0x0402, 0x0225, 0x10, 1) &&
              d.endpoint_map_count == 0 && has_report(d, 1, 0x0402, 0x0000) && has_report(d, 1, 0x0001, 0x0021) &&
              w4_exposes(d, {"temperature", "humidity", "absolute_humidity", "dew_point", "air_enthalpy", "vpd",
                             "battery", "voltage", "battery_low", "reading_interval", "smart_sleep",
                             "tx_radio_power", "uptime", "config_report_enable", "comparison_previous_data",
                             "enable_temperature", "invert_logic_temperature", "high_temperature",
                             "low_temperature", "enable_humidity", "invert_logic_humidity", "high_humidity",
                             "low_humidity"}))) {
            std::printf("  %s\n", zm); check(false, "EFEKTA_TH_Max: readings, settings, writes, exposes");
        }
    }
    // T2_v3: two probes, per-endpoint thresholds, device-level settings bare.
    for (const char* zm : {"EFEKTA_T2_v3", "EFEKTA_T2_v3_LR"}) {
        const PreparedDefinition& d = def_for(zm, "EfektaLab");
        const bool lr = std::strstr(zm, "_LR") != nullptr;
        Report res; res.u8(0x0520, 0x20, 12);
        Report ri; ri.u16(0x0201, 0x21, 30);
        const DispatchResult rb = dispatch(d, 0x0001, 1, bat.span());
        if (!(approx(r_float(dispatch(d, 0x0402, 2, t.span()), "temperature_2"), 21.5f) &&
              r_str(dispatch(d, 0x0402, 1, res.span()), "resolution_1", "12 bit") &&
              r_bool(dispatch(d, 0x0402, 2, on.span()), "enable_temperature_2", true) &&
              approx(r_float(dispatch(d, 0x0001, 1, ri.span()), "reading_interval"), 30.0f) &&
              approx(r_float(rb, "battery"), 100.0f) && !w4_has(rb, "battery_1") &&
              approx(r_float(dispatch(d, 0x000A, 1, life.span()), "lifetime"), 2.0f) &&
              r_str(dispatch(d, 0x0001, 1, (lr ? tx19 : tx4).span()), "tx_radio_power", lr ? "19dbm" : "4dbm") &&
              is_write(encode(d, "high_temperature", num(30)), 0x0402, 0x0221, 0x29, 30) &&
              is_write(encode(d, "resolution", str("11 bit")), 0x0402, 0x0520, 0x20, 11) &&
              is_write(encode(d, "smart_sleep", flag(true)), 0x0001, 0x0216, 0x10, 1) &&
              w4_exposes(d, {"temperature_1", "temperature_2", "resolution_1", "resolution_2", "enable_temperature_1",
                             "enable_temperature_2", "invert_logic_temperature_1", "invert_logic_temperature_2",
                             "high_temperature_1", "high_temperature_2", "low_temperature_1", "low_temperature_2",
                             "battery", "battery_low", "lifetime", "reading_interval", "smart_sleep",
                             "tx_radio_power", "config_report_enable", "comparison_previous_data"}) &&
              !has_expose(d, "voltage"))) {
            std::printf("  %s\n", zm); check(false, "EFEKTA_T2_v3: per-probe keys, bare device settings, writes");
        }
    }
    // TH_Combo: EP1 temperature + humidity, EP2 temperature; dew point etc. and humidity settings bare.
    for (const char* zm : {"EFEKTA_TH_Combo", "EFEKTA_TH_Combo_lr"}) {
        const PreparedDefinition& d = def_for(zm, "EfektaLab");
        const bool lr = std::strstr(zm, "_lr") != nullptr;
        Report dp; dp.u16(0x0341, 0x29, 1250);
        Report res; res.u8(0x0520, 0x20, 9);
        const DispatchResult d1 = dispatch(d, 0x0402, 1, dp.span());
        if (!(approx(r_float(dispatch(d, 0x0405, 1, h.span()), "humidity_1"), 55.5f) &&
              approx(r_float(dispatch(d, 0x0402, 2, t.span()), "temperature_2"), 21.5f) &&
              approx(r_float(d1, "dew_point"), 12.5f) && !w4_has(d1, "dew_point_1") &&
              r_str(dispatch(d, 0x0402, 2, res.span()), "resolution_2", "9 bit") &&
              !w4_has(dispatch(d, 0x0402, 1, res.span()), "resolution_1") &&
              r_bool(dispatch(d, 0x0405, 1, on.span()), "enable_humidity", true) &&
              approx(r_float(dispatch(d, 0x000A, 1, life.span()), "uptime"), 7200.0f) &&
              w4_exposes(d, {"temperature_1", "humidity_1", "temperature_2", "dew_point", "air_enthalpy", "vpd",
                             "resolution_2", "enable_temperature_1", "enable_temperature_2", "high_temperature_1",
                             "low_temperature_2", "enable_humidity", "invert_logic_humidity", "high_humidity",
                             "low_humidity", "battery", "voltage", "uptime", "reading_interval"}) &&
              has_expose(d, "tx_radio_power") == lr)) {
            std::printf("  %s\n", zm); check(false, "EFEKTA_TH_Combo: EP1/EP2 keys, bare derived values");
        }
    }
    // TH_DUO_Max: everything measured per endpoint, every setting device-level.
    for (const char* zm : {"EFEKTA_TH_DUO_Max", "EFEKTA_TH_DUO_Max_LR"}) {
        const PreparedDefinition& d = def_for(zm, "EfektaLab");
        const bool lr = std::strstr(zm, "_LR") != nullptr;
        Report dp; dp.u16(0x0341, 0x29, 1250);
        Report to; to.u16(0x0210, 0x29, 15);
        Report sw; sw.u8(0x0229, 0x10, 1);
        Report ht; ht.u16(0x0221, 0x29, 30);
        if (!(approx(r_float(dispatch(d, 0x0402, 2, dp.span()), "dew_point_2"), 12.5f) &&
              approx(r_float(dispatch(d, 0x0402, 2, to.span()), "temperature_offset_2"), 1.5f) &&
              r_bool(dispatch(d, 0x0402, 1, sw.span()), "switching_temperature_sensor", true) &&
              approx(r_float(dispatch(d, 0x0402, 1, ht.span()), "high_temperature"), 30.0f) &&
              approx(r_float(dispatch(d, 0x000A, 1, life.span()), "uptime"), 2.0f) &&
              is_write(encode(d, "temperature_offset", num(1.5)), 0x0402, 0x0210, 0x29, 15) &&
              is_write(encode(d, "humidity_offset", num(-5)), 0x0405, 0x0210, 0x29, 0xFFFB) &&
              w4_exposes(d, {"temperature_1", "temperature_2", "humidity_1", "humidity_2", "dew_point_1",
                             "dew_point_2", "air_enthalpy_1", "vpd_2", "temperature_offset_1",
                             "humidity_offset_2", "switching_temperature_sensor", "switching_humidity_sensor",
                             "high_temperature", "low_humidity", "enable_temperature", "uptime"}) &&
              has_expose(d, "tx_radio_power") == lr)) {
            std::printf("  %s\n", zm); check(false, "EFEKTA_TH_DUO_Max: per-probe readings/offsets, bare settings");
        }
    }
    // MS_V1_A: float32 derived values, kPa pressure, CO2 / light / climate controls.
    const PreparedDefinition& ms = def_for("EFEKTA_MS_V1_A", "EfektaLab");
    Report dew; dew.raw(0x0450, 0x39, {0x00, 0x00, 0x48, 0x41});    // 12.5
    Report vpd; vpd.raw(0x0461, 0x39, {0x00, 0x00, 0xA0, 0x3F});    // 1.25
    Report pr; pr.u16(0x0000, 0x29, 1013);
    Report lf; lf.raw(0x0310, 0x39, {0x00, 0x00, 0x20, 0x40});      // 2.5
    const DispatchResult rp = dispatch(ms, 0x0403, 1, pr.span());
    check(approx(r_float(dispatch(ms, 0x0402, 1, dew.span()), "dew_point"), 12.5f) &&
              approx(r_float(dispatch(ms, 0x0403, 1, vpd.span()), "vpd"), 1.25f) &&
              approx(r_float(rp, "pressure"), 101.3f) &&
              approx(r_float(dispatch(ms, 0x0400, 1, lf.span()), "lux_factor"), 2.5f) &&
              approx(r_float(dispatch(ms, 0x000A, 1, life.span()), "lifetime"), 7200.0f),
          "EFEKTA_MS_V1_A: dew_point / vpd float32, pressure kPa, lux_factor read, lifetime");
    check(is_write(encode(ms, "reporting_interval", num(60)), 0x0000, 0x0201, 0x21, 60) &&
              is_write(encode(ms, "temperature_offset", num(1.5)), 0x0402, 0x0210, 0x29, 15) &&
              is_write(encode(ms, "high_temperature", num(25.5)), 0x0402, 0x0221, 0x29, 255) &&
              is_write(encode(ms, "high_humidity", num(80)), 0x0405, 0x0221, 0x21, 80) &&
              is_write(encode(ms, "forced_recalibration", flag(true)), 0x040D, 0x0202, 0x10, 1) &&
              is_write(encode(ms, "high_illuminance", num(500)), 0x0400, 0x0221, 0x21, 500) &&
              !encode(ms, "lux_factor", num(2)).ok && find_expose(ms, "lux_factor") &&
              find_expose(ms, "lux_factor")->access == Access::State,
          "EFEKTA_MS_V1_A: writes; lux_factor read-only (float32 write deferred)");
    check(w4_exposes(ms, {"co2", "temperature", "humidity", "illuminance", "pressure", "dew_point", "air_enthalpy",
                          "absolute_humidity", "vpd", "lifetime", "reporting_interval", "comparison_previous_data",
                          "temperature_offset", "humidity_offset", "forced_recalibration",
                          "manual_forced_recalibration", "automatic_self_calibration", "factory_reset_co2",
                          "invert_gas", "enable_co2_gas", "high_co2_gas", "low_co2_gas",
                          "invert_illuminance_control", "enable_illuminance_control", "high_illuminance",
                          "low_illuminance", "invert_temperature_control", "enable_temperature_control",
                          "high_temperature", "low_temperature", "invert_humidity_control",
                          "enable_humidity_control", "high_humidity", "low_humidity"}),
          "EFEKTA_MS_V1_A: exposes");
}

// N19 / N20 HEIMAN H1-E, L1-E.
void w4_heiman() {
    std::printf("W4 HEIMAN H1-E / L1-E\n");
    constexpr std::uint16_t kHeiman = 0x120B;
    const PreparedDefinition& h1 = def_for("H1-E", "HEIMAN");
    Report cmin(kHeiman); cmin.u16(0xF000, 0x29, 2150);
    Report disp(kHeiman); disp.u8(0xF002, 0x20, 1);
    Report hmax(kHeiman); hmax.u16(0xF001, 0x29, 6000);
    Report toff(kHeiman); toff.u16(0x100D, 0x29, 150);
    Report t; t.u16(0x0000, 0x29, 2150);
    check(approx(r_float(dispatch(h1, 0x0402, 1, cmin.span()), "comfort_temperature_min"), 21.5f) &&
              r_str(dispatch(h1, 0x0402, 1, disp.span()), "temperature_display_mode", "fahrenheit") &&
              approx(r_float(dispatch(h1, 0x0405, 2, hmax.span()), "comfort_humidity_max"), 60.0f) &&
              approx(r_float(dispatch(h1, 0xFC90, 1, toff.span()), "temperature_offset"), 1.5f) &&
              approx(r_float(dispatch(h1, 0x0402, 1, t.span()), "temperature"), 21.5f),
          "H1-E: comfort zone (mfg 0x120B), display mode, offsets, temperature");
    check(is_write(encode(h1, "temperature_offset", num(1.5)), 0xFC90, 0x100D, 0x29, 150, kHeiman) &&
              is_write(encode(h1, "comfort_temperature_min", num(18)), 0x0402, 0xF000, 0x29, 1800, kHeiman) &&
              is_write(encode(h1, "comfort_humidity_max", num(70)), 0x0405, 0xF001, 0x29, 7000, kHeiman) &&
              is_write(encode(h1, "temperature_display_mode", str("fahrenheit")), 0x0402, 0xF002, 0x20, 1, kHeiman),
          "H1-E: writes carry the Heiman manufacturer code");
    check(has_bind(h1, 1, 0x0001) && has_bind(h1, 1, 0x0402) && has_bind(h1, 1, 0xFC90) && has_bind(h1, 2, 0x0405) &&
              has_report(h1, 1, 0x0001, 0x0021) &&
              w4_exposes(h1, {"battery", "temperature", "humidity", "comfort_temperature_min",
                              "comfort_temperature_max", "comfort_humidity_min", "comfort_humidity_max",
                              "temperature_display_mode", "temperature_offset", "humidity_offset",
                              "reported_packages", "rejoin_count", "reboot_count"}),
          "H1-E: binds, battery reporting, exposes");
    const PreparedDefinition& l1 = def_for("L1-E", "HEIMAN");
    Report rb(kHeiman); rb.u16(0x0019, 0x21, 3);
    check(r_bool(w4_zone(l1, 0x0001), "water_leak", true) &&
              approx(r_float(dispatch(l1, 0xFC90, 1, rb.span()), "reboot_count"), 3.0f) &&
              is_write(encode(l1, "alarm_indicator", flag(true)), 0xFC90, 0x1004, 0x20, 1, kHeiman) &&
              has_bind(l1, 1, 0xFC90) &&
              w4_exposes(l1, {"battery", "water_leak", "battery_low", "alarm_indicator", "reported_packages",
                              "rejoin_count", "reboot_count"}),
          "L1-E: water_leak, alarm_indicator, counters");
}

// N26 / N27 Legrand (Netatmo) sensors: battery % from voltage on z2m's 3V_2100 curve.
void w4_legrand() {
    std::printf("W4 Legrand 069062 / CB0450\n");
    const PreparedDefinition& c = def_for(" MGSC - Contact Sensor", "Legrand");
    Report one; one.u8(0x0055, 0x10, 1);
    Report zero; zero.u8(0x0055, 0x10, 0);
    Report v29; v29.u8(0x0020, 0x20, 29);
    const DispatchResult b = dispatch(c, 0x0001, 1, v29.span());
    check(r_bool(dispatch(c, 0x000F, 1, one.span()), "contact", false) &&
              r_bool(dispatch(c, 0x000F, 1, zero.span()), "contact", true) &&
              approx(r_float(b, "voltage"), 2900.0f) && approx(r_float(b, "battery"), 42.0f) &&
              has_report(c, 1, 0x000F, 0x0055) && w4_exposes(c, {"contact", "battery", "voltage"}),
          "069062: contact inverted, 2.9 V -> 42 % (3V_2100)");
    const PreparedDefinition& s = def_for(" MGSI - Indoor Sensor", "Legrand");
    Report v27; v27.u8(0x0020, 0x20, 27);
    Report v21; v21.u8(0x0020, 0x20, 20);
    Report v31; v31.u8(0x0020, 0x20, 31);
    Report t; t.u16(0x0000, 0x29, 2150);
    check(approx(r_float(dispatch(s, 0x0001, 1, v27.span()), "battery"), 16.0f) &&
              approx(r_float(dispatch(s, 0x0001, 1, v21.span()), "battery"), 0.0f) &&
              approx(r_float(dispatch(s, 0x0001, 1, v31.span()), "battery"), 100.0f) &&
              approx(r_float(dispatch(s, 0x0402, 1, t.span()), "temperature"), 21.5f) &&
              has_report(s, 1, 0x0402, 0x0000) && has_report(s, 1, 0x0405, 0x0000) &&
              w4_exposes(s, {"temperature", "humidity", "battery", "voltage"}),
          "CB0450: temperature / humidity, battery 2.7 V -> 16 %, 2.0 V -> 0 %, 3.1 V -> 100 %");
}

// N37 / N38 / X13 plugs.
void w4_plugs() {
    std::printf("W4 plugs (RST-2GCCZG, CCM-300-WZ, SR-ZG9021A)\n");
    Report on; on.u8(0x0000, 0x10, 1);
    Report ap; ap.u16(0x050B, 0x29, 100);
    Report rv; rv.u16(0x0505, 0x21, 230);
    const PreparedDefinition& r = def_for("RST-2GCCZG", "Repenic");
    check(w4_has(dispatch(r, 0x0006, 2, on.span()), "state_l2") &&
              w4_has(dispatch(r, 0x0B04, 1, ap.span()), "power_l1") &&
              w4_has(dispatch(r, 0x0B04, 2, rv.span()), "voltage") &&
              w4_exposes(r, {"state_l1", "state_l2", "power_on_behavior_l1", "power_on_behavior_l2", "power_l1",
                             "power_l2", "current_l1", "current_l2", "energy_l1", "energy_l2", "voltage"}) &&
              is_write(encode(r, "power_on_behavior", str("on")), 0x0006, 0x4003, 0x30, 1),
          "RST-2GCCZG: l1/l2 state, metering per endpoint, voltage global");
    const PreparedDefinition& c = def_for("CCM-300-WZ", "ShinaSystem");
    Report dem; dem.raw(0x0400, 0x2A, {0x64, 0x00, 0x00});
    check(w4_has(dispatch(c, 0x0702, 1, dem.span()), "power") && encode(c, "state", str("ON")).ok &&
              w4_exposes(c, {"state", "power", "energy"}) && !has_expose(c, "power_on_behavior") &&
              !has_expose(c, "voltage"),
          "CCM-300-WZ: on/off + seMetering only (no power_on_behavior)");
    const PreparedDefinition& s = def_for("HK-LN-SOCKET-A", "Sunricher");
    Report t; t.u16(0x0000, 0x29, 2150);
    check(approx(r_float(dispatch(s, 0x0402, 1, t.span()), "temperature"), 21.5f) &&
              w4_has(dispatch(s, 0x0B04, 1, ap.span()), "power") &&
              w4_exposes(s, {"state", "power_on_behavior", "power", "energy", "voltage", "current", "temperature"}) &&
              s.endpoint_map_count == 0,
          "SR-ZG9021A: plug + metering + temperature, single endpoint");
}

// N39-N41 Slacky-DIY open-source thermostats; genAlarms gets a cluster label.
void w4_os_thermostat() {
    std::printf("W4 Slacky-DIY OS_Thermostat\n");
    const PreparedDefinition& r01 = def_for("OS_Thermostat_r01", "Slacky-DIY");
    const PreparedDefinition& rk1 = def_for("OS_Thermostat_rK1", "Slacky-DIY");
    const PreparedDefinition& r0b = def_for("OS_Thermostat_r0b", "Slacky-DIY");
    Report t; t.u16(0x0000, 0x29, 2150);
    Report su; su.u8(0xF000, 0x30, 1);
    Report pom; pom.u8(0x0025, 0x18, 4);
    Report lvl; lvl.u8(0x0000, 0x20, 5);
    Report ac; ac.u16(0x0000, 0x21, 2);
    Report on; on.u8(0x0000, 0x10, 1);
    Report rs; rs.u16(0x0029, 0x19, 1);
    for (const PreparedDefinition* d : {&r01, &rk1, &r0b}) {
        const DispatchResult lt = dispatch(*d, 0x0201, 1, t.span());
        if (!(approx(r_float(lt, "local_temperature"), 21.5f) && !w4_has(lt, "local_temperature_1") &&
              r_str(dispatch(*d, 0x0201, 1, su.span()), "sensor_used", "out") &&
              r_str(dispatch(*d, 0x0201, 1, rs.span()), "running_state", "heat") &&
              approx(r_float(dispatch(*d, 0x0008, 2, lvl.span()), "brightness_2"), 5.0f) &&
              is_write(encode(*d, "occupied_heating_setpoint", num(21.5)), 0x0201, 0x0012, 0x29, 2150) &&
              is_write(encode(*d, "keypad_lockout", str("lock_full")), 0x0204, 0x0001, 0x30, 2) &&
              is_write(encode(*d, "dead_band", num(1.5)), 0x0201, 0x0019, 0x28, 15) &&
              is_write(encode(*d, "external_temperature_calibration", num(-1.5)), 0x0201, 0xF00C, 0x28, 0xF1) &&
              is_write(encode(*d, "local_temperature_calibration", num(1.5)), 0x0201, 0x0010, 0x28, 15) &&
              is_write(encode(*d, "min_heat_setpoint_limit", num(10)), 0x0201, 0x0015, 0x29, 1000) &&
              is_write(encode(*d, "programming_operation_mode", str("schedule")), 0x0201, 0x0025, 0x18, 1) &&
              encode(*d, "brightness", num(5)).cluster == 0x0008 &&
              w4_exposes(*d, {"local_temperature", "current_heating_setpoint", "system_mode", "running_state",
                              "programming_operation_mode", "local_temperature_calibration",
                              "min_heat_setpoint_limit", "max_heat_setpoint_limit", "outdoor_temperature",
                              "keypad_lockout", "sensor_used", "dead_band", "external_temperature_calibration",
                              "brightness_1", "brightness_2"}))) {
            std::printf("  %s\n", d->model ? d->model : "?");
            check(false, "OS_Thermostat: thermostat keys bare, brightness per endpoint, writes");
        }
    }
    check(r_str(dispatch(r01, 0x0201, 1, pom.span()), "programming_operation_mode", "eco") &&
              is_enum(r01, "programming_operation_mode", 4) && is_enum(r0b, "programming_operation_mode", 2) &&
              !w4_has(dispatch(r0b, 0x0201, 1, pom.span()), "programming_operation_mode"),
          "OS_Thermostat: r01 modes setpoint/schedule/eco/schedule_with_eco, r0b setpoint/schedule");
    const DispatchResult a = dispatch(r01, 0x0009, 1, ac.span());
    const char* alarms = cluster_id_to_name(0x0009);
    check(alarms && std::strcmp(alarms, "genAlarms") == 0 && approx(r_float(a, "alarm_count"), 2.0f) &&
              !w4_has(a, "local_temperature") && has_expose(r01, "alarm_count") && has_expose(rk1, "alarm_count") &&
              !has_expose(r0b, "alarm_count"),
          "genAlarms 0x0009 labelled: alarm_count only (r01 / rK1), no thermostat fail-open");
    check(w4_has(dispatch(rk1, 0x0006, 2, on.span()), "state_2") && w4_exposes(rk1, {"state_1", "state_2"}) &&
              !has_expose(r01, "state_1") && encode(rk1, "state", str("ON")).ok,
          "OS_Thermostat_rK1: relay state_1 / state_2");
}

// N42 SONOFF CAM-Router: router only, mains powered.
void w4_sonoff_cam_router() {
    std::printf("W4 SONOFF CAM-Router\n");
    const PreparedDefinition& d = def_for("CAM-Router", "SONOFF");
    check(d.power_source_override == 0x01 && d.from_zigbee_count == 0 && d.to_zigbee_count == 0,
          "CAM-Router: forced mains power source, no converters");
}

// ── Wave 5: new Tuya-DP devices, the medium Tuya items and the W1 leftovers ──

// A context with a one-device runtime store, for the scratch-backed converters (rule 6).
struct W5Store {
    RuntimeStore<1> store{};
    RuntimeContext ctx{};
    W5Store() { ctx.store = &store; ctx.store_get = &RuntimeStore<1>::get; ctx.device_index = 0; }
};
// One datapoint through the def's DP map, with the caller's context.
Out w5_dp(const PreparedDefinition& def, RuntimeContext& ctx, std::uint8_t dp, std::uint8_t type,
          std::initializer_list<std::uint8_t> bytes) {
    Out out{};
    const auto* map = map_of(def);
    if (!map) return out;
    const std::vector<std::uint8_t> b(bytes);
    FzConverter cvt = tuya::kFzTuyaDatapoints;
    cvt.user_config = map;
    const TuyaDpRecord rec{dp, type, std::span<const std::uint8_t>(b.data(), b.size())};
    DecodedMessage msg{};
    tuya::fz_tuya_datapoints(std::span<const TuyaDpRecord>(&rec, 1), msg, cvt, def, ctx, out);
    return out;
}
Out w5_num(const PreparedDefinition& d, RuntimeContext& ctx, std::uint8_t dp, std::int32_t v) {
    const auto u = static_cast<std::uint32_t>(v);
    return w5_dp(d, ctx, dp, 0x02, {std::uint8_t(u >> 24), std::uint8_t(u >> 16), std::uint8_t(u >> 8), std::uint8_t(u)});
}
// The runtime's own tz walk (the first converter that accepts the key wins), with the caller's context.
Encoded w5_enc(const PreparedDefinition& def, RuntimeContext& ctx, const char* key, const Value& v) {
    Encoded e{};
    std::uint8_t buf[96] = {};
    const TzDispatchResult r = dispatch_to_zigbee(def, key, v, ctx, std::span<std::uint8_t>(buf, sizeof(buf)));
    if (!r.ok || !r.frame_size) return e;
    e.ok = true; e.cluster = r.cluster_id;
    e.frame.assign(buf, buf + r.frame_size);
    return e;
}
bool w5_empty(const Out& p) { return p.count == 0; }
std::uint16_t w5_u16(const Encoded& e, std::size_t at) {
    return e.frame.size() > at + 1 ? std::uint16_t(e.frame[at] | (e.frame[at + 1] << 8)) : 0xFFFF;
}
bool w5_enum(const PreparedDefinition& d, const char* name, std::initializer_list<const char*> opts) {
    const Expose* x = find_expose(d, name);
    if (!x || x->type != ExposeType::Enum || x->enum_count != opts.size()) return false;
    for (const char* o : opts) if (!has_option(x, o)) return false;
    return true;
}

// N18 ENGO EREL-16ZB: Pass 2 took it to the 2-gang TS0002 def.
void w5_erel_16zb() {
    std::printf("W5 ENGO EREL-16ZB\n");
    resolves({"TS0002", "_TZ3218_sfjr4fnz", "EREL-16ZB"});
    const PreparedDefinition& d = def_for("TS0002", "_TZ3218_sfjr4fnz");
    check(d.vendor && std::strcmp(d.vendor, "ENGO") == 0 &&
          w4_exposes(d, {"state", "countdown", "power_on_behavior", "switch_type", "indicator_mode"}),
          "EREL-16ZB vendor + exposes");
    check(is_write(encode(d, "power_on_behavior", str("previous")), 0xE001, 0xD010, 0x30, 2) &&
          is_write(encode(d, "indicator_mode", str("on/off")), 0x0006, 0x8001, 0x30, 2) &&
          is_write(encode(d, "switch_type", str("momentary")), 0xE001, 0xD030, 0x30, 2),
          "EREL-16ZB power_on_behavior 0xD010, indicator_mode 0x8001, switch_type 0xD030");
    Report off; off.u16(0x4002, 0x21, 300);
    check(r_float(dispatch(d, 0x0006, 1, off.span()), "countdown") == 300.0f, "EREL-16ZB offWaitTime -> countdown");
    check(d.config_steps_count > 0 && d.bindings_count == 1 && d.bindings[0].cluster_id == 0x0006,
          "EREL-16ZB magic packet + genOnOff bind");
}

// N21-N23 HOBEIAN ZG-107Z / ZG-307Z / ZG-807ZP.
void w5_hobeian_x07() {
    std::printf("W5 HOBEIAN ZG-107Z / ZG-307Z / ZG-807ZP\n");
    resolves({"ZG-107Z", "HOBEIAN", "ZG-107Z"});
    resolves({"ZG-307Z", "HOBEIAN", "ZG-307Z"});
    resolves({"ZG-807ZP", "HOBEIAN", "ZG-807ZP"});
    const PreparedDefinition& t = def_for("ZG-107Z", "HOBEIAN");
    check(approx(float_of(dp_num(t, 104, 1234), "tof_distance"), 1.234f, 0.0005f) &&
          str_is(dp_num(t, 1, 1), "fill_state", "low") && str_is(dp_enum(t, 1, 2), "fill_state", "high"),
          "ZG-107Z DP104 /1000, DP1 fill_state (value or enum DP)");
    check(is_dp(encode(t, "distance_measurement", str("measurement")), 105, 0x02, 0) &&
          is_dp(encode(t, "installation_height", num(2.5)), 19, 0x02, 2500) &&
          is_dp(encode(t, "distance_calibration", num(-0.5)), 107, 0x02, 0xFFFFFE0Cu),
          "ZG-107Z writes: DP105 measurement, DP19 /1000, DP107 signed /1000");
    check(w4_exposes(t, {"tof_distance", "fill_percent", "fill_state", "online_mode", "upload_threshold"}),
          "ZG-107Z exposes");
    const PreparedDefinition& b = def_for("ZG-307Z", "HOBEIAN");
    check(approx(float_of(dp_num(b, 1, 12345), "energy"), 123.45f) && float_of(dp_num(b, 111, 231), "voltage") == 231.0f &&
          approx(float_of(dp_num(b, 113, 1500), "current"), 1.5f) &&
          approx(float_of(dp_num(b, 32, 5000), "ac_frequency"), 50.0f), "ZG-307Z meter DPs");
    check(str_is(dp_num(b, 9, 1 << 10), "fault", "ov_vol") && str_is(dp_enum(b, 9, 4), "fault", "overload_alarm"),
          "ZG-307Z DP9 fault lookup (value or enum DP)");
    check(bool_is(dp_bool(b, 16, true), "state", true) &&
          approx(float_of(dp_num(b, 105, 630), "over_current_threshold"), 63.0f), "ZG-307Z DP16 state, DP105 /10");
    check(is_dp(encode(b, "over_current_threshold", num(32)), 105, 0x02, 320) &&
          is_dp(encode(b, "remote_mode", str("all")), 60, 0x02, 2) && str_is(dp_enum(b, 60, 1), "remote_mode", "panel_only") &&
          is_dp(encode(b, "charge_energy", num(10)), 14, 0x02, 1000),
          "ZG-307Z writes: threshold /10, remote_mode as a value DP, charge_energy /100");
    check(w4_exposes(b, {"fault", "relay_power_on_state", "maintenance_lock", "factory_reset", "leakage_current"}),
          "ZG-307Z exposes");
    const PreparedDefinition& r = def_for("ZG-807ZP", "HOBEIAN");
    check(r.from_zigbee_count == 0 && r.to_zigbee_count == 0 && r.vendor && std::strcmp(r.vendor, "HOBEIAN") == 0,
          "ZG-807ZP: USB router, no converters");
}

// N24 HomyCloud EPT-A30Z/GY-PL: system_mode_ac folds DP1 (power) and DP4 (mode).
void w5_homycloud() {
    std::printf("W5 HomyCloud EPT-A30Z/GY-PL\n");
    resolves({"TS0601", "_TZE200_urvgsb2x", "EPT-A30Z/GY-PL"});
    const PreparedDefinition& d = def_for("TS0601", "_TZE200_urvgsb2x");
    check(d.vendor && std::strcmp(d.vendor, "HomyCloud") == 0 && d.tuya_time_start == 1, "EPT-A30Z vendor + time 1970");
    W5Store st;
    check(str_is(w5_dp(d, st.ctx, 4, 0x04, {2}), "system_mode_ac", "heat") &&
          str_is(w5_dp(d, st.ctx, 1, 0x01, {0}), "system_mode_ac", "off") &&
          str_is(w5_dp(d, st.ctx, 1, 0x01, {1}), "system_mode_ac", "heat"),
          "EPT-A30Z system_mode_ac from DP1 power + DP4 mode");
    W5Store fresh;
    check(str_is(w5_dp(d, fresh.ctx, 1, 0x01, {1}), "system_mode_ac", "cool"), "EPT-A30Z mode not yet reported -> cool");
    const Encoded on = encode(d, "system_mode_ac", str("dry"));
    check(on.ok && on.cluster == 0xEF00 && on.frame.size() == 15 && on.frame[5] == 1 && on.frame[6] == 0x01 &&
          on.frame[9] == 1 && on.frame[10] == 4 && on.frame[11] == 0x04 && on.frame[14] == 3,
          "EPT-A30Z system_mode_ac dry -> DP1 true + DP4 enum 3, one frame");
    const Encoded off = encode(d, "system_mode_ac", str("off"));
    check(is_dp(off, 1, 0x01, 0) && off.frame.size() == 10, "EPT-A30Z off -> DP1 false only");
    const Out t = dp_num(d, 3, 215);
    check(approx(float_of(t, "local_temperature_ac"), 21.5f) && approx(float_of(t, "local_temperature_floor"), 21.5f),
          "EPT-A30Z DP3 -> both local temperatures");
    check(str_is(dp_bool(d, 108, true), "system_mode_floor", "heat") &&
          is_dp(encode(d, "system_mode_floor", str("off")), 108, 0x01, 0) &&
          is_dp(encode(d, "fan_mode_ac", str("auto")), 5, 0x04, 3) &&
          is_dp(encode(d, "current_heating_setpoint_ac", num(22.5)), 2, 0x02, 225),
          "EPT-A30Z floor mode, fan mode, AC setpoint");
    check(str_is(dp_enum(d, 210, 1), "action", "screen_wake") && str_is(dp_num(d, 210, 1), "action", "screen_wake"),
          "EPT-A30Z DP210 screen_wake");
    check(w4_exposes(d, {"system_mode_ac", "fan_mode_ac", "current_heating_setpoint_floor", "state_fresh_air",
                         "backlight_timeout", "system_config"}), "EPT-A30Z flat exposes");
}

// N25 KnockautX WTFHA025.
void w5_knockautx() {
    std::printf("W5 KnockautX WTFHA025\n");
    resolves({"TS0601", "_TZE200_kafooqvr", "WTFHA025"});
    const PreparedDefinition& d = def_for("TS0601", "_TZE200_kafooqvr");
    check(d.tuya_time_start == 1 && approx(float_of(dp_num(d, 127, 215), "local_temperature"), 21.5f) &&
          str_is(dp_enum(d, 128, 1), "system_mode", "auto") &&
          approx(float_of(dp_num(d, 110, 15), "deadzone_temperature"), 1.5f), "WTFHA025 decode");
    check(is_dp(encode(d, "current_heating_setpoint", num(22.5)), 126, 0x02, 225) &&
          is_dp(encode(d, "system_mode", str("heat")), 128, 0x04, 0) &&
          is_dp(encode(d, "local_temperature_calibration", num(-2)), 109, 0x02, 0xFFFFFFECu) &&
          is_dp(encode(d, "auto_heating_setpoint", num(18)), 123, 0x02, 180), "WTFHA025 writes");
}

// N31 MoveSmart MS-JT-63.
void w5_movesmart() {
    std::printf("W5 MoveSmart MS-JT-63\n");
    resolves({"TS0601", "_TZE204_lnsk1ead", "MS-JT-63"});
    const PreparedDefinition& d = def_for("TS0601", "_TZE204_lnsk1ead");
    const std::uint8_t ph[] = {0x09, 0x01, 0x01, 0x86, 0xA0, 0x00, 0x13, 0x88};
    const Out m = run_dp(d, {6, 0x00, std::span<const std::uint8_t>(ph, 8)});
    check(approx(float_of(m, "voltage"), 230.5f) && approx(float_of(m, "current"), 100.0f) &&
          float_of(m, "power") == 5000.0f, "MS-JT-63 DP6 phaseVariant3 (24-bit current)");
    check(approx(float_of(dp_num(d, 1, 12345), "energy"), 123.45f) && w5_empty(dp_num(d, 3, 7)) &&
          w5_empty(dp_num(d, 4, 7)), "MS-JT-63 DP1 energy, DP3 / DP4 ignored");
    check(str_is(dp_num(d, 10, 4), "fault", "ov_vol") && str_is(dp_enum(d, 10, 2), "fault", "unbalance_alarm"),
          "MS-JT-63 DP10 fault lookup (value or enum DP)");
    const std::uint8_t id[] = {0x12, 0x34, 0x56, 0x78};
    const Out mid = run_dp(d, {18, 0x00, std::span<const std::uint8_t>(id, 4)});
    const Value* v = mid.find("meter_id");
    check(v && v->type == ValueType::Int && v->i == 0x12345678, "MS-JT-63 DP18 meter_id u32 BE, exact");
    check(str_is(dp_num(d, 23, 2), "power_outage_memory", "restore") &&
          is_dp(encode(d, "power_outage_memory", str("off")), 23, 0x02, 1) &&
          is_dp(encode(d, "relay_power_on_state", str("Restore")), 134, 0x02, 2) &&
          str_is(dp_enum(d, 127, 1), "status", "1") && bool_is(dp_bool(d, 104, true), "recover_enable", true) &&
          is_dp(encode(d, "leak_delay", num(30)), 107, 0x02, 30), "MS-JT-63 settings");
    const Expose* f = find_expose(d, "fault");
    check(f && has_option(f, "meter_hardware_alarm") && has_option(f, "ov_cr"), "MS-JT-63 fault lists the lookup labels");
}

// N32 Nova Digital MS-TRI-ZB.
void w5_ms_tri_zb() {
    std::printf("W5 Nova Digital MS-TRI-ZB\n");
    resolves({"TS0601", "_TZE20C1000000_9segdjw4", "MS-TRI-ZB"});
    const PreparedDefinition& d = def_for("TS0601", "_TZE20C1000000_9segdjw4");
    check(approx(float_of(dp_num(d, 105, 1234), "power_l1"), 123.4f) &&
          approx(float_of(dp_num(d, 103, 2500), "current_l2"), 2.5f) &&
          approx(float_of(dp_num(d, 61, 4321), "produced_energy_l3"), 43.21f) &&
          float_of(dp_num(d, 108, 95), "power_factor_l1") == 95.0f &&
          approx(float_of(dp_num(d, 131, 255), "temperature"), 25.5f) &&
          bool_is(dp_bool(d, 114, true), "power_alarm_l1", true), "MS-TRI-ZB per-phase DPs");
    check(is_dp(encode(d, "power_setting_l2", num(1500)), 112, 0x02, 1500), "MS-TRI-ZB power_setting_l2 -> DP112");
    check(w4_exposes(d, {"state", "produced_energy", "energy_l1", "power_setting_l3", "power_alarm_l2"}), "MS-TRI-ZB exposes");
}

// N43 Sygonix SY-6872860.
void w5_sygonix() {
    std::printf("W5 Sygonix SY-6872860\n");
    resolves({"TS0601", "_TZE284_hva0ao7p", "SY-6872860"});
    const PreparedDefinition& d = def_for("TS0601", "_TZE284_hva0ao7p");
    const Out s = dp_enum(d, 1, 2);
    check(str_is(s, "motor_state", "closing") && !s.find("state"), "SY-6872860 DP1 -> motor_state only");
    check(is_dp(encode(d, "state", str("CLOSE")), 1, 0x04, 2) && is_dp(encode(d, "state", str("CONTINUE")), 1, 0x04, 3) &&
          is_dp(encode(d, "position", num(40)), 2, 0x02, 40) && w5_empty(dp_num(d, 2, 40)),
          "SY-6872860 state -> DP1 coverAction, position -> DP2 (write-only)");
    check(float_of(dp_num(d, 3, 0), "position") == 0.0f && str_is(dp_num(d, 3, 0), "state", "CLOSE") &&
          str_is(dp_num(d, 3, 55), "state", "OPEN"), "SY-6872860 DP3 -> position + state");
    check(str_is(dp_enum(d, 5, 1), "motor_direction", "reversed") && is_dp(encode(d, "cover_limit", str("down")), 16, 0x04, 1) &&
          float_of(dp_num(d, 10, 12000), "travel_time") == 12000.0f, "SY-6872860 direction, limit, travel time");
    W5Store st;
    const bool refused_before = !w5_enc(d, st.ctx, "goto_favorite", str("recall")).ok;
    check(refused_before && float_of(w5_num(d, st.ctx, 19, 35), "favorite_position") == 35.0f &&
          is_dp(w5_enc(d, st.ctx, "goto_favorite", str("recall")), 2, 0x02, 35),
          "goto_favorite refused until DP19 is reported, then DP2 = reported DP19");
    check(w5_enc(d, st.ctx, "motor_direction", str("normal")).ok &&
          !w5_enc(d, st.ctx, "goto_favorite", str("recall")).ok, "a direction write forgets the favorite");
}

// N44 Nova Digital SWDZ-1-B, and TO-DM-W/B DP2 through the same affine converter.
void w5_nova_dimmers() {
    std::printf("W5 Nova Digital SWDZ-1-B / TO-DM-W/B brightness\n");
    resolves({"TS0601", "_TZE28C1000000_1co7rppm", "SWDZ-1-B"});
    for (const char* m : {"_TZE28C1000000_1co7rppm", "_TZE284_5yah8qx4"}) {
        const PreparedDefinition& d = def_for("TS0601", m);
        if (!(float_of(dp_num(d, 2, 1000), "brightness") == 254.0f && float_of(dp_num(d, 2, 10), "brightness") == 0.0f &&
              float_of(dp_num(d, 2, 505), "brightness") == 127.0f &&
              is_dp(encode(d, "brightness", num(254)), 2, 0x02, 1000) &&
              is_dp(encode(d, "brightness", num(127)), 2, 0x02, 505) && has_expose(d, "brightness"))) {
            std::printf("  %s\n", m); check(false, "DP2 brightness 10..1000 <-> 0..254");
        }
    }
    const PreparedDefinition& s = def_for("TS0601", "_TZE28C1000000_1co7rppm");
    check(s.tuya_time_start == 1 && !has_expose(s, "indicator_mode") && !has_expose(s, "backlight_switch") &&
          str_is(dp_enum(s, 4, 2), "light_type", "halogen"), "SWDZ-1-B: TO-DM-W/B without DP21 / DP26");
}

// N45 EyZEE TS011F-GPO: its own def; DP1 / DP2 keys stay bare through the skip list.
void w5_ts011f_gpo() {
    std::printf("W5 TS011F-GPO\n");
    resolves({"TS011F", "_TZ3000_6ycqll7a", "TS011F-GPO"});
    const PreparedDefinition& d = def_for("TS011F", "_TZ3000_6ycqll7a");
    // DP1 through the dispatcher (endpoint 1 = "right"), so the suffix pass runs.
    DecodedMessage msg{};
    msg.family = FrameFamily::TuyaDp; msg.type = MessageType::Command; msg.cluster = "manuSpecificTuya";
    msg.direction = Direction::ServerToClient; msg.command_id = 0x02; msg.src_endpoint = 1; msg.dst_endpoint = 1;
    InboundApsFrame raw{}; raw.cluster_id = 0xEF00; raw.src_endpoint = 1; raw.dst_endpoint = 1; raw.linkquality = 0xC8;
    const std::uint8_t one[] = {1};
    const TuyaDpRecord rec{1, 0x01, std::span<const std::uint8_t>(one, 1)};
    const DispatchResult dp1 = dispatch_from_zigbee(msg, std::span<const TuyaDpRecord>(&rec, 1), d, raw, test_ctx());
    check(r_bool(dp1, "state_left", true) && !w4_has(dp1, "state_left_right"), "GPO DP1 -> state_left (no double suffix)");
    Report on; on.u8(0x0000, 0x10, 1);
    check(r_bool(dispatch(d, 0x0006, 2, on.span()), "state_left", true) &&
          r_bool(dispatch(d, 0x0006, 1, on.span()), "state_right", true), "GPO genOnOff EP2 left / EP1 right");
    Report pom; pom.u8(0x8002, 0x30, 2).u8(0x8001, 0x30, 3);
    const DispatchResult cfg = dispatch(d, 0x0006, 1, pom.span());
    check(r_str(cfg, "power_outage_memory", "restore") && r_str(cfg, "indicator_mode", "on"), "GPO settings stay bare");
    check(is_write(encode(d, "power_outage_memory", str("off")), 0x0006, 0x8002, 0x30, 0) &&
          is_write(encode(d, "indicator_mode", str("on/off")), 0x0006, 0x8001, 0x30, 2),
          "GPO power_outage_memory / indicator_mode writes");
    check(d.config_steps_count > 0 &&
          w4_exposes(d, {"state_left", "state_right", "power_outage_memory", "indicator_mode", "child_lock"}),
          "GPO magic packet + exposes");
}

// N46 / N47: two more TS0601 defs in existing files.
void w5_tuya_new_ts0601() {
    std::printf("W5 TS0601_air_quality_sensor_3 / TS0601_floor_thermostat_jrtvxwvy\n");
    resolves({"TS0601", "_TZE204_vw5ufrvc", "TS0601_air_quality_sensor_3"});
    const PreparedDefinition& a = def_for("TS0601", "_TZE204_vw5ufrvc");
    check(float_of(dp_num(a, 19, 45), "humidity") == 45.0f && approx(float_of(dp_num(a, 18, 215), "temperature"), 21.5f) &&
          float_of(dp_num(a, 2, 600), "co2") == 600.0f && a.config_steps_count > 0,
          "air_quality_sensor_3 DPs (humidity raw)");
    resolves({"TS0601", "_TZE204_jrtvxwvy", "TS0601_floor_thermostat_jrtvxwvy"});
    const PreparedDefinition& f = def_for("TS0601", "_TZE204_jrtvxwvy");
    check(f.tuya_time_start == 2 && str_is(dp_bool(f, 1, true), "system_mode", "heat") &&
          is_dp(encode(f, "system_mode", str("off")), 1, 0x01, 0) && str_is(dp_enum(f, 2, 1), "preset", "program") &&
          str_is(dp_enum(f, 3, 1), "running_state", "heat") &&
          approx(float_of(dp_num(f, 24, 198), "local_temperature"), 19.8f) &&
          float_of(dp_num(f, 27, -3), "local_temperature_calibration") == -3.0f &&
          bool_is(dp_bool(f, 40, true), "child_lock", true) && str_is(dp_enum(f, 43, 2), "sensor", "both") &&
          is_dp(encode(f, "sensor", str("external")), 43, 0x04, 1), "floor_thermostat_jrtvxwvy DPs");
}

// N48 / 119 Skydance WZ5_dim_2: led_control per key, the colour mode kept in scratch.
void w5_wz5_dim_2() {
    std::printf("W5 Skydance WZ5_dim_2\n");
    resolves({"TS0505B", "_TZB210_3zfp8mki", "WZ5_dim_2"});
    const PreparedDefinition& d = def_for("TS0505B", "_TZB210_3zfp8mki");
    W5Store st;
    const Encoded lvl = w5_enc(d, st.ctx, "brightness", num(100));
    check(lvl.ok && lvl.cluster == 0x0008 && lvl.frame.size() == 8 && lvl.frame[2] == 0x00 && lvl.frame[3] == 100,
          "WZ5_dim_2 white mode: brightness -> moveToLevel");
    const Encoded hs = w5_enc(d, st.ctx, "color_hs", str("120,50"));
    check(hs.ok && hs.cluster == 0x0300 && hs.frame[2] == 0xE1 && w5_u16(hs, 3) == 120 && w5_u16(hs, 5) == 500 &&
          w5_u16(hs, 7) == 394, "WZ5_dim_2 colour -> 0xE1 hue / saturation / brightness (0..1000)");
    const Encoded hb = w5_enc(d, st.ctx, "brightness", num(200));
    check(hb.ok && hb.cluster == 0x0300 && hb.frame[2] == 0xE1 && w5_u16(hb, 3) == 120 && w5_u16(hb, 7) == 787,
          "WZ5_dim_2 colour mode: brightness -> 0xE1");
    const Encoded ct = w5_enc(d, st.ctx, "color_temp", num(300));
    const Encoded wb = w5_enc(d, st.ctx, "brightness", num(50));
    check(ct.ok && ct.cluster == 0x0300 && ct.frame[2] == 0x0A && w5_u16(ct, 3) == 300 &&
          wb.cluster == 0x0008 && wb.frame.size() == 8 && wb.frame[2] == 0x00 && wb.frame[3] == 50,
          "WZ5_dim_2 color_temp -> moveToColorTemp, then brightness -> moveToLevel again");
    check(w4_exposes(d, {"state", "brightness", "color_temp", "color_hs", "do_not_disturb"}) &&
          !has_expose(d, "power_on_behavior"), "WZ5_dim_2 exposes");
}

// 72 / #4 / #5: ZG-205Z/A rebuilt on its real fingerprints, ZG-205ZL's alternates.
void w5_zg_205() {
    std::printf("W5 ZG-205Z/A + ZG-205ZL fingerprints\n");
    for (const Want& w : {Want{"TS0225", "_TZE200_2aaelwxk", "ZG-205Z/A"}, Want{"TS0225", "_TZE200_crq3r3la", "ZG-205Z/A"},
                          Want{"TS0225", "_TZD200_sjq0qok6", "ZG-205Z/A"}, Want{"TS0225", "_TZD200_1a9lu9iy", "ZG-205Z/A"},
                          Want{"CK-BL702-MWS-01(7016)", "HOBEIAN", "ZG-205Z/A"},
                          Want{"CK-BL702-MWS-01(7016)", "_TZE200_crq3r3la", "ZG-205Z/A"},
                          Want{"ZG-205Z/A", "HOBEIAN", "ZG-205Z/A"}, Want{"HS205Z/A", "HYSYIOT", "ZG-205Z/A"},
                          Want{"HS205Z", "", "ZG-205Z/A"},
                          Want{"TS0225", "_TZE200_hl0ss9oa", "ZG-205ZL"}, Want{"TS0225", "_TZE200_y4mdop0b", "ZG-205ZL"},
                          Want{"CK-BL702-MWS-01(7016)", "ZGAF-205L", "ZG-205ZL"}})
        resolves(w);
    const PreparedDefinition* old = find_definition("TS0601", "_TZE200_crq3r3la", all());
    check(!old || std::strcmp(old->model, "ZG-205Z/A") != 0, "TS0601 _TZE200_crq3r3la no longer claims ZG-205Z/A");
    const PreparedDefinition& d = def_for("TS0225", "_TZD200_sjq0qok6");
    check(str_is(dp_enum(d, 101, 3), "motion_state", "small") && is_dp(encode(d, "fading_time", num(30)), 102, 0x02, 30) &&
          is_dp(encode(d, "large_motion_detection_distance", num(4.5)), 4, 0x02, 450) &&
          w4_exposes(d, {"presence", "motion_state", "indicator", "minimum_range"}) && has_wl(d, "HYSYIOT", "HS205Z/A"),
          "ZG-205Z/A DP101 motion_state, writable settings, exposes, white label");
    check(str_is(dp_enum(def_for("TS0225", "_TZE200_hl0ss9oa"), 11, 3), "motion_state", "static"),
          "ZG-205ZL twin shares the DP map");
}

// 101b TS0301 dual rail: control / set DPs write-only; positions only from DP102 / DP3, <= 100.
void w5_dual_rail() {
    std::printf("W5 TS0301_dual_rail\n");
    const PreparedDefinition& d = def_for("TS0301", "_TZE210_inpjmc0h");
    check(w5_empty(dp_enum(d, 109, 1)) && w5_empty(dp_num(d, 101, 30)) && w5_empty(dp_enum(d, 1, 0)) &&
          w5_empty(dp_num(d, 2, 50)) &&
          is_dp(encode(d, "position_bottom", num(30)), 101, 0x02, 70) && is_dp(encode(d, "position_top", num(30)), 2, 0x02, 30) &&
          is_dp(encode(d, "state_top", str("OPEN")), 1, 0x04, 1) && is_dp(encode(d, "state_bottom", str("STOP")), 109, 0x04, 2),
          "dual rail: DP109 / DP101 / DP1 / DP2 write-only, writes unchanged");
    const Out b = dp_num(d, 102, 30), c = dp_num(d, 102, 100), t = dp_num(d, 3, 0);
    check(float_of(b, "position_bottom") == 70.0f && str_is(b, "state_bottom", "OPEN") &&
          float_of(c, "position_bottom") == 0.0f && str_is(c, "state_bottom", "CLOSE") &&
          float_of(t, "position_top") == 0.0f && str_is(t, "state_top", "CLOSE"),
          "dual rail: DP102 (inverted) / DP3 -> position + state");
    check(w5_empty(dp_num(d, 102, 150)) && w5_empty(dp_num(d, 3, 101)), "dual rail: positions above 100 dropped");
}

// W1 leftovers: tshps radar exposes + config writes, _TZE200_ztc6ggyl, the Sber LED key, SZLR08T enums.
void w5_w1_leftovers() {
    std::printf("W5 W1 leftovers\n");
    const PreparedDefinition& r = def_for("TS0601", "_TZE200_ikvncluo");
    const Expose* rs = find_expose(r, "radar_sensitivity");
    check(rs && rs->access == Access::StateSet && rs->value_max == 9 && has_expose(r, "fading_time") &&
          w5_enum(r, "self_test", {"checking", "check_success", "check_failure", "others", "comm_fault", "radar_fault"}),
          "tshps radar static exposes");
    check(is_dp(encode(r, "minimum_range", num(1.5)), 3, 0x02, 150) && is_dp(encode(r, "detection_delay", num(0.5)), 101, 0x02, 5) &&
          is_dp(encode(r, "fading_time", num(30)), 102, 0x02, 300) && is_dp(encode(r, "radar_sensitivity", num(7)), 2, 0x02, 7),
          "tshps radar config writes");
    check(str_is(dp_enum(r, 6, 1), "self_test", "check_success"), "tshps radar DP6 self_test");
    resolves({"TS0601", "_TZE200_ztc6ggyl", "TS0601_radar_presence"});
    check(approx(float_of(dp_num(def_for("TS0601", "_TZE200_ztc6ggyl"), 4, 450), "maximum_range"), 4.5f),
          "_TZE200_ztc6ggyl DP4 = maximum_range (the tshps map)");
    for (const char* m : {"SBDV-00196", "SBDV-00199", "SBDV-00202"}) {
        const PreparedDefinition& sb = def_for(m, "SDevices");
        if (!(w5_enum(sb, "led_indication_type", {"continuous", "flashes"}) && !has_expose(sb, "led_indication") &&
              is_write(encode(sb, "led_indication_type", str("flashes")), 0xFCCF, 0x2009, 0x30, 1, 0x121B))) {
            std::printf("  %s\n", m); check(false, "Sber led_indication_type expose + write");
        }
    }
    Report li(0x121B); li.u8(0x2009, 0x30, 1);
    check(r_str(dispatch(def_for("SBDV-00202", "SDevices"), 0xFCCF, 1, li.span()), "led_indication_type", "flashes"),
          "Sber 0x2009 -> led_indication_type flashes");
    const PreparedDefinition& sz = def_for("TS0601", "_TZE204_b8vxct9l");
    check(w5_enum(sz, "relay_mode", {"auto", "manual"}) && w5_enum(sz, "radar_mode", {"people_on", "people_off"}),
          "SZLR08T relay_mode / radar_mode enums");
    // ZT08: the def already carries kFzTuyaMcuSyncTime; zt08ClockSync answers in the 1970 epoch.
    for (const char* manu : {"_TZE284_hodyryli", "_TZE2841000000_hodyryli"})
        check(::zhc::tuya::time_start(def_for("TS0601", manu), manu, "TS0601") == 1, "ZT08 answers mcuSyncTime (1970)");
}

// ── Final-review fixes ──────────────────────────────────────────────

// Namron 4512735: one switch per outlet, as z2m m.onOff({endpointNames: l1..l5}); no bare `state`.
void fr_namron_4512735() {
    std::printf("Final review: Namron 4512735 exposes\n");
    const PreparedDefinition& m = def_for("4512735", "Namron AS");
    bool ok = !has_expose(m, "state");
    for (const char* k : {"state_l1", "state_l2", "state_l3", "state_l4", "state_l5"}) {
        const Expose* x = find_expose(m, k);
        if (!(x && x->type == ExposeType::Binary && x->access == Access::StateSet)) { std::printf("  %s\n", k); ok = false; }
    }
    check(ok, "4512735 exposes state_l1 .. state_l5 (binary, settable) and no bare state");
}

// EFEKTA uptime / lifetime read genTime standardTime (0x0006); a localTime (0x0007) report publishes neither.
void fr_efekta_standard_time() {
    std::printf("Final review: EFEKTA genTime standardTime\n");
    Report local; local.raw(0x0007, 0x23, {0x20, 0x1C, 0x00, 0x00});
    for (const char* zm : {"EFEKTA_TH_Max", "EFEKTA_TH_Max_LR", "EFEKTA_TH_DUO_Max", "EFEKTA_TH_DUO_Max_LR", "EFEKTA_T2_v3",
                           "EFEKTA_T2_v3_LR", "EFEKTA_TH_Combo", "EFEKTA_TH_Combo_lr", "EFEKTA_MS_V1_A"}) {
        const DispatchResult r = dispatch(def_for(zm, "EfektaLab"), 0x000A, 1, local.span());
        if (w4_has(r, "uptime") || w4_has(r, "lifetime")) {
            std::printf("  %s\n", zm); check(false, "genTime localTime (0x0007) publishes no uptime / lifetime");
        }
    }
}

// EFEKTA iAQ_S_II pressure in kPa, as z2m m.pressure({unit: "kPa", scale: 10}).
void fr_efekta_iaq_s_ii_pressure() {
    std::printf("Final review: EFEKTA_iAQ_S_II pressure\n");
    const PreparedDefinition& d = def_for("EFEKTA_iAQ_S_II", "EfektaLab");
    Report p; p.u16(0x0000, 0x29, 1013);
    const Expose* x = find_expose(d, "pressure");
    check(approx(r_float(dispatch(d, 0x0403, 1, p.span()), "pressure"), 101.3f) && x && x->unit &&
          std::strcmp(x->unit, "kPa") == 0, "EFEKTA_iAQ_S_II pressure 1013 -> 101.3 kPa");
}

// HEIMAN H1-E: the comfort-humidity writes go where msRelativeHumidity lives, endpoint 2 (z2m determineEndpoint);
// the comfort-temperature writes keep the caller's endpoint (0, i.e. endpoint 1 unless the caller names one).
void fr_heiman_h1e_endpoints() {
    std::printf("Final review: HEIMAN H1-E write endpoints\n");
    const PreparedDefinition& h1 = def_for("H1-E", "HEIMAN");
    RuntimeContext ctx{};
    std::uint8_t buf[96] = {};
    auto ep = [&](const char* key) {
        const TzDispatchResult r = dispatch_to_zigbee(h1, key, num(50), ctx, std::span<std::uint8_t>(buf, sizeof(buf)));
        return r.ok ? int(r.endpoint) : -1;
    };
    check(ep("comfort_humidity_min") == 2 && ep("comfort_humidity_max") == 2 && ep("comfort_temperature_min") == 0 &&
          ep("comfort_temperature_max") == 0, "H1-E comfort_humidity_* to endpoint 2, comfort_temperature_* to the caller's");
}

// TS110E_1gang_1: configure sends Tuya's magic packet (tuya.configureMagicPacket); still no bind / reporting.
void fr_ts110e_magic_packet() {
    std::printf("Final review: TS110E_1gang_1 magic packet\n");
    for (const char* manu : {"_TZ3210_zxbtub8r", "_TZ3210_cyuyd5az"}) {
        const PreparedDefinition& d = def_for("TS110E", manu);
        if (!(d.config_steps == ::zhc::tuya::kConfigStepsTuyaMagicPacket &&
              d.config_steps_count == ::zhc::tuya::kConfigStepsTuyaMagicPacketCount && d.bindings_count == 0 &&
              d.reports_count == 0)) {
            std::printf("  %s\n", manu); check(false, "TS110E_1gang_1 sends the magic packet, binds / reports nothing");
        }
    }
}

// Nova Digital SWDZ-1-B / TO-DM-W/B brightness_min (DP3) / brightness_max (DP5), z2m
// novaDigitalToDmBrightnessPercent: read (v || 10) clamped to 10..1000, /10 rounded; write (v || 1) clamped to
// 1..100, x10 rounded.
void fr_nova_brightness_limits() {
    std::printf("Final review: Nova Digital brightness_min / brightness_max\n");
    for (const char* m : {"_TZE28C1000000_1co7rppm", "_TZE284_5yah8qx4"}) {
        const PreparedDefinition& d = def_for("TS0601", m);
        if (!(float_of(dp_num(d, 3, 155), "brightness_min") == 16.0f && float_of(dp_num(d, 3, 0), "brightness_min") == 1.0f &&
              float_of(dp_num(d, 5, 1200), "brightness_max") == 100.0f &&
              is_dp(encode(d, "brightness_max", num(150)), 5, 0x02, 1000) &&
              is_dp(encode(d, "brightness_min", num(0)), 3, 0x02, 10) &&
              is_dp(encode(d, "brightness_min", num(15.46)), 3, 0x02, 155))) {
            std::printf("  %s\n", m); check(false, "brightness_min / _max: /10 rounded on read, clamped to 1..100 both ways");
        }
    }
}

// ZMP1: a position report (DP2 / DP3) also publishes state, CLOSE at 0 else OPEN (tuya.valueConverter.coverPosition).
void fr_zmp1_state_from_position() {
    std::printf("Final review: ZMP1 state from position\n");
    const PreparedDefinition& d = def_for("TS0601", "_TZE284_6hrnp30w");
    const Out shut = dp_num(d, 2, 0), part = dp_num(d, 3, 40);
    check(float_of(shut, "position") == 0.0f && str_is(shut, "state", "CLOSE") && float_of(part, "position") == 40.0f &&
          str_is(part, "state", "OPEN") && is_dp(encode(d, "state", str("STOP")), 1, 0x04, 1) &&
          is_dp(encode(d, "position", num(30)), 2, 0x02, 30),
          "ZMP1 DP2 / DP3 -> position + state (CLOSE at 0, else OPEN); writes stay on DP1 / DP2");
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
    // Wave 2 (ZCL vendors, generic libs)
    w2_cluster_labels();
    w2_danfoss();
    w2_nodon();
    w2_eurotronic();
    w2_plugwise();
    w2_namron();
    w2_sonoff();
    w2_detections();
    w2_custom_cluster_controls();
    w2_sensors();
    w2_efekta();
    // Wave 3 (Aqara/Lumi and lighting)
    w3_owner_pin_qbkg11lm();
    w3_w100();
    w3_philips();
    w3_innr();
    w3_teelicht();
    w3_lumi_lights();
    // Wave 4 (new ZCL devices, asteroid, endpoint skip list)
    w4_skip_list();
    w4_detections();
    w4_adeo_keyfob();
    w4_asteroid();
    w4_atlantic();
    w4_develco_zhot201();
    w4_easyiot();
    w4_efekta();
    w4_heiman();
    w4_legrand();
    w4_plugs();
    w4_os_thermostat();
    w4_sonoff_cam_router();
    // Wave 5 (new Tuya-DP devices, Tuya M items, W1 leftovers)
    w5_erel_16zb();
    w5_hobeian_x07();
    w5_homycloud();
    w5_knockautx();
    w5_movesmart();
    w5_ms_tri_zb();
    w5_sygonix();
    w5_nova_dimmers();
    w5_ts011f_gpo();
    w5_tuya_new_ts0601();
    w5_wz5_dim_2();
    w5_zg_205();
    w5_dual_rail();
    w5_w1_leftovers();
    // Final-review fixes
    fr_namron_4512735();
    fr_efekta_standard_time();
    fr_efekta_iaq_s_ii_pressure();
    fr_heiman_h1e_endpoints();
    fr_ts110e_magic_packet();
    fr_nova_brightness_limits();
    fr_zmp1_state_from_position();
    if (g_failures) { std::printf("FAILED: %d check(s)\n", g_failures); return 1; }
    std::printf("all parity-26139 checks passed\n");
    return 0;
}
