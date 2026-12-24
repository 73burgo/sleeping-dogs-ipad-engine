#pragma once

// SkookumRuntime: first decoded expression-level events from the
// demand-loaded Skookum binaries (24.12.2026, offline against
// the user's own Global.big, 2012 DE). This is NOT a full
// interpreter and does not claim one: it decodes only the
// invocation forms that were verified corpus-wide, and leaves
// every other expression untouched instead of guessing.
//
// Verified invocation grammar (all 711 binaries scanned):
//   node      = tag u8 + source-index u16 + payload
//   invocation= 0x0E src receiver kind sym scope argc args 0x00
//   receiver  = 0x00                       (implicit)
//             | 0x02 src sym 0x00          (identifier)
//             | 0x03 src sym 0x04 src 0x06 sym (identifier+type)
//             | 0x04 src 0x06 sym          (class symbol literal)
//   kind      = 1 (method) | 2 (coroutine), scope = 0xFFFFFFFF
//   literal   = 0x04 src kind payload; kind 0/2/5/6 = u32,
//               3 = float32, 4 = u32 length + ASCII bytes;
//               a bare 0x00 argument is nil.
//   list      = 0x05 src 0x00 count 0x00, then count literals.
//
// Decoded events (strict parse incl. trailer byte; counts are
// corpus totals over the 711 binaries, 606 of which contain at
// least one event):
//   ObjectiveStart  sym 0x0372964C, kind 1, implicit receiver,
//                   1 string arg          -- 861 occurrences
//   ObjectiveEnd    sym 0xE1ADA19E, same shape -- 741
//     The start/end labelling is inferred from pairing: in
//     file order, 632 adjacent same-name pairs are Start->End
//     and only 4 are End->Start (e.g. entry 183: Start
//     "C_PS_Start_2", SMS invocation, End same name, Wait 3.0).
//     The original routine names behind the symbol hashes are
//     still unknown (hash function OPEN), so the labels name
//     the observed semantics, not the original identifiers.
//   WaitSeconds     sym 0x2E8C31C8, kind 2, 1 float arg
//                   -- 2513, values 0..600 s, 64 distinct
//   WaitFrame       same sym, kind 2, 0 args -- 451
//   NisPlay         sym 0x0EE30527, kind 2, receiver identifier
//                   0x790723E1 + type 0x75C42DE0, args are a
//                   \Global\NIS\... path, an optional Settings
//                   string (or nil) and an optional literal
//                   -- 85 strict of 93 symbol occurrences
//   Spawn           sym 0x505DF2F9, kind 1, identifier receiver,
//                   args identifier, identifier, float, list
//                   of 4 strings -- 1326 strict of 2224 symbol
//                   occurrences; in 1258 of them list[1] is an
//                   SP_* spawn-set name, list[0] a character
//                   name. The other argument forms of this
//                   symbol are NOT decoded yet.
//   ConditionalGate tag 0x0A src 0x01 0x00 0x00 0x00 followed
//                   by a kind-1/2 identifier-receiver invocation
//                   with 0 args -- 1951; in 1848 cases a 0x09
//                   block follows the check invocation. Whether
//                   the gate is if- or when-semantics is OPEN;
//                   callers must not execute the following block
//                   unconditionally on the basis of this event.
//
// Event order is file order (class/routine layout), NOT proven
// play order across routines. Inside one routine the order is
// the serialized expression order. No event is synthesized:
// unmatched forms produce no event. See
// docs/SKOOKUM-RUNTIME.md for the full audit.
//
// Status: FOUND+EXTRACTED+CONVERTED+host-tested. NOT integrated
// into the app, NOT functional gameplay, NOT device-verified.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace sdie::skookum {

enum class RuntimeEventKind {
    ObjectiveStart,
    ObjectiveEnd,
    WaitSeconds,
    WaitFrame,
    NisPlay,
    Spawn,
    ConditionalGate,
};

struct RuntimeEvent {
    RuntimeEventKind kind = RuntimeEventKind::WaitFrame;
    std::size_t offset = 0;       // byte offset in the binary
    std::uint16_t sourceIndex = 0; // u16 in the invocation node
    std::uint32_t symbol = 0;     // invocation symbol hash
    // Objective name / NIS path / spawn list[0].
    std::string name;
    // NIS Settings name ("" if nil/absent) / spawn list[1]
    // (usually an SP_* spawn-set name).
    std::string secondary;
    std::string tertiary;   // spawn list[2]
    std::string quaternary; // spawn list[3]
    // Wait duration, or the float argument of a Spawn.
    float seconds = 0.0F;
    // ConditionalGate: symbol of the check invocation.
    std::uint32_t checkSymbol = 0;
};

// Strictly decode the verified events of one decompressed
// demand-loaded Skookum binary, in file order. Bounds-checked;
// never reads past dataSize. Unknown expressions are skipped
// byte-wise, so a form that does not match exactly (receiver,
// kind, scope, argument shapes, trailer) yields no event.
std::vector<RuntimeEvent> decodeRuntimeEvents(
    const std::uint8_t* data, std::size_t dataSize);

// Objective bookkeeping over decoded events. Real binaries
// contain End events without a preceding Start in the same
// binary (checkpoint/retry variants, EMPTY_OBJECTIVE_PDA) and
// repeated Starts, so those are counted as diagnostics instead
// of being treated as errors or silently completed.
struct ObjectiveTracker {
    std::vector<std::string> active; // in Start order
    std::size_t startedCount = 0;
    std::size_t endedCount = 0;
    std::size_t duplicateStartCount = 0;
    std::size_t unmatchedEndCount = 0;
};

enum class ObjectiveApply {
    Ignored,       // not an objective event
    Started,
    DuplicateStart,
    Ended,
    UnmatchedEnd,
};

ObjectiveApply applyObjectiveEvent(ObjectiveTracker& tracker,
                                   const RuntimeEvent& event);
bool objectiveActive(const ObjectiveTracker& tracker,
                     const std::string& name);

} // namespace sdie::skookum
