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
    passed &= check(count == 9, "chain has nine missions");
    passed &= check(validateChain(), "chain validates");
    passed &= check(std::strcmp(all[0].id, "vendor-extortion") == 0,
                    "chain starts with vendor extortion");
    passed &= check(std::strcmp(all[4].id, "mrs-chus-revenge") == 0,
                    "mrs chu revenge is fifth");
    passed &= check(std::strcmp(all[8].id, "hotshot-lead") == 0,
                    "chain ends with hotshot lead");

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
                        std::strcmp(afterVendor->id, "amanda") == 0,
                    "amanda follows vendor extortion");
    const Mission* afterMrsChu = nextMission("mrs-chus-revenge");
    passed &= check(afterMrsChu != nullptr &&
                        std::strcmp(afterMrsChu->id, "club-bam-bam") == 0,
                    "club bam bam follows mrs chu revenge");
    passed &= check(nextMission("hotshot-lead") == nullptr,
                    "no mission after the last one");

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
    passed &= check(sdie_story_mission_count() == 9, "bridge mission count");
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

    if (!passed) {
        return 1;
    }
    std::cout << "All story mission tests passed.\n";
    return 0;
}
