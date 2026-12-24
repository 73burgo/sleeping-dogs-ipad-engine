// SkookumRuntime implementation. Grammar and corpus counts:
// see SkookumRuntime.hpp / docs/SKOOKUM-RUNTIME.md. The scanner
// is deliberately strict: an event is emitted only when the
// receiver form, kind, symbol, scope, argument shapes and the
// trailing 0x00 byte all match the verified pattern. Anything
// else is skipped, never guessed.

#include "sdie/SkookumRuntime.hpp"

#include <cmath>
#include <cstring>

namespace sdie::skookum {
namespace {

constexpr std::uint32_t kSymObjectiveStart = 0x0372964CU;
constexpr std::uint32_t kSymObjectiveEnd = 0xE1ADA19EU;
constexpr std::uint32_t kSymWait = 0x2E8C31C8U;
constexpr std::uint32_t kSymNisPlay = 0x0EE30527U;
constexpr std::uint32_t kSymSpawn = 0x505DF2F9U;
constexpr std::uint32_t kNisReceiver = 0x790723E1U;
constexpr std::uint32_t kNisReceiverType = 0x75C42DE0U;
constexpr std::uint32_t kScopeNone = 0xFFFFFFFFU;

std::uint16_t readU16(const std::uint8_t* data, std::size_t off) {
    return static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(data[off]) |
        static_cast<std::uint16_t>(
            static_cast<std::uint16_t>(data[off + 1]) << 8U));
}

std::uint32_t readU32(const std::uint8_t* data, std::size_t off) {
    return static_cast<std::uint32_t>(data[off]) |
           (static_cast<std::uint32_t>(data[off + 1]) << 8U) |
           (static_cast<std::uint32_t>(data[off + 2]) << 16U) |
           (static_cast<std::uint32_t>(data[off + 3]) << 24U);
}

float readF32(const std::uint8_t* data, std::size_t off) {
    const std::uint32_t bits = readU32(data, off);
    float value = 0.0F;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

bool printableAscii(const std::uint8_t* data, std::size_t size) {
    for (std::size_t i = 0; i < size; ++i) {
        if (data[i] < 0x20U || data[i] > 0x7EU) {
            return false;
        }
    }
    return true;
}

// String literal node 0x04 src 0x04 <u32 len> <bytes>.
// Empty strings are valid arguments (NIS benchmark entries);
// callers that need a name check for emptiness themselves.
bool parseStringLiteral(const std::uint8_t* data,
                        std::size_t size, std::size_t pos,
                        std::string& out, std::size_t& end) {
    if (pos + 8 > size || data[pos] != 0x04U ||
        data[pos + 3] != 0x04U) {
        return false;
    }
    const std::uint32_t length = readU32(data, pos + 4);
    if (length > 120U || pos + 8 + length > size ||
        !printableAscii(data + pos + 8, length)) {
        return false;
    }
    out.assign(reinterpret_cast<const char*>(data + pos + 8),
               length);
    end = pos + 8 + length;
    return true;
}

enum class SimpleKind { Nil, Identifier, Float, String, Other };

struct SimpleArg {
    SimpleKind kind = SimpleKind::Other;
    float number = 0.0F;
    std::string text;
    std::size_t end = 0;
};

// One simple argument expression: nil (bare 0x00), identifier
// (0x02/0x03), or a literal (0x04 with kind 0/2/3/4/5/6).
bool parseSimpleArg(const std::uint8_t* data, std::size_t size,
                    std::size_t pos, SimpleArg& out) {
    if (pos + 1 > size) {
        return false;
    }
    const std::uint8_t tag = data[pos];
    if (tag == 0x00U) {
        out.kind = SimpleKind::Nil;
        out.end = pos + 1;
        return true;
    }
    if (tag == 0x02U && pos + 8 <= size && data[pos + 7] == 0U) {
        out.kind = SimpleKind::Identifier;
        out.end = pos + 8;
        return true;
    }
    if (tag == 0x03U && pos + 7 <= size) {
        out.kind = SimpleKind::Identifier;
        out.end = pos + 7;
        return true;
    }
    if (tag == 0x04U && pos + 4 <= size) {
        const std::uint8_t kind = data[pos + 3];
        if (kind == 0x04U) {
            std::size_t end = 0;
            if (!parseStringLiteral(data, size, pos, out.text,
                                    end)) {
                return false;
            }
            out.kind = SimpleKind::String;
            out.end = end;
            return true;
        }
        if ((kind == 0U || kind == 2U || kind == 3U ||
             kind == 5U || kind == 6U) &&
            pos + 8 <= size) {
            out.kind = kind == 3U ? SimpleKind::Float
                                  : SimpleKind::Other;
            out.number = readF32(data, pos + 4);
            out.end = pos + 8;
            return true;
        }
    }
    return false;
}

enum class Receiver { Implicit, Identifier, IdentifierType, Class };

bool trailerOk(const std::uint8_t* data, std::size_t size,
               std::size_t pos) {
    return pos < size && data[pos] == 0U;
}

} // namespace

std::vector<RuntimeEvent> decodeRuntimeEvents(
    const std::uint8_t* data, std::size_t dataSize) {
    std::vector<RuntimeEvent> events;
    if (data == nullptr) {
        return events;
    }
    std::size_t i = 0;
    while (i < dataSize) {
        // ConditionalGate: 0x0A src 0x01 0 0 0, then a check
        // invocation with identifier receiver and 0 arguments.
        if (data[i] == 0x0AU && i + 29 <= dataSize &&
            data[i + 3] == 0x01U && data[i + 4] == 0U &&
            data[i + 5] == 0U && data[i + 6] == 0U) {
            const std::size_t q = i + 7;
            if (data[q] == 0x0EU && data[q + 3] == 0x02U &&
                data[q + 10] == 0U &&
                (data[q + 11] == 1U || data[q + 11] == 2U) &&
                readU32(data, q + 16) == kScopeNone &&
                data[q + 20] == 0U && data[q + 21] == 0U) {
                RuntimeEvent event;
                event.kind = RuntimeEventKind::ConditionalGate;
                event.offset = i;
                event.sourceIndex = readU16(data, i + 1);
                event.symbol = readU32(data, q + 12);
                event.checkSymbol = event.symbol;
                events.push_back(event);
                i = q + 22;
                continue;
            }
        }
        if (data[i] != 0x0EU || i + 4 > dataSize) {
            ++i;
            continue;
        }
        const std::uint16_t sourceIndex = readU16(data, i + 1);
        std::size_t pos = i + 3;
        Receiver receiver = Receiver::Implicit;
        std::uint32_t receiverSymbol = 0;
        std::uint32_t receiverType = 0;
        bool receiverOk = true;
        if (data[pos] == 0U) {
            receiver = Receiver::Implicit;
            pos += 1;
        } else if (data[pos] == 0x02U && pos + 8 <= dataSize &&
                   data[pos + 7] == 0U) {
            receiver = Receiver::Identifier;
            receiverSymbol = readU32(data, pos + 3);
            pos += 8;
        } else if (data[pos] == 0x03U && pos + 15 <= dataSize &&
                   data[pos + 7] == 0x04U &&
                   data[pos + 10] == 0x06U) {
            receiver = Receiver::IdentifierType;
            receiverSymbol = readU32(data, pos + 3);
            receiverType = readU32(data, pos + 11);
            pos += 15;
        } else if (data[pos] == 0x04U && pos + 8 <= dataSize &&
                   data[pos + 3] == 0x06U) {
            receiver = Receiver::Class;
            receiverSymbol = readU32(data, pos + 4);
            pos += 8;
        } else {
            receiverOk = false;
        }
        if (!receiverOk || pos + 10 > dataSize) {
            ++i;
            continue;
        }
        const std::uint8_t kind = data[pos];
        const std::uint32_t symbol = readU32(data, pos + 1);
        const std::uint32_t scope = readU32(data, pos + 5);
        const std::uint8_t argc = data[pos + 9];
        pos += 10;
        if ((kind != 1U && kind != 2U) || scope != kScopeNone ||
            argc > 8U) {
            ++i;
            continue;
        }

        RuntimeEvent event;
        event.offset = i;
        event.sourceIndex = sourceIndex;
        event.symbol = symbol;
        std::size_t end = 0;
        bool matched = false;

        if ((symbol == kSymObjectiveStart ||
             symbol == kSymObjectiveEnd) &&
            receiver == Receiver::Implicit && kind == 1U &&
            argc == 1U) {
            std::string name;
            std::size_t argEnd = 0;
            if (parseStringLiteral(data, dataSize, pos, name,
                                   argEnd) &&
                !name.empty() &&
                trailerOk(data, dataSize, argEnd)) {
                event.kind = symbol == kSymObjectiveStart
                                 ? RuntimeEventKind::ObjectiveStart
                                 : RuntimeEventKind::ObjectiveEnd;
                event.name = name;
                end = argEnd + 1;
                matched = true;
            }
        } else if (symbol == kSymWait &&
                   receiver == Receiver::Implicit && kind == 2U) {
            if (argc == 0U && trailerOk(data, dataSize, pos)) {
                event.kind = RuntimeEventKind::WaitFrame;
                end = pos + 1;
                matched = true;
            } else if (argc == 1U && pos + 9 <= dataSize &&
                       data[pos] == 0x04U &&
                       data[pos + 3] == 0x03U &&
                       data[pos + 8] == 0U) {
                const float seconds = readF32(data, pos + 4);
                if (std::isfinite(seconds) && seconds >= 0.0F &&
                    seconds <= 3600.0F) {
                    event.kind = RuntimeEventKind::WaitSeconds;
                    event.seconds = seconds;
                    end = pos + 9;
                    matched = true;
                }
            }
        } else if (symbol == kSymNisPlay &&
                   receiver == Receiver::IdentifierType &&
                   receiverSymbol == kNisReceiver &&
                   receiverType == kNisReceiverType &&
                   kind == 2U && argc >= 1U && argc <= 3U) {
            std::string path;
            std::size_t argEnd = 0;
            if (parseStringLiteral(data, dataSize, pos, path,
                                   argEnd) &&
                path.rfind("\\Global\\NIS\\", 0) == 0) {
                std::size_t cursor = argEnd;
                std::string settings;
                bool ok = true;
                for (std::uint8_t a = 1; a < argc; ++a) {
                    SimpleArg arg;
                    if (!parseSimpleArg(data, dataSize, cursor,
                                        arg)) {
                        ok = false;
                        break;
                    }
                    if (a == 1U && arg.kind == SimpleKind::String) {
                        settings = arg.text;
                    }
                    cursor = arg.end;
                }
                if (ok && trailerOk(data, dataSize, cursor)) {
                    event.kind = RuntimeEventKind::NisPlay;
                    event.name = path;
                    event.secondary = settings;
                    end = cursor + 1;
                    matched = true;
                }
            }
        } else if (symbol == kSymSpawn &&
                   receiver == Receiver::Identifier &&
                   kind == 1U && argc == 4U) {
            SimpleArg arg1;
            SimpleArg arg2;
            SimpleArg arg3;
            if (parseSimpleArg(data, dataSize, pos, arg1) &&
                parseSimpleArg(data, dataSize, arg1.end, arg2) &&
                parseSimpleArg(data, dataSize, arg2.end, arg3) &&
                arg1.kind == SimpleKind::Identifier &&
                arg2.kind == SimpleKind::Identifier &&
                arg3.kind == SimpleKind::Float &&
                arg3.end + 6 <= dataSize &&
                data[arg3.end] == 0x05U &&
                data[arg3.end + 3] == 0U &&
                data[arg3.end + 4] == 4U &&
                data[arg3.end + 5] == 0U) {
                std::size_t cursor = arg3.end + 6;
                std::string items[4];
                bool ok = true;
                for (std::string& item : items) {
                    std::size_t itemEnd = 0;
                    if (!parseStringLiteral(data, dataSize, cursor,
                                            item, itemEnd)) {
                        ok = false;
                        break;
                    }
                    cursor = itemEnd;
                }
                if (ok && trailerOk(data, dataSize, cursor)) {
                    event.kind = RuntimeEventKind::Spawn;
                    event.name = items[0];
                    event.secondary = items[1];
                    event.tertiary = items[2];
                    event.quaternary = items[3];
                    event.seconds = arg3.number;
                    end = cursor + 1;
                    matched = true;
                }
            }
        }

        if (matched) {
            events.push_back(event);
            i = end;
        } else {
            ++i;
        }
    }
    return events;
}

bool objectiveActive(const ObjectiveTracker& tracker,
                     const std::string& name) {
    for (const std::string& active : tracker.active) {
        if (active == name) {
            return true;
        }
    }
    return false;
}

ObjectiveApply applyObjectiveEvent(ObjectiveTracker& tracker,
                                   const RuntimeEvent& event) {
    if (event.kind == RuntimeEventKind::ObjectiveStart) {
        ++tracker.startedCount;
        if (objectiveActive(tracker, event.name)) {
            ++tracker.duplicateStartCount;
            return ObjectiveApply::DuplicateStart;
        }
        tracker.active.push_back(event.name);
        return ObjectiveApply::Started;
    }
    if (event.kind == RuntimeEventKind::ObjectiveEnd) {
        ++tracker.endedCount;
        for (std::size_t i = 0; i < tracker.active.size(); ++i) {
            if (tracker.active[i] == event.name) {
                tracker.active.erase(
                    tracker.active.begin() +
                    static_cast<std::ptrdiff_t>(i));
                return ObjectiveApply::Ended;
            }
        }
        ++tracker.unmatchedEndCount;
        return ObjectiveApply::UnmatchedEnd;
    }
    return ObjectiveApply::Ignored;
}

} // namespace sdie::skookum
