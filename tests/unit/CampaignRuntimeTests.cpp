// Host tests for sdie::campaign (CampaignRuntime) + Skookum
// expression census. Expected values extracted offline from the
// user's real files (24.12.2026 FINAL RESET re-audit); see
// docs/FINAL-RESET-CAMPAIGN.md.

#include "sdie/CampaignRuntime.hpp"
#include "sdie/SkookumGameslice.hpp"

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
void appendLiteral(std::vector<std::uint8_t>& out,
                   std::uint16_t sourceIndex, const char* text) {
    const std::size_t length = std::strlen(text);
    out.push_back(0x04);
    out.push_back(static_cast<std::uint8_t>(sourceIndex & 0xFFU));
    out.push_back(static_cast<std::uint8_t>(sourceIndex >> 8U));
    out.push_back(0x04);
    for (int shift = 0; shift < 32; shift += 8) {
        out.push_back(
            static_cast<std::uint8_t>((length >> shift) & 0xFFU));
    }
    for (std::size_t i = 0; i < length; ++i) {
        out.push_back(static_cast<std::uint8_t>(text[i]));
    }
}
} // namespace

int main() {
    using namespace sdie::campaign;
    bool passed = true;

    passed &= check(validateCampaignRuntime(), "runtime validates");
    passed &= check(sdie_campaign_validate() == 1, "C bridge");
    passed &= check(sdie_campaign_objective_count() == 65,
                    "65 intro objectives (3+29+23+10)");
    std::size_t count = 0;
    const RuntimeObjective* chain = introObjectiveChain(count);
    passed &= check(std::strcmp(chain[0].mission, "M_WTHK") == 0 &&
                        std::strcmp(chain[64].mission, "M_NMC") == 0,
                    "chain WTHK..NMC");
    // VE/NMC have no indicator data: all ScriptGated, honestly.
    std::size_t scriptGated = 0;
    for (std::size_t i = 0; i < count; ++i) {
        if (chain[i].trigger == Trigger::ScriptGated) ++scriptGated;
    }
    passed &= check(scriptGated >= 33,
                    "VE+NMC objectives script-gated");

    // Spawn plan: original intro anchor, not Night Market.
    const SpawnPlan plan = introSpawnPlan();
    passed &= check(std::strcmp(plan.slice, "STARTER_1") == 0 &&
                        std::strcmp(plan.nisScene,
                                    "GAME_INTRO_OPENING") == 0,
                    "spawn slice/scene");
    passed &= check(std::abs(plan.anchor[0] - (-1804.14F)) < 0.1F &&
                        std::abs(plan.anchor[1] - (-1637.19F)) < 0.1F,
                    "NIS marker anchor");
    passed &= check(std::abs(plan.forceTime - 23.5F) < 0.01F &&
                        std::strcmp(plan.forceWeather,
                                    "heavyrain") == 0,
                    "WTHK force time/weather");
    passed &= check(!plan.headingKnown && !plan.nisPlayable &&
                        plan.blockedReason[0] != '\0',
                    "spawn honestly blocked (pose/NIS OPEN)");

    // State machine: starts at M_STARTER with no active
    // objective (blocked awaiting script), cannot skip slices
    // with incomplete mission objectives unless script says so.
    IntroRuntime runtime;
    passed &= check(std::strcmp(currentMission(runtime),
                                "M_STARTER") == 0 &&
                        activeObjective(runtime) == nullptr &&
                        blockedReason(runtime)[0] != '\0',
                    "starts blocked at M_STARTER");
    passed &= check(advanceSlice(runtime, true),
                    "script advances STARTER_1");
    passed &= check(std::strcmp(currentSliceName(runtime),
                                "WTHK_1_Intro") == 0,
                    "now WTHK_1_Intro");
    const RuntimeObjective* active = activeObjective(runtime);
    passed &= check(active != nullptr &&
                        std::strcmp(active->mission, "M_WTHK") == 0,
                    "first WTHK objective active");
    passed &= check(!advanceSlice(runtime, false),
                    "slice advance refused, objectives open");
    // Wrong indicator / wrong script name must not complete.
    passed &= check(!reachIndicator(runtime, "nope"),
                    "wrong indicator rejected");
    passed &= check(!scriptObjectiveDone(runtime, "nope"),
                    "wrong script objective rejected");
    // Drain WTHK objectives via their real trigger type.
    for (int guard = 0; guard < 10; ++guard) {
        active = activeObjective(runtime);
        if (active == nullptr ||
            std::strcmp(active->mission, "M_WTHK") != 0) {
            break;
        }
        const bool done =
            active->trigger == Trigger::ReachIndicator
                ? reachIndicator(runtime, active->indicator)
                : scriptObjectiveDone(runtime, active->name);
        passed &= check(done, "WTHK objective completes");
    }
    passed &= check(activeObjective(runtime) == nullptr,
                    "WTHK objectives exhausted, slices remain");
    passed &= check(blockedReason(runtime)[0] != '\0',
                    "blocked awaiting script after WTHK objectives");

    // Skookum expression census on a synthetic binary built from
    // corpus-verified node patterns: invocation argument, block
    // first statement, concat operator, source-index reset,
    // anchored float/symbol literal candidates.
    std::vector<std::uint8_t> binary = {0x02, 0, 0, 0,
                                        0x59, 0xF9, 0x63, 0x46};
    // ff ff ff ff 01 + string literal (invocation argument),
    // then concat operator node.
    binary.insert(binary.end(), {0xFF, 0xFF, 0xFF, 0xFF, 0x01});
    appendLiteral(binary, 100, "  (");
    binary.insert(binary.end(),
                  {0x0E, 0x6B, 0x00, 0x00, 0x01, 0x47, 0xBF, 0x8A,
                   0xF0, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00});
    appendLiteral(binary, 120, ") _gameslice_main called\n");
    // 05 block head (u16 = next literal - 1) + literal, with a
    // source-index reset (new routine).
    binary.insert(binary.end(), {0x05, 0x09, 0x00, 0x00, 0x03, 0x00});
    appendLiteral(binary, 10, "$MISSION_X_FAIL_001");
    // Anchored float literal candidate: 01 04 <u16> 03 <f32 3.0>
    // followed by tag 0x00; symbol candidate kind 6.
    binary.insert(binary.end(),
                  {0x01, 0x04, 0x20, 0x00, 0x03, 0x00, 0x00, 0x40,
                   0x40, 0x00, 0x01, 0x04, 0x30, 0x00, 0x06, 0xE7,
                   0x64, 0xA8, 0xE0, 0x01});
    const sdie::skookum::GamesliceBinary parsed =
        sdie::skookum::parseGamesliceBinary(binary.data(),
                                            binary.size());
    passed &= check(parsed.valid && parsed.literals.size() == 3,
                    "census binary parses");
    passed &= check(parsed.invocationArgumentCount == 2,
                    "invocation argument context");
    passed &= check(parsed.blockFirstCount == 1,
                    "block-first context");
    passed &= check(parsed.concatOperatorCount == 1,
                    "concat operator node");
    passed &= check(parsed.sourceIndexResets == 1,
                    "source index reset = routine boundary");
    passed &= check(parsed.floatLiteralCandidates == 1 &&
                        parsed.symbolLiteralCandidates == 1,
                    "anchored float/symbol candidates");
    passed &= check(parsed.literals[0].sourceIndex == 100,
                    "literal source index exposed");

    // RP_M_SU: 83rd definition from the re-audit.
    const sdie::skookum::MissionDefinition* rp =
        sdie::skookum::findMissionDefinition("RP_M_SU");
    passed &= check(rp != nullptr && rp->childCount == 6 &&
                        std::strcmp(rp->children[5], "SU6") == 0 &&
                        rp->globalEntry == -1,
                    "RP_M_SU replay definition, entry unknown");

    if (!passed) return 1;
    std::cout << "CampaignRuntimeTests: all checks passed\n";
    return 0;
}
