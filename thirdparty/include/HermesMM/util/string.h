#pragma once

#include <cstring>
#include <string>

#include "HermesMM/util/string_base.h"

namespace hermesmm::util {

inline hermesmm_string_view_t ToHermesMMStringView(const std::string& s) {
  return hermesmm_string_view_t{s.c_str(), s.size()};
}

inline hermesmm_string_view_t ToHermesMMStringView(std::string_view s) {
  return hermesmm_string_view_t{s.data(), s.size()};
}

inline hermesmm_string_view_t ToHermesMMStringView(const char* s) {
  return hermesmm_string_view_t{s, strlen(s)};
}

inline std::string_view ToStdStringView(hermesmm_string_view_t s) {
  return std::string_view(s.str, s.len);
}

inline std::string ToStdString(hermesmm_string_view_t s) {
  return std::string(s.str, s.len);
}

}  // namespace hermesmm::util
