#include "sdie/EngineInfo.hpp"

namespace sdie {

std::string_view engineName() noexcept {
    return "Sleeping Dogs iPadOS Engine";
}

std::string_view engineVersion() noexcept {
    return "1.1.0";
}

std::string_view milestoneName() noexcept {
    return "Ground-fix bundle 1.1: original ground classification and cap order, not the finished game";
}

} // namespace sdie

extern "C" {

const char* sdie_engine_name() {
    return sdie::engineName().data();
}

const char* sdie_engine_version() {
    return sdie::engineVersion().data();
}

const char* sdie_milestone_name() {
    return sdie::milestoneName().data();
}

} // extern "C"
