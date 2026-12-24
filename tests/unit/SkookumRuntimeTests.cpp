// Tests for sdie::skookum runtime-event decoding. Byte layouts
// are the forms verified 24.12.2026 against the user's own
// Global.big (711 demand-loaded binaries); see
// docs/SKOOKUM-RUNTIME.md for corpus counts. Synthetic data
// only -- no proprietary names beyond objective/NIS metadata
// already catalogued in SkookumGameslice.

#include "sdie/SkookumRuntime.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string_view>
#include <vector>

namespace {

bool check(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        return false;
    }
    return true;
}

void appendU16(std::vector<std::uint8_t>& out, std::uint16_t v) {
    out.push_back(static_cast<std::uint8_t>(v & 0xFFU));
    out.push_back(static_cast<std::uint8_t>((v >> 8U) & 0xFFU));
}

void appendU32(std::vector<std::uint8_t>& out, std::uint32_t v) {
    for (int shift = 0; shift < 32; shift += 8) {
        out.push_back(
            static_cast<std::uint8_t>((v >> shift) & 0xFFU));
    }
}

void appendStringLiteral(std::vector<std::uint8_t>& out,
                         std::uint16_t src, const char* text) {
    const std::size_t length = std::strlen(text);
    out.push_back(0x04U);
    appendU16(out, src);
    out.push_back(0x04U);
    appendU32(out, static_cast<std::uint32_t>(length));
    for (std::size_t i = 0; i < length; ++i) {
        out.push_back(static_cast<std::uint8_t>(text[i]));
    }
}

void appendFloatLiteral(std::vector<std::uint8_t>& out,
                        std::uint16_t src, float value) {
    std::uint32_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    out.push_back(0x04U);
    appendU16(out, src);
    out.push_back(0x03U);
    appendU32(out, bits);
}

// Implicit-receiver invocation header + argc; caller appends
// arguments and the 0x00 trailer.
void appendImplicitInvocation(std::vector<std::uint8_t>& out,
                              std::uint16_t src,
                              std::uint8_t kind,
                              std::uint32_t symbol,
                              std::uint8_t argc) {
    out.push_back(0x0EU);
    appendU16(out, src);
    out.push_back(0x00U);
    out.push_back(kind);
    appendU32(out, symbol);
    appendU32(out, 0xFFFFFFFFU);
    out.push_back(argc);
}

constexpr std::uint32_t kObjStart = 0x0372964CU;
constexpr std::uint32_t kObjEnd = 0xE1ADA19EU;
constexpr std::uint32_t kWait = 0x2E8C31C8U;
constexpr std::uint32_t kNis = 0x0EE30527U;
constexpr std::uint32_t kSpawn = 0x505DF2F9U;

} // namespace

int main() {
    using namespace sdie::skookum;
    bool passed = true;

    // Objective start/end + wait, in the exact sequence shape
    // of Global.big entry 183 (C_PS_Start_2, then Wait 3.0).
    std::vector<std::uint8_t> binary;
    appendImplicitInvocation(binary, 454, 1, kObjStart, 1);
    appendStringLiteral(binary, 471, "C_PS_Start_2");
    binary.push_back(0x00U);
    appendImplicitInvocation(binary, 559, 1, kObjEnd, 1);
    appendStringLiteral(binary, 578, "C_PS_Start_2");
    binary.push_back(0x00U);
    appendImplicitInvocation(binary, 596, 2, kWait, 1);
    appendFloatLiteral(binary, 606, 3.0F);
    binary.push_back(0x00U);
    appendImplicitInvocation(binary, 620, 2, kWait, 0);
    binary.push_back(0x00U);

    const std::vector<RuntimeEvent> events =
        decodeRuntimeEvents(binary.data(), binary.size());
    passed &= check(events.size() == 4, "objective/wait events");
    passed &= check(events.size() == 4 &&
                        events[0].kind ==
                            RuntimeEventKind::ObjectiveStart &&
                        events[0].name == "C_PS_Start_2" &&
                        events[0].sourceIndex == 454 &&
                        events[1].kind ==
                            RuntimeEventKind::ObjectiveEnd &&
                        events[2].kind ==
                            RuntimeEventKind::WaitSeconds &&
                        std::fabs(events[2].seconds - 3.0F) < 0.001F &&
                        events[3].kind ==
                            RuntimeEventKind::WaitFrame,
                    "objective/wait fields");

    ObjectiveTracker tracker;
    for (const RuntimeEvent& event : events) {
        applyObjectiveEvent(tracker, event);
    }
    passed &= check(tracker.active.empty() &&
                        tracker.startedCount == 1 &&
                        tracker.endedCount == 1 &&
                        tracker.unmatchedEndCount == 0,
                    "tracker start/end pair");
    // Real binaries contain unmatched ends (EMPTY_OBJECTIVE_PDA
    // in entry 372) and duplicate starts: counted, not faked.
    RuntimeEvent unmatched;
    unmatched.kind = RuntimeEventKind::ObjectiveEnd;
    unmatched.name = "EMPTY_OBJECTIVE_PDA";
    passed &= check(applyObjectiveEvent(tracker, unmatched) ==
                            ObjectiveApply::UnmatchedEnd &&
                        tracker.unmatchedEndCount == 1,
                    "tracker unmatched end");
    RuntimeEvent start;
    start.kind = RuntimeEventKind::ObjectiveStart;
    start.name = "M_VE_GO_TO_FIRST_VENDOR";
    applyObjectiveEvent(tracker, start);
    passed &= check(applyObjectiveEvent(tracker, start) ==
                            ObjectiveApply::DuplicateStart &&
                        objectiveActive(tracker, start.name) &&
                        tracker.active.size() == 1,
                    "tracker duplicate start");

    // NIS play: identifier+type receiver, path + Settings +
    // literal third argument (entry 183 shape, argc 2 here).
    std::vector<std::uint8_t> nis;
    nis.push_back(0x0EU);
    appendU16(nis, 325);
    nis.push_back(0x03U);
    appendU16(nis, 316);
    appendU32(nis, 0x790723E1U);
    nis.push_back(0x04U);
    appendU16(nis, 306);
    nis.push_back(0x06U);
    appendU32(nis, 0x75C42DE0U);
    nis.push_back(2U);
    appendU32(nis, kNis);
    appendU32(nis, 0xFFFFFFFFU);
    nis.push_back(2U);
    appendStringLiteral(nis, 336,
                        "\\Global\\NIS\\TENG_CASE_01_POPSTAR");
    appendStringLiteral(nis, 375, "Settings_PS_Start_Pendrew_Nis");
    nis.push_back(0x00U);
    const std::vector<RuntimeEvent> nisEvents =
        decodeRuntimeEvents(nis.data(), nis.size());
    passed &= check(nisEvents.size() == 1 &&
                        nisEvents[0].kind ==
                            RuntimeEventKind::NisPlay &&
                        nisEvents[0].secondary ==
                            "Settings_PS_Start_Pendrew_Nis",
                    "NIS play event");

    // Spawn: identifier receiver, ident/ident/float/list of 4
    // strings (entry 802 shape).
    std::vector<std::uint8_t> spawn;
    spawn.push_back(0x0EU);
    appendU16(spawn, 645);
    spawn.push_back(0x02U);
    appendU16(spawn, 632);
    appendU32(spawn, 0xDF2373B9U);
    spawn.push_back(0x00U);
    spawn.push_back(1U);
    appendU32(spawn, kSpawn);
    appendU32(spawn, 0xFFFFFFFFU);
    spawn.push_back(4U);
    for (int a = 0; a < 2; ++a) {
        spawn.push_back(0x02U);
        appendU16(spawn, static_cast<std::uint16_t>(660 + a));
        appendU32(spawn, 0x30777C71U);
        spawn.push_back(0x00U);
    }
    appendFloatLiteral(spawn, 684, 0.0F);
    spawn.push_back(0x05U);
    appendU16(spawn, 691);
    spawn.push_back(0x00U);
    spawn.push_back(4U);
    spawn.push_back(0x00U);
    appendStringLiteral(spawn, 692, "PuiPui");
    appendStringLiteral(spawn, 701, "SP_MD_NP_11");
    appendStringLiteral(spawn, 716, "004");
    appendStringLiteral(spawn, 724, "A");
    spawn.push_back(0x00U);
    const std::vector<RuntimeEvent> spawnEvents =
        decodeRuntimeEvents(spawn.data(), spawn.size());
    passed &= check(spawnEvents.size() == 1 &&
                        spawnEvents[0].kind ==
                            RuntimeEventKind::Spawn &&
                        spawnEvents[0].name == "PuiPui" &&
                        spawnEvents[0].secondary == "SP_MD_NP_11" &&
                        spawnEvents[0].tertiary == "004" &&
                        spawnEvents[0].quaternary == "A",
                    "spawn event");

    // Conditional gate: 0x0A header + check invocation.
    std::vector<std::uint8_t> gate = {0x0AU, 0x78U, 0x01U, 0x01U,
                                      0x00U, 0x00U, 0x00U, 0x0EU,
                                      0x87U, 0x01U, 0x02U, 0x7AU,
                                      0x01U};
    appendU32(gate, 0xDF2373B9U);
    gate.push_back(0x00U);
    gate.push_back(1U);
    appendU32(gate, 0x39E58441U);
    appendU32(gate, 0xFFFFFFFFU);
    gate.push_back(0U);
    gate.push_back(0U);
    const std::vector<RuntimeEvent> gateEvents =
        decodeRuntimeEvents(gate.data(), gate.size());
    passed &= check(gateEvents.size() == 1 &&
                        gateEvents[0].kind ==
                            RuntimeEventKind::ConditionalGate &&
                        gateEvents[0].checkSymbol == 0x39E58441U,
                    "conditional gate event");

    // Strictness: wrong trailer, wrong scope, negative wait,
    // empty objective name and truncated input yield no event.
    std::vector<std::uint8_t> bad;
    appendImplicitInvocation(bad, 10, 1, kObjStart, 1);
    appendStringLiteral(bad, 20, "M_VE_START");
    bad.push_back(0x01U); // trailer must be 0x00
    appendImplicitInvocation(bad, 30, 2, kWait, 1);
    appendFloatLiteral(bad, 40, -1.0F);
    bad.push_back(0x00U);
    appendImplicitInvocation(bad, 50, 1, kObjStart, 1);
    appendStringLiteral(bad, 60, "");
    bad.push_back(0x00U);
    passed &= check(decodeRuntimeEvents(bad.data(), bad.size())
                        .empty(),
                    "strict rejection");
    passed &= check(decodeRuntimeEvents(nullptr, 0).empty() &&
                        decodeRuntimeEvents(binary.data(), 5)
                            .empty(),
                    "null/truncated rejected");

    if (!passed) {
        return 1;
    }
    std::cout << "SkookumRuntime tests passed\n";
    return 0;
}
