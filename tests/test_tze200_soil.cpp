// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Regression: Tuya soil-sensor temperature DP (dp 5) must decode as
// z2m's `tuya.valueConverter.raw` (/1), NOT /10. z2m source: tuya.ts
// `TS0601_soil` -> `[5, "temperature", tuya.valueConverter.raw]` (~line 4031).
// A raw 25 must surface as 25.0 C, not 2.5 C.

#include <cassert>
#include <cstdint>
#include <cstring>
#include <span>
#include <string_view>

#include "definitions/tuya/_shared.hpp"
#include "zhc/devices/tuya_registry.hpp"
#include "zhc/runtime/definition.hpp"
#include "zhc/runtime/definition_runtime.hpp"
#include "zhc/runtime/dispatch.hpp"

namespace zhc::devices::tuya {
extern const PreparedDefinition kDefTZE200_soil;
extern const PreparedDefinition kDefTZE200_soil_ec;
// _TZE200_lvkk0hdg was misclassified here as a soil sensor; z2m maps it to the
// TLC2206 WATER-LEVEL sensor. See TLC2206.cpp + check_tlc2206_waterlevel below.
extern const PreparedDefinition kDef_TLC2206;
}  // namespace zhc::devices::tuya

using namespace zhc;

// Build the canonical Tuya-DP DecodedMessage + InboundApsFrame, run the
// def's DP map, and assert dp 5 (raw 25) decodes to temperature == 25.0 (/1).
static void check_soil_temperature_raw(const PreparedDefinition& def) {
    // dp 5, value-type 0x02 (4-byte big-endian int), raw = 25 (0x00000019).
    const std::uint8_t kTemp25[] = {0x00, 0x00, 0x00, 0x19};

    const TuyaDpRecord recs[] = {
        {5, 0x02, std::span<const std::uint8_t>(kTemp25, 4)},
    };

    DecodedMessage msg{};
    msg.family       = FrameFamily::TuyaDp;
    msg.type         = MessageType::Command;
    msg.cluster      = "manuSpecificTuya";
    msg.direction    = Direction::ServerToClient;
    msg.command_id   = 0x02;
    msg.src_endpoint = 1;
    msg.dst_endpoint = 1;

    InboundApsFrame raw{};
    raw.cluster_id   = 0xEF00;
    raw.src_endpoint = 1;
    raw.dst_endpoint = 1;
    raw.linkquality  = 0xC8;

    RuntimeContext ctx{};
    const auto result = dispatch_from_zigbee(
        msg, std::span<const TuyaDpRecord>(recs, 1), def, raw, ctx);
    assert(result.any_matched);

    // With divisor /1 the decoder emits an exact integer (ValueType::Int),
    // mirroring z2m's `raw` integer JSON. The OLD /10 bug would instead emit
    // a Float of 2.5. So: type must be Int and value must be 25 (not 2.5).
    const Value* t = result.merged.find("temperature");
    assert(t && t->type == ValueType::Int);
    assert(t->i == 25);
    // Belt-and-braces: if the bug regressed to /10, type would be Float 2.5.
    assert(t->type != ValueType::Float);
}

// Regression: TLC2206 (_TZE200_lvkk0hdg) must decode as a z2m water-level
// sensor. DP1 liquid_state=1 -> "low" (level lookup {normal:0,low:1,high:2}),
// DP2 liquid_depth raw 150 -> 1.5 m (/100 Float), DP22 liquid_level_percent
// raw 42 -> 42 (raw Int). Guards against the old soil misclassification.
static void check_tlc2206_waterlevel(const PreparedDefinition& def) {
    const std::uint8_t kState[]  = {0x01};                    // enum -> "low"
    const std::uint8_t kDepth[]  = {0x00, 0x00, 0x00, 0x96};  // 150 -> /100 -> 1.5
    const std::uint8_t kPct[]    = {0x00, 0x00, 0x00, 0x2A};  // 42

    const TuyaDpRecord recs[] = {
        {1,  0x04, std::span<const std::uint8_t>(kState, 1)},
        {2,  0x02, std::span<const std::uint8_t>(kDepth, 4)},
        {22, 0x02, std::span<const std::uint8_t>(kPct,   4)},
    };

    DecodedMessage msg{};
    msg.family       = FrameFamily::TuyaDp;
    msg.type         = MessageType::Command;
    msg.cluster      = "manuSpecificTuya";
    msg.direction    = Direction::ServerToClient;
    msg.command_id   = 0x02;
    msg.src_endpoint = 1;
    msg.dst_endpoint = 1;

    InboundApsFrame raw{};
    raw.cluster_id   = 0xEF00;
    raw.src_endpoint = 1;
    raw.dst_endpoint = 1;
    raw.linkquality  = 0xC8;

    RuntimeContext ctx{};
    const auto result = dispatch_from_zigbee(
        msg, std::span<const TuyaDpRecord>(recs, 3), def, raw, ctx);
    assert(result.any_matched);

    const Value* s = result.merged.find("liquid_state");
    assert(s && s->type == ValueType::StringRef);
    assert(std::string_view(s->str) == "low");

    const Value* d = result.merged.find("liquid_depth");
    assert(d && d->type == ValueType::Float);
    assert(d->f > 1.49f && d->f < 1.51f);

    const Value* p = result.merged.find("liquid_level_percent");
    assert(p && p->type == ValueType::Int && p->i == 42);
}

// z2m tuya.ts:6265-6278 lists nine manufacturers on one TS0601_soil def. Eight
// of them used to resolve to stand-alone generated defs (model
// "TS0601__TZE200_myd45weu" and so on) without the z2m model name and the Tuya
// magic-packet configure; they now share the hand def.
static const PreparedDefinition* resolve_ts0601(const char* manu) {
    return find_definition("TS0601", manu,
        std::span<const PreparedDefinition* const>(devices::tuya::kTuyaRegistry,
                                                   devices::tuya::kTuyaRegistryCount));
}

static constexpr const char* kSoilMovedIds[] = {
    "_TZE200_2se8efxh", "_TZE200_9cqcpkgb", "_TZE200_ga1maeof",
    "_TZE200_myd45weu", "_TZE204_myd45weu", "_TZE284_myd45weu",
    "_TZE284_2se8efxh", "_TZE284_oitavov2",
};

static void soil_ids_resolve_to_ts0601_soil() {
    for (const char* id : kSoilMovedIds) {
        const PreparedDefinition* d = resolve_ts0601(id);
        assert(d && std::strcmp(d->model, "TS0601_soil") == 0);
        assert(d->configure != nullptr);
    }
}

static void soil_myd45weu_decodes_moisture() {
    // DP3 (value-type 0x02, raw 45) -> soil_moisture 45, divisor /1.
    for (const char* id : {"_TZE200_myd45weu", "_TZE204_myd45weu", "_TZE284_myd45weu"}) {
        const PreparedDefinition* d = resolve_ts0601(id);
        assert(d);
        const std::uint8_t kMoist45[] = {0x00, 0x00, 0x00, 0x2D};
        const TuyaDpRecord recs[] = {{3, 0x02, std::span<const std::uint8_t>(kMoist45, 4)}};

        DecodedMessage msg{};
        msg.family       = FrameFamily::TuyaDp;
        msg.type         = MessageType::Command;
        msg.cluster      = "manuSpecificTuya";
        msg.direction    = Direction::ServerToClient;
        msg.command_id   = 0x02;
        msg.src_endpoint = 1;
        msg.dst_endpoint = 1;
        InboundApsFrame raw{};
        raw.cluster_id   = 0xEF00;
        raw.src_endpoint = 1;
        raw.dst_endpoint = 1;
        RuntimeContext ctx{};
        const auto result = dispatch_from_zigbee(
            msg, std::span<const TuyaDpRecord>(recs, 1), *d, raw, ctx);
        assert(result.any_matched);
        const Value* m = result.merged.find("soil_moisture");
        assert(m && m->type == ValueType::Int && m->i == 45);
    }
}

int main() {
    soil_ids_resolve_to_ts0601_soil();
    soil_myd45weu_decodes_moisture();
    check_soil_temperature_raw(devices::tuya::kDefTZE200_soil);
    check_soil_temperature_raw(devices::tuya::kDefTZE200_soil_ec);
    check_tlc2206_waterlevel(devices::tuya::kDef_TLC2206);
    return 0;
}
