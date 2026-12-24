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
    // Indicators from the objectives XML (entry 406): VE 19/23
    // and NMC 7/10 carry one; objectives without an <indicator>
    // stay ScriptGated (WTHK 1 + GU 17 + VE 4 + NMC 3 = 25).
    std::size_t scriptGated = 0;
    for (std::size_t i = 0; i < count; ++i) {
        if (chain[i].trigger == Trigger::ScriptGated) ++scriptGated;
    }
    passed &= check(scriptGated == 25,
                    "script-gated = XML objectives w/o indicator");
    passed &= check(sdie_campaign_reach_indicator_count() == 40,
                    "40 objectives with real XML indicator");
    const RuntimeObjective* veFirst = nullptr;
    const RuntimeObjective* gu015 = nullptr;
    for (std::size_t i = 0; i < count; ++i) {
        if (std::strcmp(chain[i].name,
                        "M_VE_GO_TO_FIRST_VENDOR") == 0) {
            veFirst = &chain[i];
        }
        if (std::strcmp(chain[i].name, "M_GU_015") == 0) {
            gu015 = &chain[i];
        }
    }
    passed &= check(veFirst != nullptr &&
                        std::strcmp(veFirst->indicator,
                                    "VEMission-KwanVendor:spawn") ==
                            0 &&
                        std::strcmp(veFirst->blip, "social") == 0,
                    "VE first vendor indicator/blip from XML");
    passed &= check(gu015 != nullptr &&
                        std::strcmp(gu015->indicator2,
                                    "GUMission-Spawner_ConroyThug_"
                                    "02:spawn") == 0,
                    "M_GU_015 second enemy indicator");

    // Intro anchors identified by in-record string (Game.big
    // entry 4180); unidentified indicator objects get no marker.
    passed &= check(sdie_campaign_anchor_count() == 7,
                    "7 identified intro anchors");
    const IntroAnchor* jackie = findIntroAnchor("Jackie");
    passed &= check(jackie != nullptr && !jackie->inferred &&
                        std::abs(jackie->pos[0] - 1059.115F) <
                            0.01F &&
                        std::abs(jackie->pos[1] - (-41.165F)) <
                            0.01F,
                    "Jackie spawn anchor transform");
    const IntroAnchor* mrsBao = findIntroAnchor("MrsBao");
    passed &= check(mrsBao != nullptr && mrsBao->inferred,
                    "MrsBao tea-vendor role flagged inferred");
    passed &= check(markerAnchorForObjective("M_GU_002") ==
                        jackie,
                    "follow-Jackie marker anchor");
    passed &= check(
        markerAnchorForObjective("M_NMC_FIND_MING") == nullptr &&
            markerAnchorForObjective("M_VE_GO_TO_FIRST_VENDOR") ==
                nullptr &&
            markerAnchorForObjective("M_WTHK_Follow_Naz") ==
                nullptr,
        "no invented marker for unidentified objects");

    // NIS camera clip inventory: all 20 intro scenes have one;
    // playback stays OPEN (no fake camera).
    passed &= check(sdie_campaign_nis_camera_count() == 20,
                    "20 NIS scenes with camera clip");
    std::size_t cameraCount = 0;
    const NisCameraClip* cameras =
        introNisCameraClips(cameraCount);
    passed &= check(cameraCount == 20 &&
                        std::strcmp(cameras[0].scene,
                                    "GAME_INTRO_OPENING") == 0 &&
                        std::strcmp(cameras[0].cameraClip,
                                    "NIS_GAME_INTRO_OPENING_"
                                    "CAMERA") == 0 &&
                        cameras[0].clipCount == 22,
                    "GAME_INTRO_OPENING camera clip inventory");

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
