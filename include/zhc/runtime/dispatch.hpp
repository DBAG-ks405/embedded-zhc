// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "zhc/platform.hpp"
#include "zhc/runtime/definition.hpp"
#include "zhc/runtime/store.hpp"
#include "zhc/runtime/timer.hpp"
#include "zhc/types.hpp"

namespace zhc {

// Type-erased runtime context passed to every converter and hook.
// Wall-clock comes from `now_ms` — null-safe: converters fall back to 0
// if the platform didn't supply one, making pure-functional tests easy.
//
// Tuya-specific: `tuya_sync_time` is called when the decoder sees a
// `manuSpecificTuya` (0xEF00) cmd 0x24 (`mcuSyncTime`) request. Some
// Tuya devices hang on join until they receive a reply carrying Unix
// epoch seconds. The adapter populates the hook; the core fires it
// via the generic `fz_tuya_mcu_sync_time` converter. Leave null on
// platforms that don't care.
using TuyaSyncTimeReplyFn = void (*)(std::uint16_t device_index,
                                      std::uint8_t trans_seq);

// Platform hook for ZDO_BIND_REQ. `coord_ieee` / `device_ieee` /
// `device_nwk` live platform-side; the zhc core only passes back the
// endpoint + cluster it wants bound. Returns false on transport
// failure — callers treat that as "retry at next join".
using ConfigureBindFn = bool (*)(std::uint16_t device_index,
                                  std::uint8_t  endpoint,
                                  std::uint16_t cluster_id);

// Platform hook for configureReporting. One attribute per call — the
// radio layer coalesces if needed.
using ConfigureReportFn = bool (*)(std::uint16_t device_index,
                                    std::uint8_t  endpoint,
                                    std::uint16_t cluster_id,
                                    std::uint16_t attr_id,
                                    std::uint8_t  attr_type,
                                    std::uint16_t min_interval,
                                    std::uint16_t max_interval,
                                    std::uint32_t reportable_change,
                                    std::uint16_t manufacturer_code);

// Platform hook for cluster-specific commands issued during configure.
// `flags` carries `kStepFlag*` bits from the step; the platform uses
// them to set the ZCL FC byte. `payload` points at the command body
// that follows the CmdID — it's opaque to zhc and written verbatim.
using ConfigureCmdFn = bool (*)(std::uint16_t device_index,
                                 std::uint8_t  endpoint,
                                 std::uint16_t cluster_id,
                                 std::uint8_t  cmd_id,
                                 const std::uint8_t* payload,
                                 std::uint8_t  payload_len,
                                 std::uint8_t  flags);

// Platform hook for ZCL Read Attributes issued during configure.
// `attr_ids` is packed LE (two bytes per id). `manu_code` 0 = profile-
// wide; non-zero = manufacturer-specific frame.
using ConfigureReadFn = bool (*)(std::uint16_t device_index,
                                  std::uint8_t  endpoint,
                                  std::uint16_t cluster_id,
                                  const std::uint8_t* attr_ids_le,
                                  std::uint8_t  attr_id_count,
                                  std::uint16_t manu_code);

// Platform hook for ZCL Write Attributes issued during configure
// (`ConfigStepOp::Write`). Single attribute per call. `value` points at
// the attribute payload encoded LE per `attr_type` (the ZCL data-type
// byte). `manu_code` 0 = profile-wide; non-zero = manufacturer-specific
// frame (lumi 0xFCC0 event-mode, Tuya operation_mode force-write).
// Returns false on transport failure. Null → Write steps are silently
// skipped (the walker treats a missing hook as a no-op, NOT an abort, so
// hosts that never transmit writes still complete configure).
using ConfigureWriteFn = bool (*)(std::uint16_t device_index,
                                   std::uint8_t  endpoint,
                                   std::uint16_t cluster_id,
                                   std::uint16_t attr_id,
                                   std::uint8_t  attr_type,
                                   const std::uint8_t* value,
                                   std::size_t   len,
                                   std::uint16_t manufacturer_code);

// Platform sleep hook used by `ConfigStepOp::Wait`. Null → steps of
// that op type are silently skipped (no-op on tiny hosts without a
// scheduler).
using ConfigureSleepFn = void (*)(std::uint16_t wait_ms);

// Platform hook: the text the host last kept for `key` on this device (its
// persisted state, restored at boot; z2m's meta.state), copied NUL-terminated
// into out[0..cap). False when it keeps none or it does not fit. Converters
// read a device setting through it while the setting has not been reported
// since boot (DeviceRuntimeState starts zeroed). Null → unknown.
using StateTextFn = bool (*)(std::uint16_t device_index, const char* key,
                             char* out, std::size_t cap);

// Sentinel for `RuntimeContext::transition_ds`: no per-command transition was
// given. The unit is tenths of a second otherwise.
inline constexpr std::uint16_t kTransitionUnset = 0xFFFF;

// Attribute reads a Tz converter asks the adapter to issue after its command
// (z2m's `readAfterWriteTime` / state read-backs): read i is attribute
// `attr[i]` of `cluster[i]`; the adapter batches same-cluster reads into one
// frame and sends them `delay_ms` after the command. `count` 0 = none.
struct TzReadBack {
    std::uint16_t cluster[2]{};
    std::uint16_t attr[2]{};
    std::uint8_t  count{0};
    std::uint16_t delay_ms{0};
};

struct RuntimeContext {
    NowMsFn              now_ms;
    LogFn                log;
    UnhandledFrameFn     unhandled;
    void*                store;
    StoreGetFn           store_get;
    TimerScheduler*      timers;          // optional — nullable on platforms without timers
    TuyaSyncTimeReplyFn  tuya_sync_time;    // optional — Tuya-only
    ConfigureBindFn      configure_bind;    // optional — join-time bind
    ConfigureReportFn    configure_report;  // optional — join-time report setup
    ConfigureCmdFn       configure_cmd;     // optional — join-time ZCL command
    ConfigureReadFn      configure_read;    // optional — join-time ZCL read
    ConfigureWriteFn     configure_write;   // optional — join-time ZCL write
    ConfigureSleepFn     configure_sleep;   // optional — Wait-op hook
    StateTextFn          state_text;        // optional — persisted settings (see state_index)
    std::uint16_t        device_nwk;        // populated at run_configure time for Callback op
    std::uint16_t        device_index;

    // Multi-endpoint suffix arena. Used by `dispatch_from_zigbee` to
    // build per-EP-suffixed keys (e.g. `state_l2`) for devices whose
    // PreparedDefinition opts in via `endpoint_map`. Also reused by
    // converters that need to back a `Value::StringRef` with storage
    // that outlives the converter call but doesn't survive past the
    // dispatch — via `alloc_str()` below. The arena keeps emitted-key
    // strings alive for the lifetime of the returned `DispatchResult`.
    // `ep_scratch_used` is reset implicitly because RuntimeContext is
    // constructed fresh per inbound dispatch.
    // F41 (FINDINGS.md): 256 → 512. The per-endpoint suffixed keys + any
    // alloc_str() StringRefs share this arena; 256 B could exhaust on a
    // multi-endpoint device (24-key cap × ~15 B ≈ 360 B), forcing the
    // unsuffixed-key collision in rewrite_keys_with_endpoint(). 512 B covers
    // the realistic worst case. RuntimeContext is stack-allocated, so this
    // adds 256 B to the decode task's frame — fits the 6–8 KB decode tasks;
    // a larger bump (or moving the arena off-stack) needs HW stack profiling.
    char                  ep_scratch[512]{};
    std::uint16_t         ep_scratch_used = 0;

    // Tz path inputs/outputs (see dispatch_to_zigbee).
    // `transition_ds`: the command's `transition` in tenths of a second, set
    // by the sender; kTransitionUnset = none.
    std::uint16_t         transition_ds = kTransitionUnset;
    // A converter sets this to send its frame on another cluster than its
    // TzConverter::cluster_id (an on/off fade goes through genLevelCtrl).
    // 0xFFFF = keep the converter's. Reset before every converter call.
    std::uint16_t         tz_cluster_override = 0xFFFF;
    // A converter fills this to request a read-back after the command. Reset
    // before every converter call; copied into TzDispatchResult on success.
    TzReadBack            read_back{};

    // Copy `len` bytes from `src` into the per-dispatch arena and NUL-
    // terminate. Returns a stable C-string pointer valid until the
    // RuntimeContext goes out of scope (end of dispatch). Returns null
    // when the arena would overflow — callers must check before stashing
    // the result into a `Value::StringRef`. Per-dispatch lifetime means
    // bursts within one frame are safe (unlike the previous static ring
    // buffer which a 4th frame would overwrite); cross-dispatch refs
    // would dangle, but converters never retain pointers past return.
    const char* alloc_str(const char* src, std::size_t len) {
        if (!src) return nullptr;
        const std::size_t need = len + 1;  // +'\0'
        if (ep_scratch_used + need > sizeof(ep_scratch)) return nullptr;
        char* p = ep_scratch + ep_scratch_used;
        std::memcpy(p, src, len);
        p[len] = '\0';
        ep_scratch_used =
            static_cast<std::uint16_t>(ep_scratch_used + need);
        return p;
    }

    DeviceRuntimeState* device_state() {
        return (store && store_get) ? store_get(store, device_index) : nullptr;
    }

    std::uint32_t now() const { return now_ms ? now_ms() : 0; }

    // Index of the host's persisted text of `key` in labels[0..n); -1 when
    // unknown (no hook, nothing kept, or a text not in the list).
    int state_index(const char* key, const char* const* labels, std::size_t n) const {
        char b[48];   // the hub keeps up to 47 bytes of text (device_shadow)
        if (!state_text || !state_text(device_index, key, b, sizeof b)) return -1;
        b[sizeof b - 1] = '\0';
        for (std::size_t i = 0; i < n; ++i)
            if (std::strcmp(b, labels[i]) == 0) return static_cast<int>(i);
        return -1;
    }
};

// Tz helpers: was a per-command transition given, and its length in tenths
// of a second (0 when unset, so an encoder can send it unconditionally).
inline bool transition_specified(const RuntimeContext& ctx) {
    return ctx.transition_ds != kTransitionUnset;
}
inline std::uint16_t transition_time(const RuntimeContext& ctx) {
    return transition_specified(ctx) ? ctx.transition_ds : std::uint16_t{0};
}

struct DispatchResult {
    bool any_matched{false};
    FixedPayload<ZHC_FIXED_PAYLOAD_CAP> merged{};
};

// Walk every `FzConverter` in `def.from_zigbee` in array order. On match,
// invoke the converter; merge its output into `result.merged` in call
// order (last-writer-wins on key collision). If zero converters match
// and `ctx.unhandled` is set, fire the unhandled-frame hook.
//
// `tuya_dps` is consulted only when `msg.family == FrameFamily::TuyaDp`;
// callers that never see Tuya frames can pass an empty span.
DispatchResult dispatch_from_zigbee(const DecodedMessage& msg,
                                     std::span<const TuyaDpRecord> tuya_dps,
                                     const PreparedDefinition& def,
                                     const InboundApsFrame& raw_frame,
                                     RuntimeContext& ctx);

// Result of encoding a write-path value into an outbound APS frame.
struct TzDispatchResult {
    bool          ok{false};
    std::uint16_t cluster_id{0};
    std::uint16_t command_id{0};
    std::size_t   frame_size{0};
    std::uint8_t  endpoint{0};   // the converter's TzConverter::endpoint; 0 = caller's
    TzReadBack    read_back{};   // the converter's read-back request; count 0 = none
};

// Walk `def.to_zigbee` looking for a TzConverter that claims `key`.
// On match, invoke the converter's encoder which writes a ZCL header +
// payload into `out_frame`. Returns the cluster/command ids caller uses
// to build the APS wrapper. Returns `ok=false` if no converter claims
// the key or the encoder fails.
TzDispatchResult dispatch_to_zigbee(const PreparedDefinition& def,
                                     std::string_view key,
                                     const Value& input,
                                     RuntimeContext& ctx,
                                     std::span<std::uint8_t> out_frame);

// Walk `def.bindings[]` + `def.reports[]` and fire the matching
// platform hooks. Invoked by the adapter at device join. Stops at
// first transport failure so subsequent attempts don't pile up.
// Returns true when every spec was accepted.
bool run_configure(const PreparedDefinition& def, RuntimeContext& ctx);

}  // namespace zhc
