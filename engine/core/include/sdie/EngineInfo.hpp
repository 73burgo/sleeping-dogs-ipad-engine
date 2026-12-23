#pragma once

#include <string_view>

namespace sdie {

[[nodiscard]] std::string_view engineName() noexcept;
[[nodiscard]] std::string_view engineVersion() noexcept;
[[nodiscard]] std::string_view milestoneName() noexcept;

} // namespace sdie

extern "C" {

const char* sdie_engine_name();
const char* sdie_engine_version();
const char* sdie_milestone_name();

} // extern "C"
