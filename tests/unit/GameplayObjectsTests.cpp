// Host tests for sdie::gameplay (GameplayObjects). The fixture
// is a synthetic chunk built from the format layout verified
// offline on the user's real Game.big entry 4180 (571 sets /
// 15,197 objects, see docs/FINAL-RESET-CAMPAIGN.md); no
// proprietary bytes are stored here.

#include "sdie/GameplayObjects.hpp"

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

void putU32(std::vector<std::uint8_t>& out, std::size_t off,
            std::uint32_t value) {
    std::memcpy(out.data() + off, &value, sizeof(value));
}
void putF32(std::vector<std::uint8_t>& out, std::size_t off,
            float value) {
    std::memcpy(out.data() + off, &value, sizeof(value));
}
void putText(std::vector<std::uint8_t>& out, std::size_t off,
             const char* text) {
    std::memcpy(out.data() + off, text, std::strlen(text) + 1);
}

// Two-object set: record 0 carries a transform + character
// string, record 1 is logic-only (no transform candidate).
std::vector<std::uint8_t> syntheticChunk() {
    constexpr std::size_t kTable = 240;
    constexpr std::size_t kRec0 = kTable + 8;
    constexpr std::size_t kRec0Size = 96;
    constexpr std::size_t kRec1 = kRec0 + kRec0Size;
    constexpr std::size_t kRec1Size = 64;
    std::vector<std::uint8_t> chunk(kRec1 + kRec1Size, 0);
    putU32(chunk, 0, sdie::gameplay::kGameplayChunkType);
    putU32(chunk, 28, 0x1234U); // resource id
    putText(chunk, 44, "TestMission");
    putU32(chunk, 88, 5);
    putU32(chunk, 92, 2); // object count
    putU32(chunk, 96, 144);
    putU32(chunk, 100, 44);
    const float bbox[6] = {0.0F, -100.0F, 0.0F,
                           200.0F, 100.0F, 50.0F};
    for (int i = 0; i < 6; ++i) {
        putF32(chunk, 120 + static_cast<std::size_t>(i) * 4,
               bbox[i]);
    }
    // Self-relative offset table.
    putU32(chunk, kTable,
           static_cast<std::uint32_t>(kRec0 - kTable));
    putU32(chunk, kTable + 4,
           static_cast<std::uint32_t>(kRec1 - (kTable + 4)));
    // Record 0: header, quat (0,0,0,1), pos, string.
    putU32(chunk, kRec0, 0x24U);
    putU32(chunk, kRec0 + 4, 0x50U);
    putU32(chunk, kRec0 + 8, 0x0B85142EU);
    putF32(chunk, kRec0 + 32, 0.0F);
    putF32(chunk, kRec0 + 36, 0.0F);
    putF32(chunk, kRec0 + 40, 0.0F);
    putF32(chunk, kRec0 + 44, 1.0F);
    putF32(chunk, kRec0 + 48, 100.0F);
    putF32(chunk, kRec0 + 52, -40.0F);
    putF32(chunk, kRec0 + 56, 16.0F);
    putText(chunk, kRec0 + 64, "Jackie");
    putText(chunk, kRec0 + 72, "thug_behaviour.act");
    // Record 1: logic only.
    putU32(chunk, kRec1, 0x24U);
    putU32(chunk, kRec1 + 4, 0x40U);
    putU32(chunk, kRec1 + 8, 0xDEADBEEFU);
    putText(chunk, kRec1 + 32, "LogicOnly");
    return chunk;
}
} // namespace

int main() {
    using namespace sdie::gameplay;
    bool passed = true;
    const std::vector<std::uint8_t> chunk = syntheticChunk();
    const GameplaySet set =
        parseGameplayChunk(chunk.data(), chunk.size());
    passed &= check(set.valid, "synthetic set parses");
    passed &= check(set.setName == "TestMission" &&
                        set.objects.size() == 2,
                    "set name + object count");
    passed &= check(set.transformCount() == 1,
                    "one transform candidate");
    if (set.objects.size() == 2) {
        const GameplayObject& jackie = set.objects[0];
        passed &= check(jackie.hasTransform &&
                            std::abs(jackie.pos[0] - 100.0F) <
                                0.01F &&
                            std::abs(jackie.pos[1] - (-40.0F)) <
                                0.01F &&
                            std::abs(jackie.quat[3] - 1.0F) < 0.01F,
                        "record transform pos/quat");
        passed &= check(!set.objects[1].hasTransform,
                        "logic object has no transform");
        passed &= check(findObjectByString(set, "Jackie") ==
                            &set.objects[0],
                        "identification by in-record string");
        passed &= check(findObjectByString(set, "Naz") == nullptr,
                        "unknown string finds nothing");
    }
    passed &= check(sdie_gameplay_object_count(chunk.data(),
                                               chunk.size()) == 2,
                    "C bridge object count");
    passed &= check(
        sdie_gameplay_transform_count(chunk.data(), chunk.size()) ==
            1,
        "C bridge transform count");

    // Malformed input is rejected, never guessed.
    passed &= check(!parseGameplayChunk(nullptr, 0).valid,
                    "null rejected");
    passed &= check(
        !parseGameplayChunk(chunk.data(), 100).valid,
        "truncated rejected");
    std::vector<std::uint8_t> wrongType = chunk;
    putU32(wrongType, 0, 0x12345678U);
    passed &= check(
        !parseGameplayChunk(wrongType.data(), wrongType.size())
             .valid,
        "wrong chunk type rejected");
    std::vector<std::uint8_t> badTable = chunk;
    putU32(badTable, 240, 4); // target not a 0x24 record
    passed &= check(
        !parseGameplayChunk(badTable.data(), badTable.size()).valid,
        "bad offset table rejected");

    if (!passed) return 1;
    std::cout << "GameplayObjectsTests: all checks passed\n";
    return 0;
}
