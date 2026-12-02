// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 2: shared Tuya converters.
//
// z2m-source: zigbee-herdsman-converters/src/devices/tuya.ts
//             (tuya.modernExtend, fz.tuya_*).

#include "definitions/tuya/_shared.hpp"

#include <span>
#include "definitions/_generic/_shared.hpp"  // ZclWriteSpec / tz_zcl_write_attr

#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "zhc/runtime/dispatch.hpp"

namespace zhc::tuya {

const ::zhc::ConfigStep kConfigStepsTuyaMagicPacket[] = {
    { ::zhc::ConfigStepOp::Read, 1, 0x0000, 0x00, 0,
      kTuyaMagicPacketAttrs, sizeof(kTuyaMagicPacketAttrs), 0 },
};
static_assert(kConfigStepsTuyaMagicPacketCount == std::size(kConfigStepsTuyaMagicPacket));

// ── kReportsOnOff_Nep — genOnOff attribute reporting for switch gangs ──
//
// Mirrors z2m's `reporting.onOff(endpoint)` exactly. In
// zigbee-herdsman-converters/src/lib/reporting.ts:
//   onOff = payload("onOff", 0, repInterval.HOUR, 0)
// i.e. minReportInterval=0, maxReportInterval=3600 (repInterval.HOUR),
// reportableChange=0. (Note: change is 0, not 1 — z2m reports onOff on
// any change with a 0..3600s window.)
//
// The generic Tuya switch parents already BIND genOnOff via kAutoBindings
// but set up no Configure Reporting; z2m's `configure:` for these calls
// `reporting.onOff` on each gang's endpoint. These arrays supply the
// matching ReportingSpec set, one per gang count (1..4 endpoints).
//
// Field order: { endpoint, cluster_id, attr_id, attr_type,
//                min_s, max_s, change, mfg }. attr_type 0x10 = bool.
// genOnOff = cluster 0x0006, onOff attr = 0x0000.
const ::zhc::ReportingSpec kReportsOnOff_1ep[] = {
    { 1, 0x0006, 0x0000, 0x10, 0, 3600, 0, 0 },
};
static_assert(kReportsOnOff_1ep_count == std::size(kReportsOnOff_1ep));

const ::zhc::ReportingSpec kReportsOnOff_2ep[] = {
    { 1, 0x0006, 0x0000, 0x10, 0, 3600, 0, 0 },
    { 2, 0x0006, 0x0000, 0x10, 0, 3600, 0, 0 },
};
static_assert(kReportsOnOff_2ep_count == std::size(kReportsOnOff_2ep));

const ::zhc::ReportingSpec kReportsOnOff_3ep[] = {
    { 1, 0x0006, 0x0000, 0x10, 0, 3600, 0, 0 },
    { 2, 0x0006, 0x0000, 0x10, 0, 3600, 0, 0 },
    { 3, 0x0006, 0x0000, 0x10, 0, 3600, 0, 0 },
};
static_assert(kReportsOnOff_3ep_count == std::size(kReportsOnOff_3ep));

const ::zhc::ReportingSpec kReportsOnOff_4ep[] = {
    { 1, 0x0006, 0x0000, 0x10, 0, 3600, 0, 0 },
    { 2, 0x0006, 0x0000, 0x10, 0, 3600, 0, 0 },
    { 3, 0x0006, 0x0000, 0x10, 0, 3600, 0, 0 },
    { 4, 0x0006, 0x0000, 0x10, 0, 3600, 0, 0 },
};
static_assert(kReportsOnOff_4ep_count == std::size(kReportsOnOff_4ep));

// ── kReportsPlugVIPE_1ep — onOff + electrical (V/I/P) + metering (energy) ──
//
// Single-endpoint smart-plug Configure-Reporting set. onOff + energy
// mirror z2m's lib/reporting.ts defaults; the V/I/P reportable_change
// values mirror z2m's per-device `configure:` for TS011F_plug_1 /
// TS0121_plug, which OVERRIDE the reporting.ts base change of 1 with
// 5 (rmsVoltage) / 50 (rmsCurrent) / 10 (activePower). attr_type bytes:
// 0x10 bool, 0x21 u16, 0x29 s16, 0x25 u48 — per the lumi ZNCZ15LM
// metering-plug precedent.
const ::zhc::ReportingSpec kReportsPlugVIPE_1ep[] = {
    // genOnOff.onOff                        bool  payload("onOff",0,HOUR,0)
    { 1, 0x0006, 0x0000, 0x10, 0, 3600,   0, 0 },
    // haElectricalMeasurement.rmsVoltage   u16   configure: change 5
    { 1, 0x0B04, 0x0505, 0x21, 5, 3600,   5, 0 },
    // haElectricalMeasurement.rmsCurrent   u16   configure: change 50
    { 1, 0x0B04, 0x0508, 0x21, 5, 3600,  50, 0 },
    // haElectricalMeasurement.activePower  s16   configure: change 10
    { 1, 0x0B04, 0x050B, 0x29, 5, 3600,  10, 0 },
    // seMetering.currentSummationDelivered u48   payload("currentSummDelivered",5,HOUR,257)
    { 1, 0x0702, 0x0000, 0x25, 5, 3600, 257, 0 },
};
static_assert(kReportsPlugVIPE_1ep_count == std::size(kReportsPlugVIPE_1ep));

// Cluster-specific command ids on manuSpecificTuya (0xEF00).
namespace {
constexpr std::uint16_t kCmdMcuSyncTime = 0x24;
}  // namespace

bool fz_tuya_mcu_sync_time(const DecodedMessage& msg,
                             const FzConverter&,
                             const PreparedDefinition&,
                             RuntimeContext& ctx,
                             FixedPayload<ZHC_FIXED_PAYLOAD_CAP>&) {
    if (msg.command_id != kCmdMcuSyncTime) return false;
    if (ctx.tuya_sync_time) {
        ctx.tuya_sync_time(ctx.device_index, msg.transaction_sequence);
    }
    return true;
}

extern const FzConverter kFzTuyaMcuSyncTime{
    .family            = FrameFamily::Zcl,
    .cluster           = "manuSpecificTuya",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = kCmdMcuSyncTime,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_tuya_mcu_sync_time },
    .user_config       = nullptr,
};

// ── time_start ─────────────────────────────────────────────────────

namespace {
// z2m v26.125.0 definitions that pass tuyaBase({timeStart}): their fingerprint
// manufacturerNames (and the zigbeeModel of the two that match on one), one
// comment per definition. No name is in both lists, and z2m lists none of
// them in a definition without timeStart. Refresh on a z2m parity catch-up
// (`timeStart: "` in src/devices/*.ts).
constexpr const char* kTimeStart1970[] = {
    // engo EONE
    "_TZE204_djurk6p5",
    // engo EONE-230W (1970 since v26.125.0)
    "_TZE200_awnadkan", "_TZE204_ca3i8m8p",
    // engo EONE-BATB (1970 since v26.125.0)
    "_TZE200_gtouvmvl",
    // engo E40
    "_TZE204_glk6viwg", "_TZE204_lnxdk2ch",
    // essentials _TZE200_i48qyn9s
    "_TZE200_i48qyn9s",
    // giex QT06_1
    "_TZE200_sh1btabb",
    // giex QT06_2
    "_TZE200_7ytb3h8u", "_TZE200_a7sghmms", "_TZE204_7ytb3h8u", "_TZE204_a7sghmms",
    "_TZE284_7ytb3h8u",
    // lidl PSBZS A1
    "_TZE200_htnnfasr",
    // lidl 368308_2010
    "_TZE200_chyvmhay", "_TZE200_uiyqstza",
    // lincukoo SZT04
    "_TZE2841000000_4dosadbh", "_TZE2841000000_mpzuabwk", "_TZE2841000000_rs62zxk8",
    "_TZE284_4dosadbh", "_TZE284_mpzuabwk", "_TZE284_rs62zxk8",
    // lincukoo E02C-Z10T
    "_TZE204_hyt4iucb", "_TZE28C1000000_hyt4iucb",
    // moes ZHT-S03
    "_TZE204_zxkwaztm",
    // moes SFL02-Z-1
    "_TZE200_stvgmdjz", "_TZE200_ydkqbmpt", "_TZE200_z3u99qxt", "_TZE284_stvgmdjz",
    // moes SFL02-Z-2
    "_TZE200_hktk6hze", "_TZE200_tzyy0rtq", "_TZE200_uenof8jd",
    // moes SFL02-Z-3
    "_TZE200_rd8cdssd", "_TZE200_wv9ukqca", "_TZE200_zo0cfekv",
    // moes SFL02-Z-4
    "_TZE200_9dhenr94", "_TZE200_dq8bu0pt", "_TZE200_hmabvy81",
    // moes BHT-002
    "_TZE200_5toc8efa", "_TZE200_aoclfnxz", "_TZE200_u9bfwha0", "_TZE200_ye5jkfsb",
    "_TZE200_ztvwu4nk", "_TZE204_5toc8efa", "_TZE204_aoclfnxz", "_TZE204_u9bfwha0",
    "_TZE284_ye5jkfsb",
    // moes SH4-ZB
    "_TZE200_fhn3negr",
    // moes BRT-100-TRV
    "_TZE200_6y7kyjga", "_TZE200_b6wax7g0", "_TZE200_qsoecqlk",
    // moes ZHT-SR
    "_TZE204_lpedvtvr",
    // moes ZHT-PT01-M-MS
    "_TZE204_x9usygq1",
    // moes ZHT-S01
    "_TZE284_rlytpmij",
    // nedis ZBHTR20WT
    "_TZE200_ne4pikwm", "_TZE284_hcs66axl", "_TZE284_ne4pikwm",
    // neo NAS-WV03B
    "_TZE204_4fblxpma", "_TZE204_nnhwcvbk", "_TZE204_rzrrjkz2", "_TZE204_uab532m0",
    "_TZE204_z7a2jmyy", "_TZE284_4fblxpma", "_TZE284_nnhwcvbk", "_TZE284_rzrrjkz2",
    "_TZE284_uab532m0", "_TZE284_z7a2jmyy",
    // nous SZ-T04
    "_TZE200_c7emyjom", "_TZE200_eanjj2pa", "_TZE200_locansqn", "_TZE200_lve3dvpy",
    "_TZE200_qrztc3ev", "_TZE200_snloy4rw", "_TZE200_ydrdfkim", "_TZE284_locansqn",
    // nous E6
    "_TZE200_nnrfa68v", "_TZE200_wtikaxzs", "_TZE200_zppcgbdj", "_TZE284_wtikaxzs",
    "_TZE2841000000_s4ihi63r",
    // saswell SEA801-Zigbee/SEA802-Zigbee
    "_TYST11_KGbxAXL2", "_TYST11_c88teujp", "_TYST11_caj4jz0i", "_TYST11_yw7cahqs",
    "_TYST11_zuhszj9s", "_TZE200_0dvm9mva", "_TZE200_3yp57tby", "_TZE200_7p8ugv8d",
    "_TZE200_9gvruqf5", "_TZE200_9m4kmbfu", "_TZE200_azqp6ssj", "_TZE200_c88teujp",
    "_TZE200_exfrnlow", "_TZE200_gd4rvykv", "_TZE200_h4cgnbzg", "_TZE200_yw7cahqs",
    "_TZE200_zr9c0day", "_TZE200_zuhszj9s", "_TZE204_3yp57tby", "_TZE2841000000_3yp57tby",
    "_TZE284_0dvm9mva", "_TZE284_3yp57tby", "_TZE284_9m4kmbfu",
    // tech VNTH-T2_v1
    "_TZE204_r7brscr6",
    // tech VNTH-T2_v2
    "_TZE204_p1qrtljn",
    // tuya TS0601_temperature_humidity_sensor_2
    "_TZE200_9yapgbuv", "_TZE200_cirvgep4", "_TZE200_d7lpruvi", "_TZE200_upagmta9",
    "_TZE200_utkemkbs", "_TZE200_yjjdcqsq", "_TZE204_1wnh8bqp", "_TZE204_9yapgbuv",
    "_TZE204_cirvgep4", "_TZE204_d7lpruvi", "_TZE204_jygvp6fk", "_TZE204_ksz749x8",
    "_TZE204_upagmta9", "_TZE204_utkemkbs", "_TZE204_yjjdcqsq", "_TZE284_1wnh8bqp",
    "_TZE284_9yapgbuv", "_TZE284_d7lpruvi", "_TZE284_hdyjyqjm", "_TZE284_ksz749x8",
    "_TZE284_upagmta9", "_TZE284_utkemkbs", "_TZE284_yjjdcqsq",
    // tuya TS0601_temperature_humidity_sensor_3
    "_TZE200_s1xgth2u", "_TZE200_t3xd7l44", "_TZE284_kdqrazmy",
    // tuya ZTH05Z
    "_TZE200_vvmbj46n", "_TZE200_w6n8jeuu", "_TZE2841000000_qf5mzewi", "_TZE284_cwyqwqbf",
    "_TZE284_qf5mzewi", "_TZE284_vvmbj46n",
    // tuya AR331
    "_TZE284_noixx2uz",
    // tuya BHT-209-GCZB
    "_TZE284_4cgmagba",
    // tuya AR331Pro
    "_TZE284_nbv4tdaz",
    // tuya TO-6 W/B
    "_TZE200_rqhnxkqu",
    // tuya TO-WK-1W/B
    "_TZE284_3xnyj4ga",
    // tuya TO-WK-2W/B
    "_TZE284_exfilann",
    // tuya TO-DM-W/B
    "_TZE284_5yah8qx4",
    // tuya BAC-002-ALZB
    "_TZE200_dzuqwsyg", "_TZE204_dzuqwsyg",
    // tuya BAC-001
    "_TZE204_hpkusvom",
    // tuya TS0601_thermostat
    "_TZE200_2atgpdho", "_TZE200_4eeyebrt", "_TZE200_7fqkphoq", "_TZE200_8thwkzxl",
    "_TZE200_8whxpsiw", "_TZE200_9sfg7gm0", "_TZE200_ckud7u2l", "_TZE200_cpmgn2cf",
    "_TZE200_cwnjrr72", "_TZE200_do5qy8zo", "_TZE200_lpwgshtl", "_TZE200_pvvbommb",
    "_TZE200_qjp4ynvi", "_TZE200_rk1wojce", "_TZE200_rndg81sf", "_TZE200_rufdtfyv",
    "_TZE200_xby0s3ta", "_TZE200_ywdxldoj", "_TZE200_znlqjmih", "_TZE284_znlqjmih", "kud7u2l",
    // tuya TV02-Zigbee
    "_TZE200_7yoranx2", "_TZE200_e9ba97vf", "_TZE200_fsow0qsk", "_TZE200_hue3yfsn",
    "_TZE200_husqqvux", "_TZE200_k1tumq4t", "_TZE200_kds0pmmv", "_TZE200_lhzapfg9",
    "_TZE200_lllliz3p", "_TZE200_lnbfnyxd", "_TZE200_mudxchsu", "_TZE200_py4cm3he",
    "_TZE200_sur6q7ko", "_TZE200_wsbfwodu", "_TZE200_x9axofse",
    // tuya TS0601_thermostat_2
    "_TZE200_0hg58wyk",
    // tuya TS0601_thermostat_4
    "_TZE204_pcdmj88b", "_TZE284_pcdmj88b",
    // tuya THAH202001
    "_TZE204_m5r5nlxc",
    // tuya TS0601_thermostat_1
    "_TZE200_a4bpgplm", "_TZE200_bvrlmajk", "_TZE200_dv8abrrz", "_TZE200_z1tyspqw",
    // tuya TRV601
    "_TZE204_cvcu2p6e", "_TZE204_rtrmfadk",
    // tuya TRV602
    "_TZE200_9mjy74mp", "_TZE200_rtrmfadk", "_TZE204_9mjy74mp",
    // tuya TRV603-WZ
    "_TZE284_ymldrmzx",
    // tuya BOT-R15W
    "_TZE284_agcxaw3f",
    // tuya ZWT198/ZWT100-BH
    "_TZE200_viy9ihs7", "_TZE204_gops3slb", "_TZE204_lzriup1j", "_TZE204_oh8y8pv8",
    "_TZE204_xnbkhhdr", "_TZE204_zjhoqbrd", "_TZE284_gops3slb", "_TZE284_xnbkhhdr",
    "_TZE284_zjhoqbrd",
    // tuya TGM50-ZB
    "_TZE204_cvub6xbb", "_TZE204_mwomyz5n", "_TZE284_cvub6xbb", "_TZE28C1000000_cvub6xbb",
    // tuya M8Pro
    "_TZE284_atuj3i0w",
    // tuya JM-TRH-ZGB-V1
    "_TZE200_whkgqxse",
    // tuya TYBAC-006
    "_TZE204_mpbki2zm", "_TZE204_qujphad5",
    // tuya TS0601_floor_thermostat
    "_TZE200_edl8pz1k", "_TZE204_6a4vxfnv", "_TZE204_edl8pz1k",
    // tuya TS0601_thermostat_thermosphere
    "_TZE200_ha0vwoew",
    // tuya TS0601_GTZ10
    "_TZE200_eo6xhfbo", "_TZE200_pbo8cj0z",
    // tuya PO-BOCO-ELEC
    "_TZE204_3q3maeoo", "_TZE204_d6i25bwg",
    // tuya TR-M3Z
    "_TZE204_eekpf0ft", "_TZE284_eekpf0ft",
    // tuya _TZE204_3regm3h6
    "_TZE204_0hcjew5p", "_TZE204_3regm3h6", "_TZE204_6vwfjkcj", "_TZE204_ouy7vpm1",
    "_TZE284_3regm3h6",
    // tuya F3-Pro
    "_TZE284_7zazvlyn", "_TZE284_idn2htgu",
    // tuya TS0601_thermostat_14
    "_TZE204_vjpaih9f", "_TZE284_vjpaih9f",
    // tuya M9Pro
    "_TZE284_iwyqtclw",
    // tuya TS0601_smart_temperature_switch
    "_TZE284_roujjevx",
    // tuya L2-T-F-MF
    "_TZE284_4vbj3fxh",
    // tuya TZE284_aaeasoll
    "_TZE284_aaeasoll",
    // zemismart ZMS-206US-1
    "_TZE204_sa2ueffe", "_TZE204_zuepxzck", "_TZE284_lnyz4a6v",
    // zemismart ZMS-206EU-2
    "_TZE204_3ctwoaip", "_TZE284_3ctwoaip", "_TZE284_dmckrsxg", "_TZE28C1000000_dmckrsxg",
    // zemismart ZMS-206EU-3
    "_TZE204_iyki9kjp", "_TZE204_k7v0eqke", "_TZE284_e4pf6l87", "_TZE284_k7v0eqke",
    "_TZE28C1000000_e4pf6l87",
    // zemismart ZMS-206US-4
    "_TZE204_08qc13ct", "_TZE204_wwaeqnrf", "_TZE204_xibaabmu", "_TZE204_y4jqpry8",
    "_TZE284_wwaeqnrf", "_TZE284_xibaabmu", "_TZE284_y4jqpry8", "_TZE28C1000000_xibaabmu",
    "_TZE28C1000000_y4jqpry8", "_TZE28C1000000_pmbxyf97",
    // tuya TRV602Z (1970 since v26.125.0)
    "_TZE204_ltwbm23f", "_TZE204_qyr2m29i", "_TZE284_ltwbm23f",
    // zemismart ZMZ609-2
    "_TZE284_o409r73p", "_TZE28C1000000_o409r73p",
};
constexpr const char* kTimeStart2000[] = {
    // avatto ME168_AVATTO
    "_TZE200_4aijvczq", "_TZE200_cxakecfo", "_TZE200_r5ksy7qo", "_TZE200_ybsqljjg",
    // avatto TRV26
    "_TZE204_xdtnpp1a", "_TZE284_xdtnpp1a",
    // engo ECB62-ZB
    "_TZE200_oahqgdig", "_TZE200_zaabefnt",
    // evanell EZ200
    "_TZE200_dmfguuli", "_TZE200_rxypyjkw",
    // futurehome TS0601_futurehome_thermostat
    "_TZE200_4hbx5cvx", "_TZE200_e5hpkc6d", "_TZE204_e5hpkc6d",
    // immax 07703L
    "_TZE200_wlosfena", "losfena",
    // mazda TR-M2Z
    "_TZE204_k6rdmisz", "_TZE284_k6rdmisz",
    // moes ZTRV-S01
    "_TZE200_ivdc0kwl",
    // namron 4512752/4512753
    "_TZE204_p3lqqy2r",
    // neo NAS-WV03B2
    "_TZE204_a9ojznj8", "_TZE284_a9ojznj8",
    // rtx ZVG1
    "_TZE200_2wg5qrjy", "_TZE200_81isopgh", "_TZE200_akjefhj5", "_TZE204_qtnjuoae",
    "_TZE284_qtnjuoae", "_TZE284_xuflgcnz",
    // tuya BAB-1413_Pro
    "_TZE204_g2ki0ejr",
    // tuya PO-THCO-EAU
    "_TZE200_tbgecldg", "_TZE204_tbgecldg", "_TZE284_tbgecldg",
    // tuya TS0601_thermostat_3
    "_TZE200_4utwoz2", "_TZE200_4utwozi2", "_TZE200_6rdj8dzm", "_TZE200_9xfjixap",
    "_TZE200_bvu2wnxz", "_TZE200_d3z1ukqw", "_TZE200_jkfbph7l", "_TZE200_ow09xlxm",
    "_TZE200_rv6iuyxb", "_TZE200_rxntag7i", "_TZE200_rxq4iti9", "_TZE200_suxywabt",
    "_TZE200_yqgbrdyo", "_TZE204_o3x45p96", "_TZE204_ogx8u5z6", "_TZE284_c6wv4xyo",
    "_TZE284_o3x45p96", "_TZE284_ogx8u5z6", "_TZE284_p3dbf6qs", "_TZE284_rv6iuyxb",
    // tuya TS0601_thermostat_5
    "_TZE200_hvaxb2tc", "_TZE200_p3dbf6qs",
    // tuya HT-08
    "_TYST11_wv90ladg", "_TZE200_wv90ladg",
    // tuya HT-10
    "_TYST11_2dpplnsn", "_TZE200_2dpplnsn",
    // tuya ZHT-002
    "_TZE204_xalsoe3m",
    // tuya HY08WE
    "_TZE200_znzs7yaw",
    // tuya ZWT07
    "_TZE200_g9a3awaj",
    // tuya X5H-GB-B
    "_TZE200_2ekuz3dz",
    // tuya TE-1Z
    "_TZE284_khah2lkr",
    // tuya PRO-900Z
    "_TZE204_tagezcph",
    // tuya AE-940K
    "_TZE200_wem3gxyx",
    // tuya AE-720K
    "_TZE284_mul9abs3",
    // woox R7067
    "_TZE200_wnvhlcgl",
};

bool listed(std::span<const char* const> names, const char* key) {
    for (const char* n : names) {
        if (std::strcmp(n, key) == 0) return true;
    }
    return false;
}
}  // namespace

std::uint8_t time_start(const PreparedDefinition& def,
                        const char* manufacturer_name,
                        const char* model_id) {
    if (def.tuya_time_start) return def.tuya_time_start;
    const char* const keys[] = {manufacturer_name, model_id};
    for (const char* key : keys) {
        if (!key) continue;
        if (listed(kTimeStart1970, key)) return 1;
        if (listed(kTimeStart2000, key)) return 2;
    }
    return 0;
}

namespace {
// Fingerprints of every z2m definition whose tuyaBase({...}) sets
// `forceTimeUpdates: true`: 65 definitions in 14 files of
// zigbee-herdsman-converters v26.139.0 src/devices/ (63 with the flag in
// their own tuyaBase, tuya.ts alone has 32; giex.ts spreads one template
// carrying it into its two). Hand-maintained like the rest of this file: no
// generator feeds it.
// Names are the definition's fingerprint manufacturerNames and whiteLabel
// fingerprints, all `_T...`. The bare zigbeeModel names the script below also
// prints (neo `0yu2xgi`, `1blo2bj`, `lrfgpny`, `q76rtoa9`, tuya `kud7u2l`,
// `TS0049`) are left out: a modelID key would also flag the unflagged
// definitions that share the modelID (TS0049 has three), and those names never
// match a manufacturerName. Re-collect at the next parity round with (from
// z2m's src/devices; the output has one line per definition):
//
//   node -e '
//   const fs = require("fs");
//   for (const f of fs.readdirSync(".").filter((f) => f.endsWith(".ts")))
//     for (const b of fs.readFileSync(f, "utf8").split(/^    \{$/m)) {
//       // giex.ts keeps the flag in a template its two defs spread
//       if (!/forceTimeUpdates: true|\.\.\.exportTemplates\.giex/.test(b)) continue;
//       const re = /tuya\.fingerprint\("[^"]+", \[([^\]]*)\]|zigbeeModel: \[([^\]]*)\]|manufacturerName: ("[^"]+")|tuya\.whitelabel\([^[]*\[([^\]]*)\]/g;
//       const names = [...b.matchAll(re)].flatMap((m) => m.slice(1).filter(Boolean).join(",").match(/"[^"]+"/g));
//       if (names.length) console.log(f, /model: "([^"]+)"/.exec(b)[1], [...new Set(names)].sort().join(" "));
//     }'
//
// Cross-check: `grep -c 'forceTimeUpdates: true' *.ts` totals 64 (63
// definitions + the giex template). 41 of the 65 set a timeStart; the other
// 24 are listed too, but z2m pushes nothing while timeStart is "off".
constexpr const char* kForceTimeUpdates[] = {
    // avatto TRV26
    "_TZE204_xdtnpp1a", "_TZE284_xdtnpp1a",
    // avatto 1443ZK
    "_TZE284_16m4bgsv",
    // avatto TRV60_thermostat
    "_TZE284_ty5neqqo",
    // avatto ZWT100
    "_TZE204_aaeaifez", "_TZE284_aaeaifez", "_TZE28C1000000_aaeaifez",
    // avatto ZSD20
    "_TZE284_uqzwwjas", "_TZE284_zeeqkb0p",
    // avatto ZOT60
    "_TZ3218_fv20refe", "_TZ3218_o1slgs0r", "_TZ3218_pfnjjx6a",
    // engo EONE
    "_TZE204_djurk6p5",
    // engo E40
    "_TZE204_glk6viwg", "_TZE204_lnxdk2ch",
    // fantem ZB006-X
    "_TZ3210_ebbfkvoy", "_TZ3210_lfbz816s",
    // giex QT06_1
    "_TZE200_sh1btabb",
    // giex QT06_2
    "_TZE200_7ytb3h8u", "_TZE200_a7sghmms", "_TZE204_7ytb3h8u", "_TZE204_a7sghmms",
    "_TZE284_7ytb3h8u",
    // gluon ST001
    "_TZE200_d2nady2a", "_TZE204_d2nady2a",
    // lidl PSBZS
    "_TZE200_htnnfasr",
    // lidl 368308_2010
    "_TZE200_chyvmhay", "_TZE200_uiyqstza",
    // lincukoo SZT04
    "_TZE2841000000_4dosadbh", "_TZE2841000000_mpzuabwk", "_TZE2841000000_rs62zxk8",
    "_TZE284_4dosadbh", "_TZE284_mpzuabwk", "_TZE284_rs62zxk8",
    // lincukoo E02C-Z10T
    "_TZE204_hyt4iucb", "_TZE28C1000000_hyt4iucb",
    // moes BHT-002
    "_TZE200_5toc8efa", "_TZE200_aoclfnxz", "_TZE200_u9bfwha0", "_TZE200_ye5jkfsb",
    "_TZE200_ztvwu4nk", "_TZE204_5toc8efa", "_TZE204_aoclfnxz", "_TZE204_u9bfwha0",
    "_TZE284_ye5jkfsb",
    // moes ZTS-EU_1gang
    "_TZE200_amp6tsvy", "_TZE200_tviaymwx",
    // moes ZTS-EU_2gang
    "_TZE200_g1ib5ldv",
    // moes ZTS-EU_3gang
    "_TZE200_tz32mtza",
    // moes ZTS-EU_4gang
    "_TZE200_1ozguk6x",
    // moes SH4-ZB
    "_TZE200_fhn3negr",
    // moes BRT-100-TRV
    "_TZE200_6y7kyjga", "_TZE200_b6wax7g0", "_TZE200_qsoecqlk",
    // moes ZTS-EUR-C
    "_TZE200_127x7wnl", "_TZE200_nhyj64w2", "_TZE204_5slehgeo", "_TZE284_5slehgeo",
    // moes ZHT-S01
    "_TZE284_rlytpmij",
    // neo NAS-AB02B0
    "_TZE200_d0yu2xgi",
    // neo NAS-AB02B2
    "_TZE200_t1blo2bj", "_TZE204_q76rtoa9", "_TZE204_t1blo2bj",
    // nous SZ-T04
    "_TZE200_c7emyjom", "_TZE200_eanjj2pa", "_TZE200_locansqn", "_TZE200_lve3dvpy",
    "_TZE200_qrztc3ev", "_TZE200_snloy4rw", "_TZE200_ydrdfkim", "_TZE284_locansqn",
    // nous E6
    "_TZE200_nnrfa68v", "_TZE200_wtikaxzs", "_TZE200_zppcgbdj", "_TZE2841000000_s4ihi63r",
    "_TZE284_wtikaxzs",
    // rtx ZVG1
    "_TZE200_2wg5qrjy", "_TZE200_81isopgh", "_TZE200_akjefhj5", "_TZE204_qtnjuoae",
    "_TZE284_qtnjuoae", "_TZE284_xuflgcnz",
    // tech VNTH-T2_v1
    "_TZE204_r7brscr6",
    // tech VNTH-T2_v2
    "_TZE204_p1qrtljn",
    // tuya TS0601_temperature_humidity_sensor_3
    "_TZE200_s1xgth2u", "_TZE200_t3xd7l44", "_TZE284_kdqrazmy",
    // tuya TS0601_temperature_humidity_sensor_4
    "_TZE284_9ern5sfh",
    // tuya ZB-DG03
    "_TZE204_v6iczj35",
    // tuya BHT-209-GCZB
    "_TZE284_4cgmagba",
    // tuya BAC-002-ALZB
    "_TZE200_dzuqwsyg", "_TZE204_dzuqwsyg",
    // tuya BAC-001
    "_TZE204_hpkusvom",
    // tuya TS0601_human_presence
    "_TZE204_debczeci", "_TZE284_1lvln0x6", "_TZE284_debczeci",
    // tuya TS0601_thermostat
    "_TZE200_2atgpdho", "_TZE200_4eeyebrt", "_TZE200_7fqkphoq", "_TZE200_8thwkzxl",
    "_TZE200_8whxpsiw", "_TZE200_9sfg7gm0", "_TZE200_ckud7u2l", "_TZE200_cpmgn2cf",
    "_TZE200_cwnjrr72", "_TZE200_do5qy8zo", "_TZE200_lpwgshtl", "_TZE200_pvvbommb",
    "_TZE200_qjp4ynvi", "_TZE200_rk1wojce", "_TZE200_rndg81sf", "_TZE200_rufdtfyv",
    "_TZE200_xby0s3ta", "_TZE200_ywdxldoj", "_TZE200_znlqjmih", "_TZE284_znlqjmih",
    // tuya TV02-Zigbee
    "_TZE200_7yoranx2", "_TZE200_e9ba97vf", "_TZE200_fsow0qsk", "_TZE200_hue3yfsn",
    "_TZE200_husqqvux", "_TZE200_k1tumq4t", "_TZE200_kds0pmmv", "_TZE200_lhzapfg9",
    "_TZE200_lllliz3p", "_TZE200_lnbfnyxd", "_TZE200_mudxchsu", "_TZE200_py4cm3he",
    "_TZE200_sur6q7ko", "_TZE200_wsbfwodu", "_TZE200_x9axofse",
    // tuya TS0601_thermostat_2
    "_TZE200_0hg58wyk",
    // tuya TS0601_thermostat_4
    "_TZE204_pcdmj88b", "_TZE284_pcdmj88b",
    // tuya THAH202001
    "_TZE204_m5r5nlxc",
    // tuya TS0601_thermostat_1
    "_TZE200_a4bpgplm", "_TZE200_bvrlmajk", "_TZE200_dv8abrrz", "_TZE200_z1tyspqw",
    // tuya TRV601
    "_TZE204_cvcu2p6e", "_TZE204_rtrmfadk",
    // tuya TRV602
    "_TZE200_9mjy74mp", "_TZE200_rtrmfadk", "_TZE204_9mjy74mp",
    // tuya TRV603-WZ
    "_TZE284_ymldrmzx",
    // tuya TS0601_smoke_co
    "_TZE2841000000_6ycgarab", "_TZE284_6ycgarab", "_TZE284_aoah6bv8",
    // tuya 119710
    "_TZE284_xr5yfele",
    // tuya YSR-MINI-Z
    "_TZ3000_g9g2xnch", "_TZ3000_pcqjmcud",
    // tuya JM-TRH-ZGB-V1
    "_TZE200_whkgqxse",
    // tuya KCTW1Z
    "_TZ3000_itnrsufe",
    // tuya TS0601_human_presence_sensor
    "_TZE200_0u3bj3rc", "_TZE200_mx6u6l4y", "_TZE200_v6ossqfy",
    // tuya TYBAC-006
    "_TZE204_mpbki2zm", "_TZE204_qujphad5",
    // tuya TS0601_GTZ10
    "_TZE200_eo6xhfbo", "_TZE200_pbo8cj0z",
    // tuya ME201WZ
    "_TZE2841000000_7uqwvoua", "_TZE2841000000_kyyu8rbj", "_TZE284_kyyu8rbj", "_TZE284_mxujdmxo",
    // tuya TLC2206
    "_TZE200_lvkk0hdg",
    // tuya 872WZ
    "_TZE204_7yyuo8sr",
    // tuya TS0601_thermostat_6
    "_TZE284_cgr0rhza",
    // tuya 07P4
    "_TZE284_0or4eirj",
    // tuya F3-Pro
    "_TZE284_7zazvlyn", "_TZE284_idn2htgu",
    // tuya TS0601_thermostat_14
    "_TZE204_vjpaih9f", "_TZE284_vjpaih9f",
    // zemismart ZMZ609-2
    "_TZE284_o409r73p", "_TZE28C1000000_o409r73p",
};
}  // namespace

bool force_time_updates(const PreparedDefinition& /*def*/,
                        const char* manufacturer_name,
                        const char* model_id) {
    const char* const keys[] = {manufacturer_name, model_id};
    for (const char* key : keys) {
        if (key && listed(kForceTimeUpdates, key)) return true;
    }
    return false;
}

// ── fz_tuya_datapoints ─────────────────────────────────────────────

namespace {

bool emit_from_entry(const TuyaDpMapEntry& e,
                      const Value& raw,
                      RuntimeContext& ctx,
                      FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // A multi-key expander replaces the per-type emit entirely: the datapoints
    // that need one pack several values into a single payload, so there is no
    // single `out_key` for the built-in path to fill. See TuyaDpExpandFn.
    if (e.expand) return e.expand(e, raw, ctx, out);

    switch (e.type) {
        case TuyaDpType::Enum: {
            if (!e.enum_table || e.enum_count == 0) {
                out.put(e.out_key, raw);
                return true;
            }
            if (raw.type != ValueType::Uint) return false;
            // Enum→bool fan-out: emit Bool true when the raw enum value is
            // listed in the table (the "alarm" set), false otherwise. Lets a
            // state enum DP feed a boolean alarm key alongside its string row.
            if (e.flags & kTuyaDpFlagEnumBool) {
                bool hit = false;
                for (std::uint8_t j = 0; j < e.enum_count; ++j) {
                    if (e.enum_table[j].value == raw.u) { hit = true; break; }
                }
                if (e.flags & kTuyaDpFlagInvertBool) hit = !hit;
                Value v{}; v.type = ValueType::Bool; v.b = hit;
                out.put(e.out_key, v);
                return true;
            }
            for (std::uint8_t j = 0; j < e.enum_count; ++j) {
                if (e.enum_table[j].value == raw.u) {
                    Value v{}; v.type = ValueType::StringRef;
                    v.str = e.enum_table[j].label;
                    out.put(e.out_key, v);
                    return true;
                }
            }
            return false;  // unmapped enum value
        }
        case TuyaDpType::Numeric: {
            if (raw.type != ValueType::Int) return false;
            std::int64_t v_int = raw.i;
            if ((e.flags & kTuyaDpFlagNumericLookup) && e.enum_table) {
                for (std::uint8_t j = 0; j < e.enum_count; ++j) {
                    if (static_cast<std::int64_t>(e.enum_table[j].value) == v_int) {
                        Value v{}; v.type = ValueType::StringRef;
                        v.str = e.enum_table[j].label;
                        out.put(e.out_key, v);
                        return true;
                    }
                }
                return false;  // unmapped number, as upstream
            }
            if ((e.flags & kTuyaDpFlagSigned8) && v_int >= 128) v_int -= 256;
            if (e.flags & kTuyaDpFlagSigned16) v_int = static_cast<std::int16_t>(v_int & 0xFFFF);
            if (e.flags & kTuyaDpFlagInvertPosition) {
                // F30 (FINDINGS.md): clamp to [0,100] — a malformed cover
                // position must not surface as a negative/garbage percent.
                if (v_int < 0)   v_int = 0;
                if (v_int > 100) v_int = 100;
                v_int = 100 - v_int;
            }
            // Float divisor takes precedence (e.g. ZVG1 fl-oz → L
            // via /33.814). Default 0.0 falls through to int path.
            if (e.divisor_f != 0.0f) {
                Value v{}; v.type = ValueType::Float;
                v.f = static_cast<float>(v_int) / e.divisor_f;
                out.put(e.out_key, v);
                return true;
            }
            const std::int32_t d = e.divisor == 0 ? 1 : e.divisor;
            if (d == 1) {
                Value v{}; v.type = ValueType::Int; v.i = v_int;
                out.put(e.out_key, v);
            } else if (d < 0) {
                Value v{}; v.type = ValueType::Int;
                v.i = v_int * static_cast<std::int64_t>(-d);
                out.put(e.out_key, v);
            } else {
                Value v{}; v.type = ValueType::Float;
                v.f = static_cast<float>(v_int) / static_cast<float>(d);
                out.put(e.out_key, v);
            }
            return true;
        }
        case TuyaDpType::Bool: {
            // Accept a truthy 1-byte payload whatever the device wire-typed it
            // as, not only DP type Bool. Tuya firmwares are inconsistent here:
            // the same logical on/off datapoint ships as BOOL on one batch and
            // ENUM (or a 4-byte VALUE) on another, and `decode_tuya_dp` maps
            // those to Uint / Int rather than Bool. The old strict check
            // dropped every such report on the floor — silently, since an
            // abstaining converter is indistinguishable from "nothing to say".
            //
            // z2m hit the same wall and fixed it upstream in v26.100.0 by
            // switching `alarm_switch` on TRV601 / TRV602 / TS0601_thermostat_1
            // from `valueConverter.onOff` (a strict {ON:true,OFF:false} lookup)
            // to `valueConverter.onOffNotStrict` (`v ? "ON" : "OFF"`). Nine
            // embedded-zhc definitions cover those three models.
            //
            // This also makes the `kTuyaDpFlagBoolEnum` contract true for the
            // first time: its documented purpose is to decode "regardless of
            // the device wire-typing it bool or enum", but the strict check
            // above returned before the flag was ever consulted.
            bool b;
            switch (raw.type) {
                case ValueType::Bool: b = raw.b;      break;
                case ValueType::Uint: b = raw.u != 0; break;
                case ValueType::Int:  b = raw.i != 0; break;
                default: return false;
            }
            if (e.flags & kTuyaDpFlagInvertBool) b = !b;
            // Bool→string fan-out (z2m lookup over a boolean DP): match the
            // boolean (keyed 0/1) against the enum table and emit StringRef.
            if ((e.flags & kTuyaDpFlagBoolEnum) && e.enum_table &&
                e.enum_count != 0) {
                const std::uint64_t key = b ? 1u : 0u;
                for (std::uint8_t j = 0; j < e.enum_count; ++j) {
                    if (e.enum_table[j].value == key) {
                        Value v{}; v.type = ValueType::StringRef;
                        v.str = e.enum_table[j].label;
                        out.put(e.out_key, v);
                        return true;
                    }
                }
                return false;  // unmapped boolean — abstain
            }
            Value v{}; v.type = ValueType::Bool; v.b = b;
            out.put(e.out_key, v);
            return true;
        }
        default:
            // Moes weekly Program (DP101 moesSchedule, BHT-002 family): a
            // 36-byte Raw payload = 3 day-groups [weekdays, saturday, sunday],
            // each 4 periods × [hour, minute, temp*2]. Emit ONE round-trippable
            // string `program` = three 4-period groups joined by " | ", each
            // period "HH:MM/T.t" (reuses the kTuyaDpFlagScheduleDay shape).
            if (e.flags & kTuyaDpFlagMoesSchedule) {
                if (raw.type != ValueType::BytesRef ||
                    raw.bytes.size() < 36) {
                    return false;  // wrong shape — abstain, no partial emit
                }
                const auto* b = raw.bytes.data();
                // 12 periods: ~138 chars canonical, <=172 worst-case when
                // garbage bytes widen %02u to 3 digits. tmp[192] keeps margin.
                char tmp[192];
                int off = 0;
                bool ok = true;
                for (int g = 0; g < 3 && ok; ++g) {
                    if (g != 0) {
                        const int n = std::snprintf(tmp + off,
                            sizeof(tmp) - static_cast<std::size_t>(off), " | ");
                        if (n <= 0) { ok = false; break; }
                        off += n;
                    }
                    for (int p = 0; p < 4 && ok; ++p) {
                        const int base = (g * 4 + p) * 3;
                        const int n = std::snprintf(tmp + off,
                            sizeof(tmp) - static_cast<std::size_t>(off),
                            p == 0 ? "%02u:%02u/%.1f" : " %02u:%02u/%.1f",
                            b[base], b[base + 1], b[base + 2] / 2.0);
                        if (n <= 0 ||
                            static_cast<std::size_t>(off + n) >= sizeof(tmp)) {
                            ok = false; break;
                        }
                        off += n;
                    }
                }
                if (!ok || off <= 0) return false;
                const char* s = ctx.alloc_str(tmp,
                    static_cast<std::size_t>(off));
                if (!s) return false;
                Value v{}; v.type = ValueType::StringRef; v.str = s;
                out.put(e.out_key, v);
                return true;
            }
            // Saswell day schedule (DP 123..129): [mode:1] + 4 × [minutes BE,
            // temp×10 BE]. Same "HH:MM/T.t" string as the other schedule
            // codecs; the tz side turns it back into the DP 109 frame. A day
            // with fewer than four periods is stored padded with its last
            // one, so trailing repeats are printed once: the text then passes
            // the encoder's strictly-ascending check and the encoder pads it
            // back, keeping a decode → encode round trip byte-identical (the
            // temperature is printed from the integer tenths).
            if (e.flags & kTuyaDpFlagSaswellSchedule) {
                if (raw.type != ValueType::BytesRef || raw.bytes.size() < 17) {
                    return false;  // wrong shape — abstain, no partial emit
                }
                const auto* b = raw.bytes.data() + 1;   // skip the mode byte
                int periods = 4;
                while (periods > 1 &&
                       std::memcmp(b + (periods - 1) * 4, b + (periods - 2) * 4, 4) == 0) {
                    --periods;
                }
                char tmp[96];                           // 43 canonical; garbage widens
                int off = 0;
                for (int prd = 0; prd < periods; ++prd) {
                    const unsigned mins = (static_cast<unsigned>(b[prd * 4]) << 8) | b[prd * 4 + 1];
                    const unsigned t10  = (static_cast<unsigned>(b[prd * 4 + 2]) << 8) | b[prd * 4 + 3];
                    const int n = std::snprintf(tmp + off,
                        sizeof(tmp) - static_cast<std::size_t>(off),
                        prd == 0 ? "%02u:%02u/%u.%u" : " %02u:%02u/%u.%u",
                        mins / 60, mins % 60, t10 / 10, t10 % 10);
                    if (n <= 0 || static_cast<std::size_t>(off + n) >= sizeof(tmp)) {
                        return false;
                    }
                    off += n;
                }
                const char* s = ctx.alloc_str(tmp, static_cast<std::size_t>(off));
                if (!s) return false;
                Value v{}; v.type = ValueType::StringRef; v.str = s;
                out.put(e.out_key, v);
                return true;
            }
            // Schedule day: 4 × [h, m, t*2]. Some devices reuse the same DP
            // for schedule frames and a short non-schedule value (e.g. TRV26
            // DP17 carries either open_window_time or schedule_monday). Use
            // content shape to disambiguate: a schedule-day entry MUST see a
            // 12+ byte BytesRef payload, otherwise it has to abstain so the
            // sibling non-schedule entry on the same DP can claim the value.
            if (e.flags & kTuyaDpFlagScheduleDay) {
                if (raw.type != ValueType::BytesRef ||
                    raw.bytes.size() < 12) {
                    return false;
                }
                // Per-dispatch arena: a 4-period TRV schedule arriving
                // as four back-to-back DP frames previously overwrote
                // earlier slots in a 4-entry static ring. Per-dispatch
                // lifetime is the right shape — the StringRef only
                // needs to outlive the DispatchResult merge.
                char tmp[64];
                const auto* b = raw.bytes.data();
                const int n = std::snprintf(tmp, sizeof(tmp),
                    "%02u:%02u/%.1f %02u:%02u/%.1f "
                    "%02u:%02u/%.1f %02u:%02u/%.1f",
                    b[0], b[1], b[2] / 2.0,
                    b[3], b[4], b[5] / 2.0,
                    b[6], b[7], b[8] / 2.0,
                    b[9], b[10], b[11] / 2.0);
                if (n <= 0) return false;
                const std::size_t slen =
                    static_cast<std::size_t>(n) >= sizeof(tmp)
                        ? sizeof(tmp) - 1
                        : static_cast<std::size_t>(n);
                const char* s = ctx.alloc_str(tmp, slen);
                if (!s) return false;
                Value v{}; v.type = ValueType::StringRef; v.str = s;
                out.put(e.out_key, v);
                return true;
            }
            out.put(e.out_key, raw);
            return true;
    }
}

}  // namespace

bool fz_tuya_datapoints(std::span<const TuyaDpRecord> dps,
                         const DecodedMessage&,
                         const FzConverter& self,
                         const PreparedDefinition&,
                         RuntimeContext& ctx,
                         FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const auto* map = static_cast<const TuyaDatapointMap*>(self.user_config);
    if (!map || !map->entries || map->count == 0) return false;

    bool emitted = false;
    for (const auto& rec : dps) {
        Value val{};
        bool decoded = false;
        // Multiple entries may share a dp_id (intentional fan-out, e.g.
        // TRV60 DP36 = frost_protection + scale_protection, or content-
        // disjoint pairs like TRV26 DP17 = open_window_time + schedule_monday).
        // Decode the wire payload once, then fire every matching entry —
        // emit_from_entry will return false for entries whose decoder
        // doesn't match the payload shape so they abstain.
        for (std::uint8_t i = 0; i < map->count; ++i) {
            const auto& entry = map->entries[i];
            if (entry.dp_id != rec.dp_id) continue;
            if (!decoded) {
                if (!decode_tuya_dp(rec, val)) break;  // malformed — skip DP
                decoded = true;
            }
            if (emit_from_entry(entry, val, ctx, out)) emitted = true;
        }
    }
    return emitted;
}

extern const FzConverter kFzTuyaDatapoints{
    .family            = FrameFamily::TuyaDp,
    .cluster           = "manuSpecificTuya",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .tuya_fn = fz_tuya_datapoints },
    .user_config       = nullptr,
};

bool definition_decodes_dp(const PreparedDefinition& def, std::uint8_t dp_id) {
    for (std::uint8_t i = 0; i < def.from_zigbee_count; ++i) {
        const FzConverter* c = def.from_zigbee[i];
        if (!c || c->family != FrameFamily::TuyaDp || c->fn.tuya_fn != &fz_tuya_datapoints) continue;
        const auto* map = static_cast<const TuyaDatapointMap*>(c->user_config);
        if (!map || !map->entries) continue;
        for (std::uint8_t j = 0; j < map->count; ++j) {
            if (map->entries[j].dp_id == dp_id) return true;
        }
    }
    return false;
}

// ── Non-DP Tuya attribute converters ───────────────────────────────

namespace {

struct EnumAttrConfig {
    std::uint16_t        attr_id;
    const char*          out_key;
    const TuyaEnumEntry* table;
    std::uint8_t         count;
};

bool decode_enum_attr(const DecodedMessage& msg,
                      const EnumAttrConfig& cfg,
                      FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // Match foundation.cpp's `format_decimal_key` shape exactly — if
    // the parser ever changes how it stringifies unknown attr ids,
    // both sites move together. 5 digits + NUL fits a u16 worst case.
    char buf[8];
    const int n = std::snprintf(buf, sizeof(buf), "%u",
                                  static_cast<unsigned>(cfg.attr_id));
    if (n <= 0 || static_cast<std::size_t>(n) >= sizeof(buf)) return false;

    const Value* found = msg.payload.find(buf);
    if (!found) return false;

    std::uint64_t raw;
    if (found->type == ValueType::Uint)     raw = found->u;
    else if (found->type == ValueType::Int) raw = static_cast<std::uint64_t>(found->i);
    else return false;

    for (std::uint8_t i = 0; i < cfg.count; ++i) {
        if (cfg.table[i].value == raw) {
            Value o{}; o.type = ValueType::StringRef;
            o.str = cfg.table[i].label;
            out.put(cfg.out_key, o);
            return true;
        }
    }
    return false;
}

// z2m tuyaFz.power_on_behavior_1 (genOnOff 0x8002 moesStartUpOnOff).
// There is no "toggle" on this attribute.
constexpr TuyaEnumEntry kPowerOnBehaviorTable[] = {
    {0, "off"}, {1, "on"}, {2, "previous"},
};
constexpr EnumAttrConfig kPowerOnBehaviorCfg{
    0x8002, "power_on_behavior", kPowerOnBehaviorTable, 3,
};

// z2m tuyaFz.indicator_mode (genOnOff 0x8001 tuyaBacklightMode).
constexpr TuyaEnumEntry kIndicatorModeTable[] = {
    {0, "off"}, {1, "off/on"}, {2, "on/off"}, {3, "on"},
};
constexpr EnumAttrConfig kIndicatorModeCfg{
    0x8001, "indicator_mode", kIndicatorModeTable, 4,
};

// z2m tuyaFz.backlight_mode_off_normal_inverted — same attr 0x8001 as
// indicator_mode, other labels; a def wires one or the other.
constexpr TuyaEnumEntry kBacklightModeTable[] = {
    {0, "off"}, {1, "normal"}, {2, "inverted"},
};
constexpr EnumAttrConfig kBacklightModeCfg{
    0x8001, "backlight_mode", kBacklightModeTable, 3,
};

constexpr TuyaEnumEntry kOperationModeTable[] = {
    {0, "command"}, {1, "event"},
};
constexpr EnumAttrConfig kOperationModeCfg{
    0x8004, "operation_mode", kOperationModeTable, 2,
};

}  // namespace

bool fz_tuya_power_on_behavior(const DecodedMessage& msg,
                                 const FzConverter&,
                                 const PreparedDefinition&,
                                 RuntimeContext&,
                                 FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    return decode_enum_attr(msg, kPowerOnBehaviorCfg, out);
}

bool fz_tuya_indicator_mode(const DecodedMessage& msg,
                              const FzConverter&,
                              const PreparedDefinition&,
                              RuntimeContext&,
                              FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    return decode_enum_attr(msg, kIndicatorModeCfg, out);
}

bool fz_tuya_backlight_mode(const DecodedMessage& msg,
                             const FzConverter&,
                             const PreparedDefinition&,
                             RuntimeContext&,
                             FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    return decode_enum_attr(msg, kBacklightModeCfg, out);
}

bool fz_tuya_operation_mode(const DecodedMessage& msg,
                              const FzConverter&,
                              const PreparedDefinition&,
                              RuntimeContext&,
                              FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    return decode_enum_attr(msg, kOperationModeCfg, out);
}

// ── Unified Tuya action converter ──────────────────────────────────────
//
// One decode path covering every cmd a Tuya scene switch, button remote
// or bound controller can send on cluster genOnOff:
//
//   cmd 0x00 / 0x01 / 0x02 — off / on / toggle (bound-controller frames)
//   cmd 0xFD `tuyaAction`  — byte 0/1/2 → single / double / hold
//   cmd 0xFC `tuyaAction2` — byte 0/1   → rotate_right / rotate_left
//
// MUTUALLY EXCLUSIVE with `fz_tuya_switch_scene` (which also matches
// cmd 0xFD on genOnOff). Pick one or the other per device, never both.
//
// Output format is selected by `TuyaActionConfig::prefix_with_endpoint`,
// stored in `FzConverter::user_config`:
//
//   flat   — emit `"single"`, `"off"`, `"rotate_right"`, … (no prefix)
//   per-ep — emit `"1_single"`, `"2_off"`, `"3_rotate_right"`, …
//
// Two pre-baked converter symbols are exported (`kFzTuyaActionFlat`,
// `kFzTuyaActionPerEp`). Three legacy symbols
// (`kFzTuyaOnOffAction`, `kFzTuyaMultiAction`, `kFzTuyaButtonAction`)
// are kept as separate FzConverter objects pointing at the same
// underlying function with the historically-correct config so existing
// auto-generated device files compile unchanged.

namespace {

enum class ActKind : std::uint8_t {
    Off = 0, On, Toggle, Single, Double, Hold, RotateRight, RotateLeft,
    Count
};

constexpr const char* const kBareLabels[
    static_cast<std::size_t>(ActKind::Count)] = {
    "off", "on", "toggle", "single", "double", "hold",
    "rotate_right", "rotate_left",
};

// Indexed by [src_endpoint - 1][ActKind]. 8 endpoints × 8 kinds.
// Static rodata, ~512 B; the strings outlive any FixedPayload that
// borrows them via Value::StringRef.
constexpr const char* const kEpLabels[8][
    static_cast<std::size_t>(ActKind::Count)] = {
    {"1_off","1_on","1_toggle","1_single","1_double","1_hold","1_rotate_right","1_rotate_left"},
    {"2_off","2_on","2_toggle","2_single","2_double","2_hold","2_rotate_right","2_rotate_left"},
    {"3_off","3_on","3_toggle","3_single","3_double","3_hold","3_rotate_right","3_rotate_left"},
    {"4_off","4_on","4_toggle","4_single","4_double","4_hold","4_rotate_right","4_rotate_left"},
    {"5_off","5_on","5_toggle","5_single","5_double","5_hold","5_rotate_right","5_rotate_left"},
    {"6_off","6_on","6_toggle","6_single","6_double","6_hold","6_rotate_right","6_rotate_left"},
    {"7_off","7_on","7_toggle","7_single","7_double","7_hold","7_rotate_right","7_rotate_left"},
    {"8_off","8_on","8_toggle","8_single","8_double","8_hold","8_rotate_right","8_rotate_left"},
};

struct TuyaActionConfig {
    bool prefix_with_endpoint;
};

constexpr TuyaActionConfig kCfgActFlat  { /*prefix=*/false };
constexpr TuyaActionConfig kCfgActPerEp { /*prefix=*/true  };

// ── Retransmit dedup ──────────────────────────────────────────────
//
// Tuya scene-switch buttons retransmit each press 2-3× with the SAME
// transaction-sequence byte. Without dedup, rules fire 2-3× per press.
// z2m solves this with `utils.hasAlreadyProcessedMessage` keyed on
// `(ieee, tsn)` inside an ~500 ms window. We mirror the shape but key
// on `RuntimeContext::device_index` with an 800 ms window — Tuya retx
// spacing exceeds typical Zigbee retry intervals.
//
// State lives on `DeviceRuntimeState` so each device has its own slot
// (no cross-device interference, no test-order coupling). Devices
// without a backing store (host fixtures with no RuntimeStore wired)
// skip dedup and surface every frame. device_index 0 is a real device
// (the hub gives it to the first device it hears after boot) and dedups
// like any other.

constexpr std::uint32_t kDedupWindowMs = 800;

bool is_action_retransmit(RuntimeContext& ctx,
                           std::uint8_t   tsn,
                           std::uint32_t  now_ms) {
    DeviceRuntimeState* st = ctx.device_state();
    if (!st) return false;
    if (st->tuya_action_seen) {
        const std::uint32_t age = now_ms - st->tuya_action_last_ms;
        if (st->tuya_action_last_tsn == tsn && age < kDedupWindowMs) {
            // Refresh timestamp so a stuck retx burst stays suppressed
            // even past the initial window.
            st->tuya_action_last_ms = now_ms;
            return true;
        }
    }
    st->tuya_action_last_tsn = tsn;
    st->tuya_action_last_ms  = now_ms;
    st->tuya_action_seen     = true;
    return false;
}

}  // namespace

// Test-only: per-device state lives on DeviceRuntimeState which the
// test harness already resets between cases — this hook stays as a
// no-op so existing test_ts0044.cpp forward declarations keep
// compiling. Once those tests are updated to call DeviceRuntimeState
// reset directly, this can be removed.
void reset_action_dedup_cache_for_test() {}

bool fz_tuya_action(const DecodedMessage& msg, const FzConverter& self,
                     const PreparedDefinition&,
                     RuntimeContext& ctx,
                     FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const auto* cfg =
        reinterpret_cast<const TuyaActionConfig*>(self.user_config);
    if (!cfg) return false;

    // Dedup retx before any decode work — same (device, tsn) within
    // window returns "matched but no output", so the dispatcher won't
    // log it as unhandled and the rules engine sees no `action` field.
    if (is_action_retransmit(ctx,
                              msg.transaction_sequence,
                              ctx.now())) {
        return true;
    }

    ActKind kind;
    switch (msg.command_id) {
        case 0x00: kind = ActKind::Off;    break;
        case 0x01: kind = ActKind::On;     break;
        case 0x02: kind = ActKind::Toggle; break;
        case 0xFD:
        case 0xFC: {
            // Skip ZCL header: 3 bytes (fc,tsn,cmd) + 2 for manu-code.
            const std::size_t hdr = msg.manufacturer_specific ? 5 : 3;
            if (msg.raw_data.size() < hdr + 1) return false;
            const std::uint8_t value = msg.raw_data[hdr];
            if (msg.command_id == 0xFD) {
                switch (value) {
                    case 0: kind = ActKind::Single; break;
                    case 1: kind = ActKind::Double; break;
                    case 2: kind = ActKind::Hold;   break;
                    default: return false;
                }
            } else {  // 0xFC tuyaAction2 — rotary remotes
                switch (value) {
                    case 0: kind = ActKind::RotateRight; break;
                    case 1: kind = ActKind::RotateLeft;  break;
                    default: return false;
                }
            }
            break;
        }
        default: return false;
    }

    const auto idx = static_cast<std::size_t>(kind);
    const char* label = nullptr;
    if (cfg->prefix_with_endpoint) {
        const std::uint8_t ep = msg.src_endpoint;
        if (ep < 1 || ep > 8) return false;
        label = kEpLabels[ep - 1][idx];
    } else {
        label = kBareLabels[idx];
    }

    Value v{}; v.type = ValueType::StringRef; v.str = label;
    out.put("action", v);
    return true;
}

#define ZHC_TUYA_ATTR_CVT(var, cluster_str, fn_ref)                     \
    extern const FzConverter var{                                        \
        .family            = FrameFamily::Zcl,                           \
        .cluster           = cluster_str,                                \
        .type_mask         = type_bit(MessageType::AttributeReport) |    \
                             type_bit(MessageType::ReadResponse),        \
        .command_id        = WILDCARD_CMD_ID,                            \
        .attr_id           = WILDCARD_ATTR_ID,                           \
        .endpoint          = WILDCARD_ENDPOINT,                          \
        .frame_flags_mask  = 0,                                          \
        .frame_flags_value = 0,                                          \
        .direction         = Direction::ServerToClient,                  \
        .fn                = { .zcl_fn = fn_ref },                       \
        .user_config       = nullptr,                                    \
    }

ZHC_TUYA_ATTR_CVT(kFzTuyaPowerOnBehavior, "genOnOff", fz_tuya_power_on_behavior);
ZHC_TUYA_ATTR_CVT(kFzTuyaIndicatorMode,   "genOnOff", fz_tuya_indicator_mode);
ZHC_TUYA_ATTR_CVT(kFzTuyaBacklightMode,   "genOnOff", fz_tuya_backlight_mode);
ZHC_TUYA_ATTR_CVT(kFzTuyaOperationMode,   "genOnOff", fz_tuya_operation_mode);

#define ZHC_TUYA_ACTION_CVT(var, cfg_ptr)                                 \
    extern const FzConverter var{                                          \
        .family            = FrameFamily::Zcl,                             \
        .cluster           = "genOnOff",                                   \
        .type_mask         = type_bit(MessageType::Command),               \
        .command_id        = WILDCARD_CMD_ID,                              \
        .attr_id           = WILDCARD_ATTR_ID,                             \
        .endpoint          = WILDCARD_ENDPOINT,                            \
        .frame_flags_mask  = 0,                                            \
        .frame_flags_value = 0,                                            \
        .direction         = Direction::ClientToServer,                    \
        .fn                = { .zcl_fn = fz_tuya_action },                 \
        .user_config       = cfg_ptr,                                      \
    }

// Canonical names — preferred for new defs.
ZHC_TUYA_ACTION_CVT(kFzTuyaActionFlat,   &kCfgActFlat);
ZHC_TUYA_ACTION_CVT(kFzTuyaActionPerEp,  &kCfgActPerEp);

// Legacy names — kept as separate FzConverter instances pointing at the
// same unified function with the config each name historically implied:
//   kFzTuyaOnOffAction  was bare on/off/toggle  → flat
//   kFzTuyaMultiAction  was bare single/double  → flat
//   kFzTuyaButtonAction was "<ep>_<click>"      → per-ep
// Auto-generated device files still reference these by name.
ZHC_TUYA_ACTION_CVT(kFzTuyaOnOffAction,  &kCfgActFlat);
ZHC_TUYA_ACTION_CVT(kFzTuyaMultiAction,  &kCfgActFlat);
ZHC_TUYA_ACTION_CVT(kFzTuyaButtonAction, &kCfgActPerEp);

// MUTUALLY EXCLUSIVE with `fz_tuya_action` (which also matches cmd
// 0xFD on genOnOff). Wire only one of these per device:
//   * scene pickers (e.g. TS0601 scene switches) → `kFzTuyaSwitchScene`
//   * button presses (single/double/hold) → `kFzTuyaAction*`
// Wiring both produces conflicting `action` keys (last-writer-wins via
// the dispatcher merge, but the device's intent is ambiguous).
bool fz_tuya_switch_scene(const DecodedMessage& msg,
                           const FzConverter&,
                           const PreparedDefinition&,
                           RuntimeContext&,
                           FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    if (msg.command_id != 0xFD) return false;
    // Skip ZCL header: 3 bytes (fc,tsn,cmd) + 2 for manu-code when set.
    const std::size_t hdr = msg.manufacturer_specific ? 5 : 3;
    if (msg.raw_data.size() < hdr + 1) return false;
    const std::uint8_t value = msg.raw_data[hdr];

    Value a{}; a.type = ValueType::StringRef; a.str = "switch_scene";
    out.put("action", a);

    Value n{}; n.type = ValueType::Uint; n.u = value;
    out.put("action_scene", n);
    return true;
}

extern const FzConverter kFzTuyaSwitchScene{
    .family            = FrameFamily::Zcl,
    .cluster           = "genOnOff",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0xFD,                 // tuyaAction
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_tuya_switch_scene },
    .user_config       = nullptr,
};

// ── kFzIgnoreTuyaSetTime ───────────────────────────────────────────

namespace {
bool fz_ignore_tuya_set_time(const DecodedMessage&,
                              const FzConverter&,
                              const PreparedDefinition&,
                              RuntimeContext&,
                              FixedPayload<ZHC_FIXED_PAYLOAD_CAP>&) {
    return true;
}
}  // namespace

extern const FzConverter kFzIgnoreTuyaSetTime{
    .family            = FrameFamily::Zcl,
    .cluster           = "manuSpecificTuya",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x24,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_ignore_tuya_set_time },
    .user_config       = nullptr,
};

#undef ZHC_TUYA_ATTR_CVT

// ── Tuya DP writer ────────────────────────────────────────────────

namespace {

const TuyaDpMapEntry* find_entry_by_key(const TuyaDatapointMap& map,
                                         std::string_view key) {
    for (std::uint8_t i = 0; i < map.count; ++i) {
        if (map.entries[i].out_key &&
            key == map.entries[i].out_key) {
            return &map.entries[i];
        }
    }
    return nullptr;
}

// `key` equals `label` once folded: form 0 as given, 1 lower-cased,
// 2 upper-cased (ASCII, as the tables).
bool same_in_form(const char* key, const char* label, int form) {
    for (;; ++key, ++label) {
        const auto c = static_cast<unsigned char>(*key);
        const int f = form == 1 ? std::tolower(c) : form == 2 ? std::toupper(c) : c;
        if (f != static_cast<unsigned char>(*label)) return false;
        if (c == 0) return true;
    }
}

// The table entry whose label is `key`. `forms` 3 is z2m `utils.getFromLookup`
// with a string key: the key as given, then lower-cased, then upper-cased, the
// first form found winning. `forms` 1 takes the key as given only.
const TuyaEnumEntry* lookup_label(const TuyaEnumEntry* table, std::uint8_t count,
                                  const char* key, int forms) {
    for (int form = 0; form < forms; ++form) {
        for (std::uint8_t i = 0; i < count; ++i) {
            if (table[i].label && same_in_form(key, table[i].label, form)) return &table[i];
        }
    }
    return nullptr;
}

// z2m's words for a boolean datapoint: `valueConverter.onOff`, behind nearly
// every writable Tuya boolean, and `valueConverter.lockUnlock`, which z2m puts
// on most child_lock datapoints (onOff on the rest). Both are lookups, so
// getFromLookup's case rules apply.
// ponytail: every row without a table takes onOff's words and child_lock takes
// both pairs, because the generated map drops z2m's converter; the generator
// recording each datapoint's own words makes it exact.
constexpr TuyaEnumEntry kOnOffWords[]      = { {1, "ON"},   {0, "OFF"} };
constexpr TuyaEnumEntry kLockUnlockWords[] = { {1, "LOCK"}, {0, "UNLOCK"} };

// A word gives the feature's value; kTuyaDpFlagInvertBool then maps it to the
// wire, as on decode. A kTuyaDpFlagBoolEnum row takes its own labels, as
// written: those rows are hand ports, mostly of z2m legacy converters that
// compare the word exactly (`value === "LOCK"`).
bool encode_bool(const TuyaDpMapEntry& e, const Value& in,
                  std::uint8_t out_val[1]) {
    bool b = false;
    if      (in.type == ValueType::Bool) b = in.b;
    else if (in.type == ValueType::Uint) b = in.u != 0;
    else if (in.type == ValueType::Int)  b = in.i != 0;
    else if (in.type == ValueType::StringRef && in.str) {
        const TuyaEnumEntry* w = nullptr;
        if ((e.flags & kTuyaDpFlagBoolEnum) && e.enum_table) {
            w = lookup_label(e.enum_table, e.enum_count, in.str, 1);
        } else {
            w = lookup_label(kOnOffWords, 2, in.str, 3);
            if (!w && e.out_key && std::strcmp(e.out_key, "child_lock") == 0) {
                w = lookup_label(kLockUnlockWords, 2, in.str, 3);
            }
        }
        if (!w) return false;
        b = w->value != 0;
    }
    else return false;
    if (e.flags & kTuyaDpFlagInvertBool) b = !b;
    out_val[0] = b ? 1 : 0;
    return true;
}

bool encode_numeric(const TuyaDpMapEntry& e, const Value& in,
                     std::uint8_t out_val[4]) {
    std::int64_t raw = 0;
    // Float divisor: input is Float → multiply by divisor_f and round.
    // Reverse of decode `raw / divisor_f`.
    if (e.divisor_f != 0.0f) {
        float in_f = 0.0f;
        if      (in.type == ValueType::Float) in_f = in.f;
        else if (in.type == ValueType::Int)   in_f = static_cast<float>(in.i);
        else if (in.type == ValueType::Uint)  in_f = static_cast<float>(in.u);
        else return false;
        // F30 (FINDINGS.md): guard the float→int conversion. A NaN or an
        // out-of-range product would otherwise be UB / wrap on the cast.
        const float prod = in_f * e.divisor_f + 0.5f;
        if (prod != prod) return false;                       // NaN
        if      (prod >= static_cast<float>(INT32_MAX)) raw = INT32_MAX;
        else if (prod <= static_cast<float>(INT32_MIN)) raw = INT32_MIN;
        else raw = static_cast<std::int64_t>(prod);
    } else {
        const std::int32_t d = e.divisor == 0 ? 1 : e.divisor;
        if (in.type == ValueType::Float) {
            // A decimal write (21.5 °C on a divisor-10 DP) scales BEFORE it is
            // rounded: 21.5 × 10 = 215, not int(21.5) × 10 = 210. Same NaN /
            // range guard as the float-divisor branch above.
            float prod = in.f;
            if      (d > 1) prod = in.f * static_cast<float>(d);
            else if (d < 0) prod = in.f / static_cast<float>(-d);
            prod += prod >= 0.0f ? 0.5f : -0.5f;
            if (prod != prod) return false;                       // NaN
            if      (prod >= static_cast<float>(INT32_MAX)) raw = INT32_MAX;
            else if (prod <= static_cast<float>(INT32_MIN)) raw = INT32_MIN;
            else raw = static_cast<std::int64_t>(prod);
        } else {
            if      (in.type == ValueType::Int)   raw = in.i;
            else if (in.type == ValueType::Uint)  raw = static_cast<std::int64_t>(in.u);
            else return false;
            if      (d > 1) raw = raw * d;                            // reverse fz divide
            else if (d < 0) raw = raw / static_cast<std::int64_t>(-d); // reverse fz multiply
        }
    }
    if ((e.flags & kTuyaDpFlagSigned8) && raw < 0) raw += 256;   // z2m scaled + 2^8
    if (e.flags & kTuyaDpFlagInvertPosition) {
        // F30: position percent — clamp to [0,100] so a malformed input can't
        // emit a garbage datapoint.
        if (raw < 0)   raw = 0;
        if (raw > 100) raw = 100;
        raw = 100 - raw;                                         // reverse fz `100 - raw`
    }
    // F30: clamp to int32 range before narrowing — value × divisor would
    // otherwise wrap and send a wrong datapoint to the device.
    if      (raw > INT32_MAX) raw = INT32_MAX;
    else if (raw < INT32_MIN) raw = INT32_MIN;
    const std::int32_t v = static_cast<std::int32_t>(raw);
    out_val[0] = static_cast<std::uint8_t>((v >> 24) & 0xFF);
    out_val[1] = static_cast<std::uint8_t>((v >> 16) & 0xFF);
    out_val[2] = static_cast<std::uint8_t>((v >>  8) & 0xFF);
    out_val[3] = static_cast<std::uint8_t>( v        & 0xFF);
    return true;
}

bool encode_enum(const TuyaDpMapEntry& e, const Value& in,
                  std::uint8_t out_val[1]) {
    if (in.type == ValueType::Uint) {
        out_val[0] = static_cast<std::uint8_t>(in.u);
        return true;
    }
    if (in.type == ValueType::Int) {
        out_val[0] = static_cast<std::uint8_t>(in.i);
        return true;
    }
    if (in.type == ValueType::StringRef && in.str && e.enum_table) {
        for (std::uint8_t i = 0; i < e.enum_count; ++i) {
            if (e.enum_table[i].label &&
                std::strcmp(e.enum_table[i].label, in.str) == 0) {
                out_val[0] = static_cast<std::uint8_t>(e.enum_table[i].value);
                return true;
            }
        }
    }
    return false;
}

// Strict parser for the Moes weekly `program` string → packed 36 bytes.
// Inverse of the kTuyaDpFlagMoesSchedule decode branch. Layout:
//   3 day-groups [weekdays, saturday, sunday] joined by " | ", each group
//   = exactly 4 periods joined by " " (single space), each period
//   "HH:MM/T.t" → [hour, minute, round(temp*2)]. 12 periods → 36 bytes.
// Returns false (writing nothing) on ANY deviation: wrong group/period
// count, stray characters, bad numeric syntax, hour>23, minute>59, or a
// temperature whose ×2 value falls outside 0..255. No locale / atof: ints
// are parsed by hand and the temperature ×2 is computed with exact integer
// rounding so a canonical decode→encode round-trip is byte-identical.
// Parse an unsigned decimal integer of 1+ digits at p; advance p; cap the
// accumulator so a long run of digits can't overflow (callers range-check).
bool take_uint(const char*& p, std::uint32_t& v) {
    if (*p < '0' || *p > '9') return false;
    std::uint32_t acc = 0;
    while (*p >= '0' && *p <= '9') {
        if (acc < 100000U) acc = acc * 10U + static_cast<std::uint32_t>(*p - '0');
        ++p;
    }
    v = acc;
    return true;
}

bool take_char(const char*& p, char c) {
    if (*p != c) return false;
    ++p;
    return true;
}

// One schedule period "HH:MM/T[.t…]" at p (advances p). The temperature comes
// back multiplied by `scale` (2 for Moes' half degrees, 10 for Saswell's
// tenths) with exact integer nearest-rounding and no locale / atof, so a
// canonical decode → encode round trip is byte-identical. False on bad syntax
// or hour > 23 / minute > 59; the caller range-checks the temperature.
bool take_period(const char*& p, std::uint32_t scale,
                 std::uint32_t& hour, std::uint32_t& minute, std::uint64_t& temp_scaled) {
    std::uint32_t whole = 0;
    if (!take_uint(p, hour) || !take_char(p, ':')) return false;
    if (!take_uint(p, minute) || !take_char(p, '/')) return false;
    if (!take_uint(p, whole)) return false;

    // Optional fractional part "<digits>"; decode emits exactly one decimal
    // but accept N digits and round exactly.
    std::uint32_t frac_num = 0, frac_den = 1;
    if (*p == '.') {
        ++p;
        if (*p < '0' || *p > '9') return false;  // "." with no digits
        while (*p >= '0' && *p <= '9') {
            if (frac_den < 1000000U) {
                frac_num = frac_num * 10U + static_cast<std::uint32_t>(*p - '0');
                frac_den *= 10U;
            }
            ++p;
        }
    }
    if (hour > 23 || minute > 59) return false;

    // temp*scale = round((whole + frac_num/frac_den) * scale). Exact integer
    // nearest-rounding of A/B with A=(whole*frac_den+frac_num)*scale, B=frac_den.
    const std::uint64_t a =
        (static_cast<std::uint64_t>(whole) * frac_den + frac_num) * scale;
    temp_scaled = (a + frac_den / 2ULL) / frac_den;
    return true;
}

bool parse_moes_schedule(const char* s, std::uint8_t out[36]) {
    if (!s) return false;
    const char* p = s;
    for (int g = 0; g < 3; ++g) {
        if (g != 0) {
            // Group separator " | " (space-pipe-space), exactly.
            if (!take_char(p, ' ') || !take_char(p, '|') || !take_char(p, ' ')) {
                return false;
            }
        }
        for (int prd = 0; prd < 4; ++prd) {
            if (prd != 0 && !take_char(p, ' ')) return false;  // intra-group space
            std::uint32_t hour = 0, minute = 0;
            std::uint64_t temp_x2 = 0;
            if (!take_period(p, 2, hour, minute, temp_x2)) return false;
            if (temp_x2 > 255ULL) return false;

            const int slot = (g * 4 + prd) * 3;
            out[slot]     = static_cast<std::uint8_t>(hour);
            out[slot + 1] = static_cast<std::uint8_t>(minute);
            out[slot + 2] = static_cast<std::uint8_t>(temp_x2);
        }
    }
    // Reject trailing garbage — the cursor must sit exactly on the NUL.
    return *p == '\0';
}

// Saswell day program "HH:MM/T.t[ HH:MM/T.t …]" (1..4 periods, single spaces)
// → the 16 period bytes of the DP 109 frame: 4 × [minutes BE][temp×10 BE].
// Start times must strictly ascend and temperatures sit in the TRV's 5..30 °C
// setpoint range; fewer than four periods are padded with the last one, as
// z2m does. False (writing nothing) on anything else.
bool parse_saswell_day(const char* s, std::uint8_t out[16]) {
    if (!s) return false;
    const char* p = s;
    std::uint16_t mins[4] = {}, t10[4] = {};
    int n = 0;
    while (true) {
        if (n == 4) return false;                          // a fifth period
        std::uint32_t hour = 0, minute = 0;
        std::uint64_t t = 0;
        if (!take_period(p, 10, hour, minute, t)) return false;
        if (t < 50 || t > 300) return false;               // 5.0 .. 30.0 °C
        const std::uint16_t m = static_cast<std::uint16_t>(hour * 60 + minute);
        if (n > 0 && m <= mins[n - 1]) return false;       // must ascend
        mins[n] = m;
        t10[n]  = static_cast<std::uint16_t>(t);
        ++n;
        if (*p == '\0') break;
        if (!take_char(p, ' ')) return false;              // single space between
    }
    for (int i = 0; i < 4; ++i) {
        const int src = i < n ? i : n - 1;                 // pad with the last
        out[i * 4]     = static_cast<std::uint8_t>(mins[src] >> 8);
        out[i * 4 + 1] = static_cast<std::uint8_t>(mins[src]);
        out[i * 4 + 2] = static_cast<std::uint8_t>(t10[src] >> 8);
        out[i * 4 + 3] = static_cast<std::uint8_t>(t10[src]);
    }
    return true;
}

// Saswell schedule datapoints (z2m legacy dataPoints).
constexpr std::uint8_t kSaswellScheduleSetDp  = 109;  // takes a day's program
constexpr std::uint8_t kSaswellFirstDayDp     = 123;  // Sunday; 129 = Saturday
constexpr std::uint8_t kSaswellModeSevenDay   = 4;

}  // namespace

bool tz_tuya_datapoints(std::string_view key,
                         const Value& input,
                         const TzConverter& self,
                         const PreparedDefinition&,
                         RuntimeContext&,
                         std::span<std::uint8_t> out,
                         std::size_t& out_size) {
    out_size = 0;
    const auto* map = static_cast<const TuyaDatapointMap*>(self.user_config);
    if (!map) return false;
    const TuyaDpMapEntry* entry = find_entry_by_key(*map, key);
    if (!entry) return false;

    std::uint8_t val[4];
    std::uint16_t val_len = 0;
    switch (entry->type) {
        case TuyaDpType::Bool:
            if (!encode_bool(*entry, input, val)) return false;
            val_len = 1;
            break;
        case TuyaDpType::Numeric:
            if ((entry->flags & kTuyaDpFlagNumericLookup) && entry->enum_table) {
                // Label -> number, sent as the s32 the device expects.
                if (input.type != ValueType::StringRef || !input.str) return false;
                bool hit = false;
                std::uint32_t n = 0;
                for (std::uint8_t j = 0; j < entry->enum_count; ++j) {
                    if (std::strcmp(entry->enum_table[j].label, input.str) == 0) {
                        n = static_cast<std::uint32_t>(entry->enum_table[j].value); hit = true; break;
                    }
                }
                if (!hit) return false;
                val[0] = static_cast<std::uint8_t>(n >> 24);
                val[1] = static_cast<std::uint8_t>(n >> 16);
                val[2] = static_cast<std::uint8_t>(n >> 8);
                val[3] = static_cast<std::uint8_t>(n);
            } else if (!encode_numeric(*entry, input, val)) {
                return false;
            }
            val_len = 4;
            break;
        case TuyaDpType::Enum:
            if (!encode_enum(*entry, input, val)) return false;
            val_len = 1;
            break;
        case TuyaDpType::Raw:
            // Moes weekly Program (DP101 moesSchedule, BHT-002 family) — the
            // write-path inverse of the decode branch above. Parse the
            // round-trippable `program` string back into the packed 36-byte
            // Raw payload and emit the full DP101 frame here (val[4] above is
            // too small for a 36-byte body, so this path builds its own
            // frame and returns directly). Any other Raw DP still abstains.
            if (entry->flags & kTuyaDpFlagMoesSchedule) {
                if (input.type != ValueType::StringRef || !input.str) {
                    return false;  // not a string — abstain, emit nothing
                }
                std::uint8_t sched[36];
                if (!parse_moes_schedule(input.str, sched)) {
                    return false;  // malformed program — emit nothing
                }
                // 3 ZCL header + 2 tuya seq + 1 dp_id + 1 dp_type +
                // 2 len_be + 36 payload = 45.
                constexpr std::size_t kTotal = 9 + 36;
                if (out.size() < kTotal) return false;
                out[0] = 0x01;                       // fc: cluster-specific c→s
                out[1] = 0x00;                       // tsn — platform patches
                out[2] = 0x00;                       // cmd: setData
                out[3] = 0x00; out[4] = 0x01;        // tuya seq (big-endian, 1)
                out[5] = entry->dp_id;               // 101
                out[6] = static_cast<std::uint8_t>(TuyaDpType::Raw);  // 0x00
                out[7] = 0x00;                       // len_be high
                out[8] = 36;                         // len_be low
                for (std::size_t i = 0; i < 36; ++i) out[9 + i] = sched[i];
                out_size = kTotal;
                return true;
            }
            // Saswell day program: the entry is the day's REPORT datapoint
            // (123..129 = Sunday..Saturday); the write goes to DP 109 as
            // [day bitmap][mode 4] + 4 periods. Built here directly, like the
            // Moes frame above (18 bytes do not fit val[4]).
            if (entry->flags & kTuyaDpFlagSaswellSchedule) {
                if (input.type != ValueType::StringRef || !input.str) return false;
                if (entry->dp_id < kSaswellFirstDayDp || entry->dp_id > kSaswellFirstDayDp + 6) {
                    return false;  // flag on a non-day entry — refuse, send nothing
                }
                std::uint8_t periods[16];
                if (!parse_saswell_day(input.str, periods)) return false;
                constexpr std::size_t kLen   = 2 + 16;     // bitmap + mode + periods
                constexpr std::size_t kTotal = 9 + kLen;
                if (out.size() < kTotal) return false;
                out[0] = 0x01;                             // fc: cluster-specific c→s
                out[1] = 0x00;                             // tsn — platform patches
                out[2] = 0x00;                             // cmd: setData
                out[3] = 0x00; out[4] = 0x01;              // tuya seq (big-endian, 1)
                out[5] = kSaswellScheduleSetDp;
                out[6] = static_cast<std::uint8_t>(TuyaDpType::Raw);
                out[7] = 0x00;                             // len_be high
                out[8] = static_cast<std::uint8_t>(kLen);  // len_be low
                out[9]  = static_cast<std::uint8_t>(1u << (entry->dp_id - kSaswellFirstDayDp));
                out[10] = kSaswellModeSevenDay;
                for (std::size_t i = 0; i < 16; ++i) out[11 + i] = periods[i];
                out_size = kTotal;
                return true;
            }
            return false;   // other Raw payloads — not yet
        default:
            return false;   // String / Bitmap — not yet
    }

    // Total size: 3 ZCL header + 2 tuya seq + 1 dp_id + 1 dp_type +
    //             2 len_be + val_len.
    const std::size_t total = 3 + 2 + 1 + 1 + 2 + val_len;
    if (out.size() < total) return false;

    out[0] = 0x01;                               // fc: cluster-specific c→s
    out[1] = 0x00;                               // tsn — platform patches
    out[2] = 0x00;                               // cmd: setData
    out[3] = 0x00; out[4] = 0x01;                // tuya seq (big-endian, 1)
    out[5] = entry->dp_id;
    out[6] = static_cast<std::uint8_t>(entry->type);
    out[7] = 0x00;                               // len_be high
    out[8] = static_cast<std::uint8_t>(val_len); // len_be low
    for (std::uint16_t i = 0; i < val_len; ++i) out[9 + i] = val[i];

    out_size = total;
    return true;
}

// Prototype TzConverter — device cpps copy the shape and point
// `user_config` at the device's TuyaDatapointMap (same instance used
// by the fz side).
extern const TzConverter kTzTuyaDatapointsProto{
    .key         = nullptr,                // wildcard — claims any mapped key
    .cluster     = "manuSpecificTuya",
    .cluster_id  = 0xEF00,
    .command_id  = 0x00,                   // setData
    .fn          = &tz_tuya_datapoints,
    .user_config = nullptr,
};

// ── Canonical Tuya non-DP writes ────────────────────────────────
namespace {

// z2m tuyaTz.power_on_behavior_1 — same values as the fz table above.
constexpr ::zhc::generic::ZclWriteLookup kPowerOnLut[] = {
    {"off", 0}, {"on", 1}, {"previous", 2},
};
constexpr ::zhc::generic::ZclWriteSpec kSpecPowerOnBehavior{
    "power_on_behavior", 0x8002, 0x30, 0, kPowerOnLut, 3,
};

constexpr ::zhc::generic::ZclWriteLookup kOpModeLut[] = {
    {"control_relay", 0}, {"decoupled", 1},
};
constexpr ::zhc::generic::ZclWriteSpec kSpecOperationMode{
    "operation_mode", 0x8004, 0x30, 0, kOpModeLut, 2,
};

// z2m tuyaTz.backlight_indicator_mode_1, indicator_mode branch.
constexpr ::zhc::generic::ZclWriteLookup kIndicatorLut[] = {
    {"off", 0}, {"off/on", 1}, {"on/off", 2}, {"on", 3},
};
constexpr ::zhc::generic::ZclWriteSpec kSpecIndicatorMode{
    "indicator_mode", 0x8001, 0x30, 0, kIndicatorLut, 4,
};

// z2m tuyaTz.backlight_indicator_mode_1, backlight_mode branch
// (off/normal/inverted; its low/medium/high aliases are not ported).
constexpr ::zhc::generic::ZclWriteLookup kBacklightLut[] = {
    {"off", 0}, {"normal", 1}, {"inverted", 2},
};
constexpr ::zhc::generic::ZclWriteSpec kSpecBacklightMode{
    "backlight_mode", 0x8001, 0x30, 0, kBacklightLut, 3,
};

constexpr ::zhc::generic::ZclWriteSpec kSpecChildLock{
    "child_lock", 0x8000, 0x10, 0, nullptr, 0,
};

// manuSpecificTuya3 (0xE001) switchType: ENUM8 attr 0xD030.
constexpr ::zhc::generic::ZclWriteLookup kSwitchTypeLut[] = {
    {"toggle", 0}, {"state", 1}, {"momentary", 2},
};
constexpr ::zhc::generic::ZclWriteSpec kSpecTuyaSwitchType{
    "switch_type", 0xD030, 0x30, 0, kSwitchTypeLut, 3,
};

// manuSpecificTuya3 (0xE001) powerOnBehavior: ENUM8 attr 0xD010, the same
// {off: 0, on: 1, previous: 2} as genOnOff 0x8002.
constexpr ::zhc::generic::ZclWriteSpec kSpecTuyaPowerOnBehavior2{
    "power_on_behavior", 0xD010, 0x30, 0, kPowerOnLut, 3,
};
constexpr ::zhc::generic::ZclAttrRow kRowsTuyaPowerOnBehavior2[] = {
    {0xD010, "power_on_behavior", 1, kPowerOnLut, 3},
};
constexpr ::zhc::generic::ZclAttrMap kMapTuyaPowerOnBehavior2{kRowsTuyaPowerOnBehavior2, 1};

// fz: manuSpecificTuya3 (0xE001) attr 0xD030 (53296) attribute report
// → emit `switch_type` as StringRef. Mirrors the tuyaTz lookup
// (toggle=0/state=1/momentary=2).
bool fz_tuya_switch_type(const DecodedMessage& msg, const FzConverter&,
                          const PreparedDefinition&, RuntimeContext&,
                          FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("53296");  // 0xD030
    if (!v || v->type != ValueType::Uint) return false;
    const char* label = nullptr;
    switch (v->u) {
        case 0: label = "toggle"; break;
        case 1: label = "state"; break;
        case 2: label = "momentary"; break;
        default: return false;
    }
    Value o{}; o.type = ValueType::StringRef; o.str = label;
    out.put("switch_type", o);
    return true;
}

}  // namespace

#define ZHC_TUYA_TZ(var, spec_ref, key_str)                           \
    extern const TzConverter var{                                     \
        .key         = key_str,                                       \
        .cluster     = "genOnOff",                                    \
        .cluster_id  = 0x0006,                                        \
        .command_id  = 0x02,                                          \
        .fn          = &::zhc::generic::tz_zcl_write_attr,            \
        .user_config = &spec_ref,                                     \
    };
ZHC_TUYA_TZ(kTzTuyaPowerOnBehavior, kSpecPowerOnBehavior, "power_on_behavior")
ZHC_TUYA_TZ(kTzTuyaOperationMode,   kSpecOperationMode,   "operation_mode")
ZHC_TUYA_TZ(kTzTuyaIndicatorMode,   kSpecIndicatorMode,   "indicator_mode")
ZHC_TUYA_TZ(kTzTuyaBacklightMode,   kSpecBacklightMode,   "backlight_mode")
ZHC_TUYA_TZ(kTzTuyaChildLock,       kSpecChildLock,       "child_lock")
#undef ZHC_TUYA_TZ

// manuSpecificTuya3 (cluster 0xE001) switchType write.
extern const TzConverter kTzTuyaSwitchType{
    .key         = "switch_type",
    .cluster     = "manuSpecificTuya2",     // ZHC name; upstream Tuya3
    .cluster_id  = 0xE001,
    .command_id  = 0x02,                    // Write Attributes
    .fn          = &::zhc::generic::tz_zcl_write_attr,
    .user_config = &kSpecTuyaSwitchType,
};

extern const FzConverter kFzTuyaSwitchType{
    .family            = FrameFamily::Zcl,
    .cluster           = "manuSpecificTuya2",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_tuya_switch_type },
    .user_config       = nullptr,
};

extern const TzConverter kTzTuyaPowerOnBehavior2 =
    ::zhc::generic::zcl_write_tz("manuSpecificTuya2", 0xE001, &kSpecTuyaPowerOnBehavior2);
extern const FzConverter kFzTuyaPowerOnBehavior2 =
    ::zhc::generic::zcl_attr_fz("manuSpecificTuya2", &kMapTuyaPowerOnBehavior2);

// ── tuyaLight extras (see _shared.hpp) ────────────────────────────────

namespace {

bool fz_tuya_brightness(const DecodedMessage& msg, const FzConverter&,
                        const PreparedDefinition&, RuntimeContext&,
                        FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("61440");  // 0xF000, 0-1000
    if (!v || v->type != ValueType::Uint) return false;
    // 0-1000 -> 0-254, rounded as z2m does. z2m decodes 1000 to 255; this clamps
    // it on purpose: the light's brightness range is 0..254.
    const std::uint64_t level = (v->u * 255 + 500) / 1000;
    Value o{}; o.type = ValueType::Uint; o.u = level > 254 ? 254 : level;
    out.put("brightness", o);
    return true;
}

// 0xFC00 = min << 8 | max. z2m reads the first two hex digits of the value,
// which is the high byte only for a minimum of 16 and up; the high byte here.
bool fz_tuya_min_brightness(const DecodedMessage& msg, const FzConverter&,
                            const PreparedDefinition&, RuntimeContext&,
                            FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("64512");  // 0xFC00
    if (!v || v->type != ValueType::Uint) return false;
    Value o{}; o.type = ValueType::Uint; o.u = (v->u >> 8) & 0xFF;
    out.put("min_brightness", o);
    return true;
}

// Write Attributes 0xFC00 (uint16, LE) = min << 8 | 0xFF, no default response.
bool tz_tuya_min_brightness(std::string_view key, const Value& input, const TzConverter&,
                            const PreparedDefinition&, RuntimeContext&,
                            std::span<std::uint8_t> out, std::size_t& out_size) {
    out_size = 0;
    if (key != "min_brightness") return false;
    std::uint64_t min = 0;
    if (input.type == ValueType::Uint) min = input.u;
    else if (input.type == ValueType::Int && input.i > 0) min = static_cast<std::uint64_t>(input.i);
    else if (input.type == ValueType::Float && input.f >= 0.0f && input.f < 255.5f)   // not NaN
        min = static_cast<std::uint64_t>(input.f + 0.5f);   // rounds, as tz_brightness
    if (min < 1 || min > 255 || out.size() < 8) return false;
    const std::uint8_t frame[] = {0x10, 0x00, 0x02, 0x00, 0xFC, 0x21,
                                  0xFF, static_cast<std::uint8_t>(min)};
    std::memcpy(out.data(), frame, sizeof(frame));
    out_size = sizeof(frame);
    return true;
}

// Cluster-specific command header, default response suppressed; the
// platform patches the TSN.
bool light_cmd_header(std::span<std::uint8_t> out, std::uint8_t cmd,
                      std::size_t payload_len, std::size_t& out_size) {
    if (out.size() < 3 + payload_len) return false;
    out[0] = 0x11;
    out[1] = 0x00;
    out[2] = cmd;
    out_size = 3 + payload_len;
    return true;
}

bool tz_tuya_do_not_disturb(std::string_view key, const Value& input, const TzConverter&,
                            const PreparedDefinition&, RuntimeContext&,
                            std::span<std::uint8_t> out, std::size_t& out_size) {
    out_size = 0;
    if (key != "do_not_disturb") return false;
    std::uint8_t enable;
    if (input.type == ValueType::Bool) {
        enable = input.b ? 0x01 : 0x00;
    } else if (input.type == ValueType::Uint) {
        enable = input.u ? 0x01 : 0x00;
    } else if (input.type == ValueType::Int) {
        enable = (input.i != 0) ? 0x01 : 0x00;
    } else if (input.type == ValueType::StringRef && input.str) {
        if      (std::strcmp(input.str, "ON")  == 0 || std::strcmp(input.str, "true")  == 0) enable = 0x01;
        else if (std::strcmp(input.str, "OFF") == 0 || std::strcmp(input.str, "false") == 0) enable = 0x00;
        else return false;
    } else {
        return false;
    }
    if (!light_cmd_header(out, 0xFA, 1, out_size)) return false;
    out[3] = enable;
    return true;
}

constexpr const char* kColorPowerOnLabels[] = { "initial", "previous", "customized" };

bool tz_tuya_color_power_on(std::string_view key, const Value& input, const TzConverter&,
                            const PreparedDefinition&, RuntimeContext&,
                            std::span<std::uint8_t> out, std::size_t& out_size) {
    out_size = 0;
    if (key != "color_power_on_behavior") return false;
    std::uint64_t idx = 3;   // out of range until matched
    if (input.type == ValueType::Uint) {
        idx = input.u;
    } else if (input.type == ValueType::Int && input.i >= 0) {
        idx = static_cast<std::uint64_t>(input.i);
    } else if (input.type == ValueType::StringRef && input.str) {
        for (std::uint64_t i = 0; i < 3; ++i)
            if (std::strcmp(input.str, kColorPowerOnLabels[i]) == 0) idx = i;
    }
    if (idx >= 3) return false;
    // mode (u16 LE) = value × 256, then 10 zero bytes.
    if (!light_cmd_header(out, 0xF9, 12, out_size)) return false;
    out[3] = 0x00;
    out[4] = static_cast<std::uint8_t>(idx);
    for (std::size_t i = 5; i < 15; ++i) out[i] = 0x00;
    return true;
}

}  // namespace

extern const FzConverter kFzTuyaBrightness{
    .family            = FrameFamily::Zcl,
    .cluster           = "genLevelCtrl",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_tuya_brightness },
    .user_config       = nullptr,
};

extern const FzConverter kFzTuyaMinBrightness{
    .family            = FrameFamily::Zcl,
    .cluster           = "genLevelCtrl",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_tuya_min_brightness },
    .user_config       = nullptr,
};

extern const TzConverter kTzTuyaMinBrightness{
    .key         = "min_brightness",
    .cluster     = "genLevelCtrl",
    .cluster_id  = 0x0008,
    .command_id  = 0x02,        // Write Attributes
    .fn          = tz_tuya_min_brightness,
    .user_config = nullptr,
};

extern const TzConverter kTzTuyaDoNotDisturb{
    .key         = "do_not_disturb",
    .cluster     = "lightingColorCtrl",
    .cluster_id  = 0x0300,
    .command_id  = 0xFA,        // tuyaDoNotDisturb
    .fn          = tz_tuya_do_not_disturb,
    .user_config = nullptr,
};

extern const TzConverter kTzTuyaColorPowerOnBehavior{
    .key         = "color_power_on_behavior",
    .cluster     = "lightingColorCtrl",
    .cluster_id  = 0x0300,
    .command_id  = 0xF9,        // tuyaOnStartUp
    .fn          = tz_tuya_color_power_on,
    .user_config = nullptr,
};

// ── Generic ZCL-light Configure-Reporting sets (single-endpoint) ──────
//
// Shared reporting arrays for standard-ZCL Tuya lights. Values mirror
// z2m EXACTLY (see _shared.hpp for the full per-attribute provenance):
//   onOff            reporting.ts `onOff`              min=0  max=3600 change=0
//   currentLevel     reporting.ts `brightness`        min=1  max=3600 change=1
//   colorTemperature reporting.ts `colorTemperature`  min=0  max=3600 change=1
//   currentX/Y       modernExtend light() color block min=10 max=65535 change=1
// colorMode is intentionally NOT reported (z2m only reads it).
// Field order: { endpoint, cluster_id, attr_id, attr_type,
//                min_s, max_s, change, mfg }.
// genOnOff = 0x0006, genLevelCtrl = 0x0008, lightingColorCtrl = 0x0300.

// onOff + currentLevel — plain dimmers (no colour).
const ::zhc::ReportingSpec kReportsDimmer_1ep[] = {
    // genOnOff       onOff             bool   0..3600s   change 0
    { 1, 0x0006, 0x0000, 0x10, 0, 3600, 0, 0 },
    // genLevelCtrl   currentLevel      u8     1..3600s   change 1
    { 1, 0x0008, 0x0000, 0x20, 1, 3600, 1, 0 },
};
static_assert(kReportsDimmer_1ep_count == std::size(kReportsDimmer_1ep));

// onOff + currentLevel + colorTemperature — tunable-white (CCT) lights.
const ::zhc::ReportingSpec kReportsLightCCT_1ep[] = {
    { 1, 0x0006, 0x0000, 0x10, 0, 3600, 0, 0 },
    { 1, 0x0008, 0x0000, 0x20, 1, 3600, 1, 0 },
    // lightingColorCtrl colorTemperature u16  0..3600s   change 1 (mired)
    { 1, 0x0300, 0x0007, 0x21, 0, 3600, 1, 0 },
};
static_assert(kReportsLightCCT_1ep_count == std::size(kReportsLightCCT_1ep));

// onOff + currentLevel + colorTemperature + currentX + currentY —
// full-colour RGB+CCT lights.
const ::zhc::ReportingSpec kReportsLightRGBCCT_1ep[] = {
    { 1, 0x0006, 0x0000, 0x10, 0,  3600, 0, 0 },
    { 1, 0x0008, 0x0000, 0x20, 1,  3600, 1, 0 },
    { 1, 0x0300, 0x0007, 0x21, 0,  3600, 1, 0 },
    // lightingColorCtrl currentX        u16   10..65535s change 1
    { 1, 0x0300, 0x0003, 0x21, 10, 65535, 1, 0 },
    // lightingColorCtrl currentY        u16   10..65535s change 1
    { 1, 0x0300, 0x0004, 0x21, 10, 65535, 1, 0 },
};
static_assert(kReportsLightRGBCCT_1ep_count == std::size(kReportsLightRGBCCT_1ep));

// ── packed-payload expanders ─────────────────────────────────────────

extern const TuyaPhaseKeys kTuyaPhaseKeysPlain{ "voltage", "current", "power" };

namespace {

// A Raw datapoint surfaces as BytesRef; every expander below wants those
// bytes and a minimum length.
bool raw_bytes(const Value& raw, std::size_t need, std::span<const std::uint8_t>& out) {
    if (raw.type != ValueType::BytesRef) return false;
    if (raw.bytes.size() < need) return false;
    out = raw.bytes;
    return true;
}

void put_float(FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out, const char* key, float v) {
    if (!key) return;
    Value x{}; x.type = ValueType::Float; x.f = v;
    out.put(key, x);
}

void put_int(FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out, const char* key, std::int64_t v) {
    if (!key) return;
    Value x{}; x.type = ValueType::Int; x.i = v;
    out.put(key, x);
}

}  // namespace

bool tuya_dp_expand_phase_variant2(const TuyaDpMapEntry& e, const Value& raw,
                                    RuntimeContext&,
                                    FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    std::span<const std::uint8_t> b;
    if (!raw_bytes(raw, 8, b)) return false;
    const auto* k = static_cast<const TuyaPhaseKeys*>(e.expand_cfg);
    if (!k) k = &kTuyaPhaseKeysPlain;

    const std::uint32_t voltage = (static_cast<std::uint32_t>(b[0]) << 8) | b[1];
    // Upstream reads only b[3..4] / b[6..7] for this variant — see the header.
    const std::uint32_t current = (static_cast<std::uint32_t>(b[3]) << 8) | b[4];
    const std::uint32_t power   = (static_cast<std::uint32_t>(b[6]) << 8) | b[7];

    put_float(out, k->voltage, static_cast<float>(voltage) / 10.0f);
    put_float(out, k->current, static_cast<float>(current) / 1000.0f);
    put_int  (out, k->power,   static_cast<std::int64_t>(power));
    return true;
}

bool tuya_dp_expand_phase_variant2_phase(const TuyaDpMapEntry& e, const Value& raw,
                                          RuntimeContext&,
                                          FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    std::span<const std::uint8_t> b;
    if (!raw_bytes(raw, 8, b)) return false;
    const auto* k = static_cast<const TuyaPhaseKeys*>(e.expand_cfg);
    if (!k) return false;

    // 24-bit current and power (z2m v26.111.0, #13203 -- the second time:
    // v26.97.0 widened, v26.105.0 reverted). Negative power comes in two
    // non-overlapping encodings (v26.125.0): 0x800000..0x99999A is offset-
    // encoded, `power - 0x99999A` (-100 W arrives as 0x999936); above
    // 0x99999A it is plain 24-bit two's complement (0xFFFFF7 = -9 W).
    constexpr std::int64_t kNegativePowerOffset    = 0x99999A;
    constexpr std::int64_t kNegativePowerThreshold = 0x800000;
    constexpr std::int64_t kTwosComplementModulus  = 0x1000000;

    const std::uint32_t voltage = (static_cast<std::uint32_t>(b[0]) << 8) | b[1];
    const std::uint32_t current = (static_cast<std::uint32_t>(b[2]) << 16) |
                                  (static_cast<std::uint32_t>(b[3]) << 8) | b[4];
    std::int64_t power = (static_cast<std::int64_t>(b[5]) << 16) |
                         (static_cast<std::int64_t>(b[6]) << 8) | b[7];
    if (power > kNegativePowerOffset)            power -= kTwosComplementModulus;
    else if (power >= kNegativePowerThreshold)  power -= kNegativePowerOffset;

    put_float(out, k->voltage, static_cast<float>(voltage) / 10.0f);
    put_float(out, k->current, static_cast<float>(current) / 1000.0f);
    put_int  (out, k->power,   power);
    return true;
}

bool tuya_dp_expand_thresholds(const TuyaDpMapEntry& e, const Value& raw,
                                RuntimeContext&,
                                FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    std::span<const std::uint8_t> b;
    if (!raw_bytes(raw, 4, b)) return false;
    const auto* tbl = static_cast<const TuyaThresholdTable*>(e.expand_cfg);
    if (!tbl || !tbl->defs || tbl->count == 0) return false;

    bool emitted = false;
    for (std::size_t i = 0; i + 4 <= b.size(); i += 4) {
        const std::uint8_t id = b[i];
        const TuyaThresholdDef* def = nullptr;
        for (std::uint8_t j = 0; j < tbl->count; ++j) {
            if (tbl->defs[j].id == id) { def = &tbl->defs[j]; break; }
        }
        if (!def) continue;              // unknown record id — skip, as upstream does

        if (def->enabled_key) {          // null for a value-only record (SPM01V2.5 id 8)
            Value flag{}; flag.type = ValueType::Bool; flag.b = (b[i + 1] != 0);
            out.put(def->enabled_key, flag);
        }
        emitted = true;

        if (def->value_key) {
            const std::int64_t v = (static_cast<std::int64_t>(b[i + 2]) << 8) | b[i + 3];
            put_int(out, def->value_key, v);
        }
    }
    return emitted;
}

bool tuya_dp_expand_fault_bitmap(const TuyaDpMapEntry& e, const Value& raw,
                                  RuntimeContext& ctx,
                                  FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const auto* tbl = static_cast<const TuyaFaultTable*>(e.expand_cfg);
    if (!tbl || !tbl->names || tbl->count == 0) return false;

    // The fault datapoint is declared Bitmap, so it arrives as Uint.
    std::uint64_t bits = 0;
    if      (raw.type == ValueType::Uint) bits = raw.u;
    else if (raw.type == ValueType::Int)  bits = static_cast<std::uint64_t>(raw.i);
    else return false;

    if (bits == 0 && tbl->none) {
        Value v{}; v.type = ValueType::StringRef; v.str = tbl->none;
        out.put(e.out_key, v);
        return true;
    }
    const char* sep = tbl->separator ? tbl->separator : ",";
    const std::size_t sep_len = std::strlen(sep);
    char   joined[192];
    std::size_t used = 0;
    for (std::uint8_t i = 0; i < tbl->count && i < 64; ++i) {
        if (((bits >> i) & 1u) == 0) continue;
        const char* name = tbl->names[i];
        if (!name) continue;                       // documented gap in the table
        const std::size_t n = std::strlen(name);
        const std::size_t need = n + (used ? sep_len : 0);
        if (used + need + 1 > sizeof(joined)) break;   // keep what fits
        if (used) { std::memcpy(joined + used, sep, sep_len); used += sep_len; }
        std::memcpy(joined + used, name, n);
        used += n;
    }
    joined[used] = '\0';

    const char* stable = ctx.alloc_str(joined, used);
    if (!stable) return false;                     // arena exhausted this dispatch
    Value v{}; v.type = ValueType::StringRef; v.str = stable;
    out.put(e.out_key, v);
    return true;
}


bool tuya_dp_expand_position_overflow(const TuyaDpMapEntry& e, const Value& raw,
                                       RuntimeContext&,
                                       FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    std::int64_t v = 0;
    if (raw.type == ValueType::Int)       v = raw.i;
    else if (raw.type == ValueType::Uint) v = static_cast<std::int64_t>(raw.u);
    else return false;
    if (v > 100) v = v > 150 ? 0 : 100;
    Value o{}; o.type = ValueType::Int; o.i = v;
    out.put(e.out_key, o);
    return true;
}

bool tuya_dp_expand_drop_above(const TuyaDpMapEntry& e, const Value& raw,
                                RuntimeContext&,
                                FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const auto* max = static_cast<const std::int32_t*>(e.expand_cfg);
    std::int64_t v = 0;
    if (raw.type == ValueType::Int)       v = raw.i;
    else if (raw.type == ValueType::Uint) v = static_cast<std::int64_t>(raw.u);
    else return false;
    if (max && v > *max) return true;   // claimed, nothing published
    Value o{}; o.type = ValueType::Int; o.i = v;
    out.put(e.out_key, o);
    return true;
}

bool tuya_dp_expand_ignore(const TuyaDpMapEntry&, const Value&, RuntimeContext&,
                           FixedPayload<ZHC_FIXED_PAYLOAD_CAP>&) {
    return true;  // claimed, nothing published
}

bool tuya_dp_expand_raw_u32(const TuyaDpMapEntry& e, const Value& raw,
                             RuntimeContext&,
                             FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const auto* spec = static_cast<const TuyaRawU32Spec*>(e.expand_cfg);
    if (!spec || raw.type != ValueType::BytesRef) return false;
    float f = 0.0f;
    const auto b = raw.bytes;
    if (b.size() >= spec->min_len && b.size() >= static_cast<std::size_t>(spec->offset) + 4) {
        const std::uint32_t u = (static_cast<std::uint32_t>(b[spec->offset]) << 24) |
                                (static_cast<std::uint32_t>(b[spec->offset + 1]) << 16) |
                                (static_cast<std::uint32_t>(b[spec->offset + 2]) << 8) |
                                 static_cast<std::uint32_t>(b[spec->offset + 3]);
        f = static_cast<float>(u) / static_cast<float>(spec->divisor ? spec->divisor : 1);
    }
    Value v{}; v.type = ValueType::Float; v.f = f;
    out.put(e.out_key, v);
    return true;
}

// ── exposes_from_dp_map ──────────────────────────────────────────────────
namespace {
struct KeyUnit { const char* key; const char* unit; };
// Keys a Tuya device reports and nobody writes, with the unit HA expects.
constexpr KeyUnit kReadOnlyKeys[] = {
    {"temperature", "°C"}, {"local_temperature", "°C"}, {"device_temperature", "°C"},
    {"humidity", "%"}, {"soil_moisture", "%"}, {"battery", "%"},
    {"illuminance", "lx"}, {"illuminance_lux", "lx"}, {"co2", "ppm"}, {"pm25", "µg/m³"},
    {"pm10", "µg/m³"}, {"pm1", "µg/m³"}, {"voc", "ppb"}, {"tvoc", "µg/m³"},
    {"formaldehyde", "mg/m³"}, {"power", "W"}, {"energy", "kWh"}, {"produced_energy", "kWh"},
    {"voltage", "V"}, {"current", "A"}, {"power_factor", "%"}, {"pressure", "hPa"},
    {"target_distance", "m"}, {"distance", "m"}, {"water_consumed", "L"}, {"flow", "L/min"},
    {"noise", "dB"}, {"luminance", "lx"},
    {"battery_low", nullptr}, {"battery_state", nullptr}, {"presence", nullptr},
    {"occupancy", nullptr}, {"contact", nullptr}, {"water_leak", nullptr}, {"smoke", nullptr},
    {"gas", nullptr}, {"carbon_monoxide", nullptr}, {"tamper", nullptr}, {"vibration", nullptr},
    {"action", nullptr}, {"running_state", nullptr}, {"linkquality", nullptr},
    {"air_quality", nullptr}, {"fault", nullptr}, {"error", nullptr}, {"warning", nullptr},
    {"motion_state", nullptr}, {"status", nullptr}, {"alarm_state", nullptr}, {"fire", nullptr},
};
// Suffixes of reported-only keys (temperature_alarm, soil_temperature, ...).
constexpr const char* kReadOnlySuffixes[] = {"_temperature", "_humidity", "_alarm", "_leak", "_detected"};

bool ends_with(const char* s, const char* suf) {
    const std::size_t n = std::strlen(s), m = std::strlen(suf);
    return n >= m && std::strcmp(s + n - m, suf) == 0;
}

const KeyUnit* read_only_key(const char* key) {
    for (const auto& k : kReadOnlyKeys) if (std::strcmp(k.key, key) == 0) return &k;
    return nullptr;
}
bool read_only_suffix(const char* key) {
    if (ends_with(key, "_setpoint")) return false;
    for (const char* suf : kReadOnlySuffixes) if (ends_with(key, suf)) return true;
    return false;
}
const char* unit_for(const char* key) {
    if (const KeyUnit* k = read_only_key(key)) return k->unit;
    if (ends_with(key, "_temperature") || ends_with(key, "_setpoint")) return "°C";
    if (ends_with(key, "_humidity")) return "%";
    return nullptr;
}
}  // namespace

std::size_t exposes_from_dp_map(const TuyaDatapointMap& map, Expose* out, std::size_t cap,
                                const char** labels, std::size_t labels_cap) {
    std::size_t n = 0, l = 0;
    for (std::uint8_t i = 0; i < map.count && n < cap; i++) {
        const TuyaDpMapEntry& e = map.entries[i];
        if (!e.out_key || !e.out_key[0]) continue;
        bool seen = false;   // a key mapped from several datapoints is one expose
        for (std::size_t j = 0; j < n && !seen; j++) seen = std::strcmp(out[j].name, e.out_key) == 0;
        if (seen) continue;

        Expose x{};
        x.name = e.out_key;
        const bool as_enum = e.type == TuyaDpType::Enum
                             ? !(e.flags & kTuyaDpFlagEnumBool)
                             : (e.type == TuyaDpType::Bool && (e.flags & kTuyaDpFlagBoolEnum));
        if (as_enum) {
            x.type = ExposeType::Enum;
            if (e.enum_table && e.enum_count && l + e.enum_count <= labels_cap) {
                x.enum_values = labels + l;
                for (std::uint8_t k = 0; k < e.enum_count; k++) labels[l++] = e.enum_table[k].label;
                x.enum_count = e.enum_count;
            }
        } else if (e.type == TuyaDpType::Bool || e.type == TuyaDpType::Enum) {
            x.type = ExposeType::Binary;
        } else if (e.type == TuyaDpType::Numeric) {
            x.type = ExposeType::Numeric;
            x.unit = unit_for(e.out_key);
        } else if (e.type == TuyaDpType::String) {
            x.type = ExposeType::String;
        } else {
            continue;   // Raw / Bitmap: nothing a UI can show or set
        }
        const bool ro = read_only_key(e.out_key) != nullptr || read_only_suffix(e.out_key);
        x.access = ro ? Access::State : Access::StateSet;
        if (std::strcmp(e.out_key, "battery") == 0 || std::strcmp(e.out_key, "linkquality") == 0)
            x.category = ExposeCategory::Diagnostic;
        out[n++] = x;
    }
    return n;
}

namespace {
constexpr std::size_t  kTempUnitSlot   = 0;   // DeviceRuntimeState::scratch index
// scratch holds the unit DP's wire value + 1 (0 = not reported since boot);
// until then the host's persisted temperature_unit decides, as z2m's
// meta.state does across a restart (security review 2026-11-03 F-04).
constexpr std::uint8_t kUnitFahrenheit = 1;
constexpr const char*  kUnitLabels[]   = { "celsius", "fahrenheit" };
}  // namespace

bool tuya_dp_expand_temperature_unit(const TuyaDpMapEntry& e, const Value& raw,
                                      RuntimeContext& ctx,
                                      FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    if (raw.type != ValueType::Uint || raw.u > kUnitFahrenheit || e.enum_count <= raw.u) return false;
    if (auto* st = ctx.device_state()) st->scratch[kTempUnitSlot] = static_cast<std::uint8_t>(raw.u + 1);
    Value v{};
    v.type = ValueType::StringRef;
    v.str  = e.enum_table[raw.u].label;
    out.put(e.out_key, v);
    return true;
}

bool tuya_dp_expand_temperature_in_unit(const TuyaDpMapEntry& e, const Value& raw,
                                         RuntimeContext& ctx,
                                         FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    if (raw.type != ValueType::Int) return false;
    float t = static_cast<float>(raw.i) / 10.0f;
    auto* st = ctx.device_state();
    // Neither reported nor kept: Celsius, as upstream with an unset unit. Not
    // cached, so a value the host restores after this frame still counts.
    const int unit = st && st->scratch[kTempUnitSlot] ? st->scratch[kTempUnitSlot] - 1
                                                      : ctx.state_index("temperature_unit", kUnitLabels, 2);
    if (st && unit >= 0) st->scratch[kTempUnitSlot] = static_cast<std::uint8_t>(unit + 1);
    if (unit == kUnitFahrenheit) t = (t - 32.0f) * 5.0f / 9.0f;
    Value v{};
    v.type = ValueType::Float;
    v.f    = t;
    out.put(e.out_key, v);
    return true;
}

}  // namespace zhc::tuya
