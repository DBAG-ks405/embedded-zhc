// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 1: Tuya TS0222 illuminance sensor (non-DP).
// Standard msIlluminanceMeasurement cluster.
// z2m-source: tuya.ts #TS0222 (whitelabel HOBEIAN ZG-106Z fingerprint
// matches via the zigbeeModel "ZG-106Z" alias).
#include "definitions/lumi/_shared.hpp"
#include "zhc/modern_extend.hpp"
namespace zhc::devices::tuya {
namespace {
struct i_opts { static constexpr const char* name="illuminance",*unit="lux",
    *cluster="msIlluminanceMeasurement"; static constexpr std::uint16_t attr=0x0000;
    static constexpr std::uint32_t divisor=1; };
using Lux = ::zhc::m::Numeric<i_opts>;
const FzConverter* const kFz[] = { &Lux::converter };
// ZG-106Z / HS106Z: z2m v26.139.0 (#13953), plain zigbeeModel of hobeian/ZG-106Z. TS0222 itself is
// gated by manufacturerName (tuya.ts:16264), see kFp_TS0222.
constexpr const char* kModels[] = { "ZG-106Z", "HS106Z" };
}

// z2m TS0222 configure: m.illuminance() binds msIlluminanceMeasurement (0x0400).
constexpr BindingSpec kAutoBindings[] = {
    {1, 0x0400},
};

constexpr WhiteLabel kWhiteLabels_TS0222[] = {
    {"HOBEIAN", "ZG-106Z"},
    {"HYSYIOT", "HS106Z"},
};

// tuya.ts:16264 tuya.fingerprint("TS0222", [...]). Exact pairs, not manufacturer_names: that gates the
// whole def and would drop the ZG-106Z / HS106Z models above for every other manufacturer.
constexpr FingerprintPair kFp_TS0222[] = {
    {"TS0222", "_TYZB01_4mdqxxnn"},
    {"TS0222", "_TYZB01_m6ec2pgj"},
    {"TS0222", "_TZ3000_do6txrcw"},
    {"TS0222", "_TZ3000_7kscdesh"},
    {"TS0222", "_TZ3000_hy6ncvmw"},
    {"TS0222", "_TZ3000_7y90pany"},
    {"HS106Z", "HYSYIOT"},  // upstream hobeian/ZG-106Z not ported
};

extern const PreparedDefinition kDefTS0222{
    .zigbee_models=kModels,.zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,.manufacturer_names=nullptr,.manufacturer_names_count=0,
    .model="TS0222",.vendor="Tuya",
    .meta=nullptr,.exposes=nullptr,.exposes_count=0,
    .white_labels=kWhiteLabels_TS0222,
    .white_labels_count=sizeof(kWhiteLabels_TS0222)/sizeof(kWhiteLabels_TS0222[0]),
    .from_zigbee=kFz,.from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=nullptr,.to_zigbee_count=0,
    .configure=nullptr,.on_event=nullptr,
    .bindings=kAutoBindings,.bindings_count=sizeof(kAutoBindings)/sizeof(kAutoBindings[0]),
    .fingerprints=kFp_TS0222, .fingerprints_count=sizeof(kFp_TS0222)/sizeof(kFp_TS0222[0]),
};
}
