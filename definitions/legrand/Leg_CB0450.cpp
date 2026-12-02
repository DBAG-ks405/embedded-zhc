// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: Legrand CB0450 Céliane with Netatmo indoor temperature and humidity sensor
// (zigbeeModel " MGSI - Indoor Sensor", with the leading space), new in z2m v26.139.0.
// m.temperature / m.humidity (reported 10 s .. 1 h, change 100); battery % from batteryVoltage
// on z2m's 3V_2100 curve plus voltage (no battery reporting upstream).
// z2m-source: legrand.ts #CB0450.
#include "definitions/_generic/_shared.hpp"
#include "definitions/legrand/_shared.hpp"

namespace zhc::devices::legrand {
namespace {
const FzConverter* const kFz[] = {
    &::zhc::generic::kFzTemperature, &::zhc::generic::kFzHumidity, &::zhc::legrand::kFzBattery3V2100,
};
constexpr Expose kExp[] = {
    {"temperature", ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},
    {"humidity", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0},
    {"battery", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0},
    {"voltage", ExposeType::Numeric, Access::State, "mV", nullptr, nullptr, 0},
};
constexpr BindingSpec kBind[] = { {1, 0x0402}, {1, 0x0405} };
constexpr ReportingSpec kRep[] = {
    {1, 0x0402, 0x0000, 0x29, 10, 3600, 100, 0},
    {1, 0x0405, 0x0000, 0x21, 10, 3600, 100, 0},
};
constexpr const char* kModels[] = { " MGSI - Indoor Sensor" };
}  // namespace

extern const PreparedDefinition kDef_CB0450{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="CB0450", .vendor="Legrand",
    .meta=nullptr, .exposes=kExp, .exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=nullptr, .to_zigbee_count=0,
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBind, .bindings_count=sizeof(kBind)/sizeof(kBind[0]),
    .reports=kRep, .reports_count=sizeof(kRep)/sizeof(kRep[0]),
};

}  // namespace zhc::devices::legrand
