// Standalone tests for sdie::story (StoryMissions 2.3.0).
// Not wired into CMake yet (by design of this change); build with:
//   c++ -std=c++20 -I engine/core/include
//       engine/core/src/StoryMissions.cpp
//       tests/unit/StoryMissionsTests.cpp -o /tmp/story_tests
// Expected values were verified offline on the real
// AnimationNIS.big / UI.big (24.12.2026).

#include "sdie/StoryMissions.hpp"

#include <cmath>
#include <cstring>
#include <iostream>
#include <string_view>

namespace {

bool check(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        return false;
    }
    return true;
}

bool nearly(float left, float right, float epsilon = 0.01F) {
    return std::abs(left - right) <= epsilon;
}

} // namespace

int main() {
    using namespace sdie::story;
    bool passed = true;

    std::size_t count = 0;
    const Mission* all = missions(count);
    passed &= check(count == 12, "chain has twelve missions");
    passed &= check(validateChain(), "chain validates");
    // Storage order is stable for save masks, NOT play order.
    // Play order (chainRank) comes from the real dependency graph
    // in Global.big metagame XML (docs/STORY-MISSIONS.md):
    // VE -> NMC -> Popstar -> Amanda -> BBC -> NotPing(PB) ->
    // Hotshot(C_R) -> UnclePo -> Bride -> Wedding -> MrsChu ->
    // NewBoss (MrsChu/NewBoss parallel after C_R4).
    passed &= check(std::strcmp(all[0].id, "vendor-extortion") == 0 &&
                        all[0].chainRank == 0,
                    "vendor extortion storage 0, rank 0");
    const char* expectedOrder[] = {
        "vendor-extortion", "night-market-chase", "popstar-lead",
        "amanda", "club-bam-bam", "not-ping-lead", "hotshot-lead",
        "uncle-po", "bride-to-be", "the-wedding",
        "mrs-chus-revenge", "meet-the-new-boss"};
    for (int rank = 0; rank < 12; ++rank) {
        const Mission* byRank = nullptr;
        for (std::size_t i = 0; i < count; ++i) {
            if (all[i].chainRank == rank) {
                byRank = &all[i];
            }
        }
        passed &= check(byRank != nullptr &&
                            std::strcmp(byRank->id,
                                        expectedOrder[rank]) == 0,
                        "chainRank order matches dependency graph");
    }
    passed &= check(findMission("mrs-chus-revenge") != nullptr &&
                        findMission("mrs-chus-revenge")->chainRank >
                            findMission("the-wedding")->chainRank,
                    "mrs chu revenge is after the wedding (real graph)");
    passed &= check(findMission("meet-the-new-boss") != nullptr &&
                        std::strcmp(findMission("meet-the-new-boss")
                                        ->gamesliceId,
                                    "M_TNB") == 0 &&
                        std::strcmp(findMission("not-ping-lead")
                                        ->gamesliceId,
                                    "M_PB") == 0,
                    "gameslice ids M_TNB / M_PB");

    const Mission* amanda = findMission("amanda");
    passed &= check(amanda != nullptr && amanda->sceneCount == 4,
                    "amanda has four NIS scenes");
    passed &= check(amanda != nullptr &&
                        amanda->scenes[0].entryIndex == 332 &&
                        nearly(amanda->scenes[0].durationSeconds, 51.667F) &&
                        amanda->scenes[0].frames == 1551,
                    "amanda intro entry/duration/frames verified");
    passed &= check(amanda != nullptr &&
                        nearly(totalNisSeconds(*amanda), 220.4F, 0.1F),
                    "amanda NIS total ~220.4 s");

    const Mission* popstar = findMission("popstar-lead");
    passed &= check(popstar != nullptr &&
                        popstar->kind == MissionKind::PoliceCase &&
                        popstar->objectiveCount == 8,
                    "popstar is a police case with eight objectives");
    passed &= check(popstar != nullptr &&
                        popstar->scenes[2].weiClip == nullptr,
                    "popstar drug-deal scene has no Wei clip");

    const Mission* chase = findMission("night-market-chase");
    passed &= check(chase != nullptr && chase->titleKey == 0x0B8B2F6CU,
                    "night market chase DE title key");
    passed &= check(chase != nullptr &&
                        chase->scenes[1].faceEntry == 293 &&
                        chase->scenes[1].markerCutCount == 80,
                    "chase intro2 face entry and marker cuts");

    passed &= check(findMission("does-not-exist") == nullptr,
                    "unknown mission id rejected");
    passed &= check(findMission(nullptr) == nullptr, "null id rejected");

    const Mission* afterVendor = nextMission("vendor-extortion");
    passed &= check(afterVendor != nullptr &&
                        std::strcmp(afterVendor->id,
                                    "night-market-chase") == 0,
                    "night market chase follows vendor extortion");
    const Mission* afterPopstar = nextMission("popstar-lead");
    passed &= check(afterPopstar != nullptr &&
                        std::strcmp(afterPopstar->id, "amanda") == 0,
                    "amanda follows popstar lead (C_PS2 gate)");
    const Mission* afterWedding = nextMission("the-wedding");
    passed &= check(afterWedding != nullptr &&
                        std::strcmp(afterWedding->id,
                                    "mrs-chus-revenge") == 0,
                    "mrs chu revenge follows the wedding");
    passed &= check(nextMission("meet-the-new-boss") == nullptr,
                    "no mission after the last rank");

    // Every objective key is nonzero and tables are german_*.
    for (std::size_t i = 0; i < count; ++i) {
        for (std::size_t o = 0; o < all[i].objectiveCount; ++o) {
            passed &= check(all[i].objectives[o].locKey != 0 &&
                                std::strncmp(all[i].objectives[o].locTable,
                                             "german_", 7) == 0,
                            "objective key/table sane");
        }
    }

    // C bridge.
    passed &= check(sdie_story_mission_count() == 12, "bridge mission count");
    passed &= check(sdie_story_scene_count(1) == 4, "bridge amanda scenes");
    passed &= check(sdie_story_scene_count(99) == -1, "bridge bad index");
    passed &= check(sdie_story_objective_count(0) == 10,
                    "bridge vendor objectives");
    passed &= check(sdie_story_objective_key(0, 3) == 0x412394D2U,
                    "bridge objective key (butcher protection money)");
    passed &= check(sdie_story_objective_key(0, 99) == 0,
                    "bridge bad objective index");
    char buffer[32] = {};
    const int length = sdie_story_mission_id(3, buffer, sizeof(buffer));
    passed &= check(length == 18 &&
                        std::strcmp(buffer, "night-market-chase") == 0,
                    "bridge mission id");
    passed &= check(sdie_story_mission_id(3, buffer, 4) == -1,
                    "bridge small buffer rejected");
    passed &= check(nearly(sdie_story_mission_nis_seconds(0), 164.8F, 0.1F),
                    "bridge vendor NIS seconds");
    passed &= check(sdie_story_mission_nis_seconds(-1) < 0.0F,
                    "bridge bad mission seconds");


    // 2.5.0 missions, verified against AnimationNIS/UI.big.
    const Mission* bride = findMission("bride-to-be");
    passed &= check(bride != nullptr && bride->sceneCount == 5 &&
                        bride->objectiveCount == 9 &&
                        bride->titleKey == 0x8FF241F8U,
                    "bride to be scenes/objectives/title key");
    passed &= check(bride != nullptr &&
                        bride->scenes[0].entryIndex == 278 &&
                        nearly(bride->scenes[0].durationSeconds, 46.967F) &&
                        bride->scenes[0].frames == 1410 &&
                        bride->scenes[0].lightRigEntry == 316 &&
                        bride->scenes[0].markerCutCount == 10,
                    "bride intro entry/duration/frames/lightrig/cuts");
    passed &= check(bride != nullptr &&
                        nearly(totalNisSeconds(*bride), 171.8F, 0.1F),
                    "bride NIS total ~171.8 s");
    const Mission* wedding = findMission("the-wedding");
    passed &= check(wedding != nullptr && wedding->sceneCount == 8 &&
                        wedding->objectiveCount == 7 &&
                        wedding->scenes[0].entryIndex == 252 &&
                        wedding->scenes[0].animClipCount == 21 &&
                        wedding->scenes[6].weiClip == nullptr,
                    "wedding scenes/objectives/intro clips/po-flees");
    const Mission* notPing = findMission("not-ping-lead");
    passed &= check(notPing != nullptr &&
                        notPing->kind == MissionKind::PoliceCase &&
                        notPing->sceneCount == 1 &&
                        notPing->scenes[0].entryIndex == 422 &&
                        !notPing->scenes[0].hasMarker &&
                        notPing->objectiveCount == 6,
                    "not ping lead briefing/objectives");
    // Corrected objective/title keys (verified DE strings in
    // UI.big; previous keys were missing or wrong strings).
    passed &= check(findMission("hotshot-lead") != nullptr &&
                        findMission("hotshot-lead")->titleKey ==
                            0x54589055U &&
                        findMission("hotshot-lead")->objectives[0]
                                .locKey == 0x35306821U &&
                        findMission("hotshot-lead")->objectives[5]
                                .locKey == 0x8AD1082BU,
                    "hotshot title/lead1/bug keys corrected");
    passed &= check(findMission("uncle-po") != nullptr &&
                        findMission("uncle-po")->objectives[2].locKey ==
                            0x35068839U &&
                        findMission("meet-the-new-boss") != nullptr &&
                        findMission("meet-the-new-boss")->objectives[3]
                                .locKey == 0xB74B99C0U,
                    "uncle po / new boss objective keys corrected");
    passed &= check(notPing != nullptr &&
                        notPing->objectives[0].locKey == 0x91D4310DU &&
                        notPing->objectives[4].locKey == 0x7F6BEAC4U,
                    "not ping objectives are real M_PB objectives");
    passed &= check(!kRewardsDecodedFromOriginalData,
                    "rewards OPEN until entry 421 decoded");
    // Availability follows the dependency graph: a fresh save
    // starts in the intro chain (M_STARTER -> M_WTHK -> M_GU);
    // Vendor Extortion unlocks only after it (Teil C). Amanda
    // needs Popstar, Mrs. Chu needs Wedding+Hotshot.
    {
        SaveState save;
        passed &= check(!isAvailable(save, 0),
                        "fresh save: intro chain before vendor");
        save.introCompletedMask = kIntroAllDone;
        passed &= check(isAvailable(save, 0) && !isAvailable(save, 3) &&
                            !isAvailable(save, 1) &&
                            !isAvailable(save, 4),
                        "fresh save: only vendor extortion available");
        save.completedMask = (1U << 0) | (1U << 3) | (1U << 2);
        passed &= check(isAvailable(save, 1),
                        "amanda available after popstar lead");
        save.completedMask |= (1U << 10);
        passed &= check(!isAvailable(save, 4),
                        "mrs chu still needs hotshot (C_R4)");
        save.completedMask |= (1U << 8);
        passed &= check(isAvailable(save, 4) && isAvailable(save, 6),
                        "mrs chu + new boss available after wedding"
                        " and hotshot");
    }
    // Scripting: bride steps exist and a fresh save cannot start it
    // (dependency graph gates it); rewards are OPEN/all-zero.
    std::size_t brideSteps = 0;
    passed &= check(scriptSteps("bride-to-be", brideSteps) != nullptr &&
                        brideSteps == 9,
                    "bride script steps");
    SaveState fresh;
    fresh.introCompletedMask = kIntroAllDone;
    passed &= check(!isAvailable(fresh, 9) && isAvailable(fresh, 0),
                    "bride locked on a fresh save");
    // No invented rewards: every mission pays exactly zero
    // until amounts are decoded from Global.big entry 421.
    {
        std::size_t rewardMissionCount = 0;
        const Mission* rewardMissions =
            missions(rewardMissionCount);
        bool allZero = rewardMissionCount > 0;
        for (std::size_t i = 0; i < rewardMissionCount; ++i) {
            const Reward reward = rewardFor(rewardMissions[i].id);
            allZero &= reward.cashHkd == 0 && reward.triadXp == 0 &&
                       reward.copXp == 0 && reward.faceXp == 0;
            int bridgeOut[4] = {-1, -1, -1, -1};
            allZero &=
                sdie_story_reward(static_cast<int>(i), bridgeOut) ==
                    1 &&
                bridgeOut[0] == 0 && bridgeOut[1] == 0 &&
                bridgeOut[2] == 0 && bridgeOut[3] == 0;
        }
        const Reward unknown = rewardFor("no-such-mission");
        allZero &= unknown.cashHkd == 0 && unknown.triadXp == 0 &&
                   unknown.copXp == 0 && unknown.faceXp == 0;
        passed &= check(allZero,
                        "no invented mission rewards (OPEN/zero)");
    }
    passed &= check(sdie_story_scene_count(10) == 8 &&
                        sdie_story_objective_count(11) == 6 &&
                        sdie_story_script_step_count(9) == 9,
                    "bridge new mission counts");

    if (!passed) {
        return 1;
    }
    std::cout << "All story mission tests passed.\n";
    return 0;
}
