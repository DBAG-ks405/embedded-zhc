// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
//
// Tz dispatch plumbing for light parity: a converter may redirect the cluster
// of its frame (`ctx.tz_cluster_override`, e.g. on/off fade through genOnOff
// instead of genLevelCtrl), may ask for a read-back after the command
// (`ctx.read_back`), and reads the per-command `transition` through the
// ctx helpers. The override and the read-back are reset before every
// converter call, so a converter that declined cannot leak into the next.

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "zhc/runtime/definition.hpp"
#include "zhc/runtime/dispatch.hpp"
#include "zhc/types.hpp"

using namespace zhc;

namespace {

bool write_one(std::span<std::uint8_t> out, std::size_t& n) {
    if (out.size() < 1) return false;
    out[0] = 0x01;
    n = 1;
    return true;
}

// Redirects to genLevelCtrl (0x0008) and succeeds.
bool tz_override_ok(std::string_view, const Value&, const TzConverter&,
                    const PreparedDefinition&, RuntimeContext& ctx,
                    std::span<std::uint8_t> out, std::size_t& n) {
    ctx.tz_cluster_override = 0x0008;
    return write_one(out, n);
}

// Sets the override and a read-back, then declines.
bool tz_override_then_decline(std::string_view, const Value&, const TzConverter&,
                              const PreparedDefinition&, RuntimeContext& ctx,
                              std::span<std::uint8_t>, std::size_t&) {
    ctx.tz_cluster_override = 0x0008;
    ctx.read_back.count = 1;
    ctx.read_back.cluster[0] = 0x0008;
    ctx.read_back.attr[0] = 0x0000;
    ctx.read_back.delay_ms = 500;
    return false;
}

bool tz_plain_ok(std::string_view, const Value&, const TzConverter&,
                 const PreparedDefinition&, RuntimeContext& ctx,
                 std::span<std::uint8_t> out, std::size_t& n) {
    // Nothing left over from the converter that declined.
    assert(ctx.tz_cluster_override == 0xFFFF);
    assert(ctx.read_back.count == 0);
    return write_one(out, n);
}

bool tz_read_back_ok(std::string_view, const Value&, const TzConverter&,
                     const PreparedDefinition&, RuntimeContext& ctx,
                     std::span<std::uint8_t> out, std::size_t& n) {
    ctx.read_back.count = 2;
    ctx.read_back.cluster[0] = 0x0006; ctx.read_back.attr[0] = 0x0000;
    ctx.read_back.cluster[1] = 0x0008; ctx.read_back.attr[1] = 0x0000;
    ctx.read_back.delay_ms = 300;
    return write_one(out, n);
}

TzConverter make_tz(ToZigbeeFn fn) {
    return TzConverter{
        .key         = "state",
        .cluster     = "genOnOff",
        .cluster_id  = 0x0006,
        .command_id  = 0x01,
        .fn          = fn,
        .user_config = nullptr,
    };
}

void override_changes_cluster() {
    TzConverter tz = make_tz(tz_override_ok);
    const TzConverter* arr[] = { &tz };
    PreparedDefinition def{};
    def.to_zigbee = arr;
    def.to_zigbee_count = 1;
    RuntimeContext ctx{};
    std::uint8_t frame[4] = {};
    Value v{}; v.type = ValueType::Bool; v.b = true;

    auto r = dispatch_to_zigbee(def, "state", v, ctx, frame);
    assert(r.ok);
    assert(r.cluster_id == 0x0008);
    assert(r.command_id == 0x01);
}

void override_reset_between_converters() {
    TzConverter first  = make_tz(tz_override_then_decline);
    TzConverter second = make_tz(tz_plain_ok);
    const TzConverter* arr[] = { &first, &second };
    PreparedDefinition def{};
    def.to_zigbee = arr;
    def.to_zigbee_count = 2;
    RuntimeContext ctx{};
    std::uint8_t frame[4] = {};
    Value v{}; v.type = ValueType::Bool; v.b = true;

    auto r = dispatch_to_zigbee(def, "state", v, ctx, frame);
    assert(r.ok);
    assert(r.cluster_id == 0x0006);          // second's own, not the override
    assert(r.read_back.count == 0);          // first's read-back dropped
}

void no_override_keeps_converter_cluster() {
    TzConverter tz = make_tz(tz_plain_ok);
    const TzConverter* arr[] = { &tz };
    PreparedDefinition def{};
    def.to_zigbee = arr;
    def.to_zigbee_count = 1;
    RuntimeContext ctx{};
    std::uint8_t frame[4] = {};
    Value v{}; v.type = ValueType::Bool; v.b = true;

    auto r = dispatch_to_zigbee(def, "state", v, ctx, frame);
    assert(r.ok && r.cluster_id == 0x0006 && r.read_back.count == 0);
}

void read_back_copied() {
    TzConverter tz = make_tz(tz_read_back_ok);
    const TzConverter* arr[] = { &tz };
    PreparedDefinition def{};
    def.to_zigbee = arr;
    def.to_zigbee_count = 1;
    RuntimeContext ctx{};
    std::uint8_t frame[4] = {};
    Value v{}; v.type = ValueType::Bool; v.b = true;

    auto r = dispatch_to_zigbee(def, "state", v, ctx, frame);
    assert(r.ok);
    assert(r.read_back.count == 2);
    assert(r.read_back.cluster[0] == 0x0006 && r.read_back.attr[0] == 0x0000);
    assert(r.read_back.cluster[1] == 0x0008 && r.read_back.attr[1] == 0x0000);
    assert(r.read_back.delay_ms == 300);
}

void transition_helpers() {
    RuntimeContext ctx{};
    assert(ctx.transition_ds == kTransitionUnset);
    assert(ctx.tz_cluster_override == 0xFFFF);
    assert(ctx.read_back.count == 0);
    assert(!transition_specified(ctx));
    assert(transition_time(ctx) == 0);

    ctx.transition_ds = 25;
    assert(transition_specified(ctx));
    assert(transition_time(ctx) == 25);

    ctx.transition_ds = 0;
    assert(transition_specified(ctx));
    assert(transition_time(ctx) == 0);
}

}  // namespace

int main() {
    override_changes_cluster();
    override_reset_between_converters();
    no_override_keeps_converter_cluster();
    read_back_copied();
    transition_helpers();
    return 0;
}
