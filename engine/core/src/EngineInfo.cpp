#include "sdie/EngineInfo.hpp"

namespace sdie {

std::string_view engineName() noexcept {
    return "Sleeping Dogs iPadOS Engine";
}

std::string_view engineVersion() noexcept {
    return "1.3.0";
}

std::string_view milestoneName() noexcept {
    return "Milestone 12: Real perm/temp pairs, real textures on real meshes";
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
