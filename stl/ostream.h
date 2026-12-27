#pragma once

#include "stl/flags.h"
#include "stl/inplace_string.h"
#include "stl/string_view.h"

#include <cstdint>
#include <iostream>
#include <ostream>

namespace rtw::stl
{

template <typename T>
std::ostream& operator<<(std::ostream& os, const Flags<T>& flags) noexcept
{
  os << "Flags(";

  const auto bits_count = sizeof(T) * 8U;
  const auto bits = static_cast<std::uintmax_t>(static_cast<typename Flags<T>::underlying_type>(flags));
  for (std::size_t i = bits_count; i--;)
  {
    os << (((bits >> i) & 1U) != 0U ? '1' : '0');
  }

  os << ')';
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const StringView view) noexcept
{
  return os.write(view.data(), static_cast<std::streamsize>(view.size()));
}

template <typename DerivedT>
inline std::ostream& operator<<(std::ostream& os, const GenericStaticString<DerivedT>& string) noexcept
{
  return os.write(string.data(), static_cast<std::streamsize>(string.size()));
}

} // namespace rtw::stl
