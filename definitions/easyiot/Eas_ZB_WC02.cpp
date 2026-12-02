// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: easyiot ZB-WC02 Dooya curtain motor controller (new in z2m v26.139.0, fingerprint
// ZB-WC02 + easyiot). m.windowCovering lift: position from currentPositionLiftPercentage,
// open / close / stop and go-to-position; lift reported 1 s .. MAX on change 1.
// Not ported: the Dooya serial pass-through over seTunneling (send_command,
// last_received_command) and the RS485 config write — no tunnel framing in this library.
// z2m-source: easyiot.ts #ZB-WC02.
#include "definitions/_generic/_shared.hpp"

namespace zhc::devices::easyiot {
namespace {
const FzConverter* const kFz[] = { &::zhc::generic::kFzCoverPosition };
const TzConverter* const kTz[] = { &::zhc::generic::kTzCoverPosition, &::zhc::generic::kTzCoverState };
constexpr const char* kCoverStates[] = { "OPEN", "CLOSE", "STOP" };
constexpr Expose kExp[] = {
    {"state", ExposeType::Enum, Access::Set, nullptr, nullptr, kCoverStates,
     sizeof(kCoverStates) / sizeof(kCoverStates[0])},
    {"position", ExposeType::Numeric, Access::StateSet, "%", nullptr, nullptr, 0, ExposeCategory::State, 0, 100, 0},
};
constexpr BindingSpec kBind[] = { {1, 0x0102} };
constexpr ReportingSpec kRep[] = { {1, 0x0102, 0x0008, 0x20, 1, 65000, 1, 0} };
constexpr const char* kModels[] = { "ZB-WC02" };
constexpr const char* kManus[] = { "easyiot" };
}  // namespace

extern const PreparedDefinition kDef_ZB_WC02{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManus, .manufacturer_names_count=sizeof(kManus)/sizeof(kManus[0]),
    .model="ZB-WC02", .vendor="Easyiot",
    .meta=nullptr, .exposes=kExp, .exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBind, .bindings_count=sizeof(kBind)/sizeof(kBind[0]),
    .reports=kRep, .reports_count=sizeof(kRep)/sizeof(kRep[0]),
};

}  // namespace zhc::devices::easyiot
