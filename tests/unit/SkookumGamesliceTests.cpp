// Tests for sdie::skookum (Skookum gameslice binaries + metagame
// mission catalog). Expected values verified offline 24.12.2026
// against the user's own Global.big; see docs/SKOOKUM-GAMESLICES.md.

#include "sdie/SkookumGameslice.hpp"
#include "sdie/StoryMissions.hpp"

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

void appendLiteral(std::vector<std::uint8_t>& out, const char* text) {
    const std::size_t length = std::strlen(text);
    out.push_back(0x04);
    out.push_back(0x24);
    out.push_back(0x00);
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
    using namespace sdie::skookum;
    bool passed = true;

    // Parser: synthetic demand-loaded binary (class count, symbol,
    // string-literal nodes in the verified encoding).
    std::vector<std::uint8_t> binary = {0x08, 0x00, 0x00, 0x00,
                                        0xDC, 0xC3, 0x0E, 0xA1};
    appendLiteral(binary, "$MISSION_NIGHTMARKETCHASE_FAIL_001");
    appendLiteral(binary, "\\\\Global\\NIS\\CHASE_INTRO");
    appendLiteral(binary, "SP_M_NMC_1");
    const GamesliceBinary parsed =
        parseGamesliceBinary(binary.data(), binary.size());
    passed &= check(parsed.valid, "synthetic binary parses");
    passed &= check(parsed.classCount == 8, "class count");
    passed &= check(parsed.firstClassSymbol == 0xA10EC3DCU,
                    "first class symbol (NMC entry 220)");
    passed &= check(parsed.literals.size() == 3, "literal count");
    passed &= check(parsed.missionKeyCount == 1, "mission key count");
    passed &= check(parsed.nisPathCount == 1, "NIS path count");
    passed &= check(!parseGamesliceBinary(nullptr, 0).valid,
                    "null rejected");
    const std::uint8_t bad[] = {0, 0, 0, 0, 1, 2, 3, 4};
    passed &= check(!parseGamesliceBinary(bad, sizeof(bad)).valid,
                    "zero class count rejected");

    // Catalog: all metagame mission definitions.
    std::size_t defCount = 0;
    const MissionDefinition* defs = missionDefinitions(defCount);
    passed &= check(defCount == 83, "83 mission definitions");
    passed &= check(validateCatalog(), "catalog validates");
    const MissionDefinition* ve = findMissionDefinition("M_VE");
    passed &= check(ve != nullptr && ve->globalEntry == 372 &&
                        ve->classCount == 13 && ve->childCount == 10,
                    "M_VE definition + entry 372");
    passed &= check(ve != nullptr && ve->prerequisiteCount == 1 &&
                        std::strcmp(ve->prerequisites[0], "M_GU") == 0,
                    "M_VE prerequisites M_GU");
    const MissionDefinition* wed = findMissionDefinition("M_WED");
    passed &= check(wed != nullptr && wed->globalEntry == 488 &&
                        wed->prerequisiteCount == 2,
                    "M_WED entry/prerequisites");
    // Full story chain is in the catalog, not just the twelve:
    // starter -> welcome -> going under -> ... -> big smile lee.
    passed &= check(findMissionDefinition("M_STARTER") != nullptr &&
                        findMissionDefinition("M_WTHK") != nullptr &&
                        findMissionDefinition("M_BSL") != nullptr &&
                        findMissionDefinition("M_HS") != nullptr,
                    "full story missions present");
    const MissionDefinition* bsl = findMissionDefinition("M_BSL");
    passed &= check(bsl != nullptr && bsl->globalEntry == 1037,
                    "M_BSL entry identified");
    int withEntry = 0;
    for (std::size_t i = 0; i < defCount; ++i) {
        if (defs[i].globalEntry >= 0) {
            ++withEntry;
        }
    }
    passed &= check(withEntry == 41, "41 definitions have entries");

    // Bindings: twelve playable missions -> real binaries.
    std::size_t bindCount = 0;
    missionBindings(bindCount);
    passed &= check(bindCount == 12, "12 mission bindings");
    const MissionBinding* amanda = findMissionBinding("amanda");
    passed &= check(amanda != nullptr &&
                        amanda->entries[0].globalEntry == 380 &&
                        amanda->objectiveCount == 10,
                    "amanda binding");
    const MissionBinding* popstar = findMissionBinding("popstar-lead");
    passed &= check(popstar != nullptr && popstar->entryCount == 4 &&
                        popstar->entries[0].globalEntry == 183 &&
                        popstar->objectiveCount == 56,
                    "popstar: start+3 leads, 56 objectives");
    const MissionBinding* hotshot = findMissionBinding("hotshot-lead");
    passed &= check(hotshot != nullptr && hotshot->entryCount == 3 &&
                        hotshot->objectiveCount == 39,
                    "hotshot binding");
    const MissionBinding* bride = findMissionBinding("bride-to-be");
    passed &= check(bride != nullptr && bride->objectiveCount == 16 &&
                        bride->nisSceneCount == 6,
                    "bride binding");
    // Every binding NIS scene that StoryMissions claims as a
    // scene must be accounted for: bytecode NIS basenames are
    // the ground truth (some code scenes, e.g. Amanda WALKING,
    // are not referenced by the mission binary; see docs).
    const MissionBinding* tnb = findMissionBinding("meet-the-new-boss");
    bool tnbHasIntro = false;
    if (tnb != nullptr) {
        for (std::size_t i = 0; i < tnb->nisSceneCount; ++i) {
            if (std::strcmp(tnb->nisScenes[i], "NEW_BOSS_INTRO") == 0) {
                tnbHasIntro = true;
            }
        }
    }
    passed &= check(tnbHasIntro, "TNB bytecode references NEW_BOSS_INTRO");
    std::size_t spawnCount = 0;
    const SpawnSet* spawns = missionSpawnSets(spawnCount);
    passed &= check(spawnCount == 13 &&
                        std::strcmp(spawns[12].name, "SP_M_VE_2") == 0,
                    "13 mission spawn sets from Game.big");
    passed &= check(sdie_skookum_definition_count() == 83 &&
                        sdie_skookum_binding_count() == 12 &&
                        sdie_skookum_binding_entry(0) == 372,
                    "C bridge");

    if (!passed) {
        return 1;
    }
    std::cout << "SkookumGameslice tests passed\n";
    return 0;
}
