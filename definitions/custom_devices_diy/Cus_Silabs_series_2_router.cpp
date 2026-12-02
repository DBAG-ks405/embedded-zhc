// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: CustomDevicesDiy Silabs series 2 router — graduated from generated stub.
// Silabs series 2 adapter with router firmware.
// z2m-source: custom_devices_diy.ts #Silabs series 2 router.
//
// Graduation reason (z2m v26.35 -> v26.76 catch-up): z2m added modelID
// "ZBM-MG24" (Inswift) to the fingerprint list. "SLZB-06MG26U" was already
// carried here; the two removed tokens (EFR32MG21-V1 / EFR32MG21-V2) were
// never part of this router's zigbee_models set in ez (unrelated to the
// standalone kDef_EFR32MG21_Router_1/2 defs). Only "ZBM-MG24" is new.
// Fingerprint pairs restored 2026-12-02 (gate_fingerprints.py); EGONY "V6" is carried now too.
#include "definitions/_generic/_shared.hpp"

namespace zhc::devices::custom_devices_diy {
namespace {
// z2m: TS is fingerprint-only, 30 (modelID, manufacturerName) entries, all running the Nerivec
// silabs-firmware-builder router image (applicationVersion 200, which this matcher cannot check).
// toZigbee=[tz.factory_reset], exposes=[e.enum("reset", SET, ["reset"])],
// extend=[m.linkQuality({reporting: true})], meta={disableDefaultResponse:true}.
// 24 are exact pairs (matcher Pass 0). The six SMLIGHT entries "SLZB-06M", "SLZB-06MG24", "SLZB-06MG26",
// "SLZB-06MG26U", "SLZB-07" and "SLZB-07MG24" are not: smlight.ts lists them as zigbeeModel (z2m compares it
// lower-cased), which z2m falls back to when the applicationVersion differs, so without the version a pair would
// take every SMLIGHT router of that name; they stay with the SMLIGHT def (R11).
// TODO(parity): the converters are the generic factory-reset path only: users do not see the
// "reset" enum or linkQuality reporting.
// Vendor in TS is "Silabs" (not "Custom devices (DiY)") - vendor= here is the bucket name.
// The old plain "SLZB-06Mg26U" (z2m v26.92.0) is gone: v26.139.0 lists it only as SMLIGHT's zigbeeModel
// (smlight.ts:18), and Sml_SLZB_06M holds it (R13).
constexpr FingerprintPair kFp_Silabs_series_2_router[] = {
    {"ZGA008", "Aeotec"},
    {"ZB-GW04", "easyiot"},
    {"ZB-GW04-1v1", "easyiot"},
    {"ZB-GW04-1v2", "easyiot"},
    {"ZBM-MG24", "Inswift"},
    {"ZBM-MG21", "Inswift"},
    {"SkyConnect", "NabuCasa"},
    {"ZBT-2", "NabuCasa"},
    {"SLZB-06MU", "SMLIGHT"},
    {"SLZB-06MG24U", "SMLIGHT"},
    {"SLZB-07MG26", "SMLIGHT"},
    {"SLZB-MR1U", "SMLIGHT"},
    {"SLZB-MR2U", "SMLIGHT"},
    {"SLZB-MR3U", "SMLIGHT"},
    {"SLZB-MR4U", "SMLIGHT"},
    {"SLZB-MR5U", "SMLIGHT"},
    {"DONGLE-E", "SONOFF"},
    {"Dongle-LMG21", "SONOFF"},
    {"Dongle-M", "SONOFF"},
    {"Dongle-PMG24", "SONOFF"},
    {"MGM240P", "SparkFun"},
    {"MGM24", "TubesZB"},
    {"BM24", "TubesZB"},
    {"V6", "EGONY"},
};
}  // namespace
extern const PreparedDefinition kDef_Silabs_series_2_router{
    .zigbee_models=nullptr, .zigbee_models_count=0,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="Silabs series 2 router", .vendor="CustomDevicesDiy",
    .meta=nullptr, .exposes=nullptr, .exposes_count=0,
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=nullptr, .from_zigbee_count=0,
    .to_zigbee=nullptr, .to_zigbee_count=0,
    .configure=nullptr, .on_event=nullptr,
    .bindings=nullptr, .bindings_count=0,
    .fingerprints=kFp_Silabs_series_2_router, .fingerprints_count=sizeof(kFp_Silabs_series_2_router)/sizeof(kFp_Silabs_series_2_router[0]),
};

}  // namespace zhc::devices::custom_devices_diy
