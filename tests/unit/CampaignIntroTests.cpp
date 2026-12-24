// Host tests for sdie::intro (CampaignIntro). Expected values
// were extracted offline from the user's real Global.big /
// AnimationNIS.big / UI.big / SFX.pck (24.12.2026); see
// docs/CAMPAIGN-INTRO.md for evidence and status taxonomy.

#include "sdie/CampaignIntro.hpp"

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
} // namespace

int main() {
    using namespace sdie::intro;
    bool passed = true;
    std::size_t count = 0;

    passed &= check(validateCampaignIntro(), "catalog validates");
    passed &= check(sdie_intro_validate() == 1, "C bridge validates");
    passed &= check(sdie_intro_mission_count() == 5, "5 intro missions");
    passed &= check(sdie_intro_slice_count() == 27, "27 slices");
    passed &= check(sdie_intro_objective_count() == 32,
                    "32 WTHK+GU objectives");
    passed &= check(sdie_intro_nis_count() == 20, "20 NIS scenes");

    const MissionStep* missions = introMissions(count);
    passed &= check(std::strcmp(missions[0].mission, "M_STARTER") == 0 &&
                        std::strcmp(missions[4].mission, "M_NMC") == 0,
                    "chain starts M_STARTER ends M_NMC");
    passed &= check(missions[1].globalEntry == 937 &&
                        missions[2].globalEntry == 149 &&
                        missions[3].globalEntry == 372 &&
                        missions[4].globalEntry == 220,
                    "Skookum entries WTHK/GU/VE/NMC");
    passed &= check(std::abs(missions[1].forceTime - 23.5F) < 0.01F &&
                        std::strcmp(missions[1].forceWeather,
                                    "heavyrain") == 0,
                    "WTHK 23:30 heavy rain from definition XML");

    const Objective* objectives = introObjectives(count);
    int wthk = 0;
    int gu = 0;
    for (std::size_t i = 0; i < count; ++i) {
        if (std::strcmp(objectives[i].mission, "M_WTHK") == 0) ++wthk;
        if (std::strcmp(objectives[i].mission, "M_GU") == 0) ++gu;
    }
    passed &= check(wthk == 3 && gu == 29, "objective split 3/29");
    passed &= check(std::strcmp(objectives[1].name,
                                "M_WTHK_Follow_Naz") == 0 &&
                        std::strcmp(objectives[1].blip,
                                    "mission_objective") == 0,
                    "follow-Naz objective with minimap blip");

    const NisScene* scenes = introNisScenes(count);
    passed &= check(std::strcmp(scenes[0].scene,
                                "GAME_INTRO_OPENING") == 0 &&
                        scenes[0].entryIndex == 163 &&
                        scenes[0].frames == 3331 &&
                        scenes[0].dialogueStreamId == 197672513U &&
                        scenes[0].dialogueCueCount == 39,
                    "opening NIS entry/frames/dialogue stream");
    // ARRESTED_INTRO belongs after M_NMC (literal in entry 220),
    // it must not appear in the intro catalog.
    for (std::size_t i = 0; i < count; ++i) {
        passed &= check(std::strcmp(scenes[i].scene,
                                    "ARRESTED_INTRO") != 0,
                        "ARRESTED_INTRO not in intro");
    }
    // Dialogue audio duration tracks anim duration (same scene),
    // except UNDERCOVER_INTRO whose stream runs ~2.5 s longer.
    for (std::size_t i = 0; i < count; ++i) {
        if (scenes[i].durationSeconds > 0.0F &&
            scenes[i].dialogueStreamId != 0) {
            passed &= check(
                std::abs(scenes[i].dialogueSeconds -
                         scenes[i].durationSeconds) < 3.0F,
                "dialogue/anim duration roughly match");
        }
    }

    const DialogueTable* tables = introDialogueTables(count);
    passed &= check(count == 24, "24 dialogue tables");
    bool nisTable = false;
    for (std::size_t i = 0; i < count; ++i) {
        if (std::strcmp(tables[i].locTable, "german_NIS") == 0) {
            nisTable = tables[i].uiEntryIndex == 2063 &&
                       tables[i].stringCount == 1858;
        }
    }
    passed &= check(nisTable, "german_NIS entry 2063, 1858 strings");

    const HudTexture* hud = hudTextures(count);
    passed &= check(count == 23 &&
                        std::strcmp(hud[0].name,
                                    "HUD_MINIMAP_OUTER_RING") == 0 &&
                        hud[0].uiEntryIndex == 526 && hud[0].width == 256,
                    "original minimap ring texture catalogued");
    const MinimapTransform t = minimapTransform();
    passed &= check(std::abs(t.pxPerMetreX - 0.66252F) < 0.0001F &&
                        t.chipPixels == 256,
                    "minimap transform constants");

    // NO-FAKE: playable intro gameplay must stay marked
    // Open/Placeholder, never Functional, until it really runs.
    const SubsystemStatus* statuses = subsystemStatuses(count);
    bool gameplayHonest = false;
    for (std::size_t i = 0; i < count; ++i) {
        if (std::strstr(statuses[i].subsystem, "playable intro") !=
            nullptr) {
            gameplayHonest =
                (statuses[i].status & StatusFunctional) == 0 &&
                (statuses[i].status & StatusPlaceholder) != 0 &&
                (statuses[i].status & StatusOpen) != 0;
        }
    }
    passed &= check(gameplayHonest,
                    "intro gameplay honestly not functional");

    if (!passed) return 1;
    std::cout << "CampaignIntroTests: all checks passed\n";
    return 0;
}
