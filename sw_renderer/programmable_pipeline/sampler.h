#pragma once

#include "sw_renderer/color.h"
#include "sw_renderer/precision.h"
#include "sw_renderer/texture.h"
#include "sw_renderer/types.h"

#include "math/interpolation.h"

#include "multiprecision/fixed_point_math.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>

namespace rtw::sw_renderer
{

enum class WrapMode : std::uint8_t
{
  REPEAT,
  CLAMP_TO_EDGE,
  MIRRORED_REPEAT,
};

enum class FilterMode : std::uint8_t
{
  NEAREST = 0U,
  LINEAR = 1U,
};

class Sampler2D
{
public:
  constexpr Sampler2D() = default;
  constexpr explicit Sampler2D(const Texture& texture, const WrapMode wrap = WrapMode::REPEAT,
                               FilterMode filter = FilterMode::NEAREST) noexcept
      : texture_{&texture}, wrap_{wrap}, filter_{filter}
  {
  }

  constexpr void set_texture(const Texture& texture) noexcept { texture_ = &texture; }
  constexpr const Texture* get_texture() const noexcept { return texture_; }

  constexpr void set_wrap_mode(const WrapMode wrap) noexcept { wrap_ = wrap; }
  constexpr WrapMode get_wrap_mode() const noexcept { return wrap_; }

  constexpr void set_filter_mode(const FilterMode filter) noexcept { filter_ = filter; }
  constexpr FilterMode get_filter_mode() const noexcept { return filter_; }

  constexpr Vector4F sample(const Vector2F& uv) const
  {
    assert(texture_ != nullptr && "Sampler2D: texture must be set before sampling.");
    switch (filter_)
    {
    case FilterMode::NEAREST:
      return sample_nearest(*texture_, uv, wrap_);
    case FilterMode::LINEAR:
      return sample_linear(*texture_, uv, wrap_);
    }
    return sample_nearest(*texture_, uv, wrap_);
  }

  constexpr Vector4F sample(const single_precision u, const single_precision v) const { return sample(Vector2F{u, v}); }

private:
  constexpr static std::int64_t floor_to_int(const single_precision value) noexcept
  {
    using multiprecision::math::floor;
    using std::floor;
    return static_cast<std::int64_t>(floor(value));
  }

  constexpr static std::size_t wrap_coordinate(const std::int64_t coord, const std::size_t size,
                                               const WrapMode mode) noexcept
  {
    const auto signed_size = static_cast<std::int64_t>(size);
    switch (mode)
    {
    case WrapMode::REPEAT:
    {
      const auto remainder = coord % signed_size;
      return static_cast<std::size_t>(remainder < 0 ? remainder + signed_size : remainder);
    }
    case WrapMode::MIRRORED_REPEAT:
    {
      const auto period = 2 * signed_size;
      const auto remainder = coord % period;
      const auto mod = remainder < 0 ? remainder + period : remainder;
      return static_cast<std::size_t>((mod < signed_size) ? mod : (period - mod - 1));
    }
    case WrapMode::CLAMP_TO_EDGE:
      break;
    }

    return static_cast<std::size_t>(std::clamp(coord, std::int64_t{0}, static_cast<std::int64_t>(size - 1U)));
  }

  constexpr static Vector4F fetch(const Texture& texture, const std::int64_t x, const std::int64_t y,
                                  const WrapMode mode)
  {
    const auto wrapped_x = wrap_coordinate(x, texture.width(), mode);
    const auto wrapped_y = wrap_coordinate(y, texture.height(), mode);
    return static_cast<Vector4F>(texture.texel(wrapped_x, wrapped_y));
  }

  constexpr static Vector4F sample_nearest(const Texture& texture, const Vector2F& uv, const WrapMode mode)
  {
    const auto x = floor_to_int(uv.x() * static_cast<single_precision>(texture.width()));
    const auto y = floor_to_int(uv.y() * static_cast<single_precision>(texture.height()));
    return fetch(texture, x, y, mode);
  }

  constexpr static Vector4F sample_linear(const Texture& texture, const Vector2F& uv, const WrapMode mode)
  {
    const auto x = uv.x() * static_cast<single_precision>(texture.width()) - single_precision{0.5F};
    const auto y = uv.y() * static_cast<single_precision>(texture.height()) - single_precision{0.5F};

    const auto x0 = floor_to_int(x);
    const auto y0 = floor_to_int(y);
    const auto x1 = x0 + 1U;
    const auto y1 = y0 + 1U;

    const auto sx = x - static_cast<single_precision>(x0);
    const auto sy = y - static_cast<single_precision>(y0);

    const auto wrapped_x0 = wrap_coordinate(x0, texture.width(), mode);
    const auto wrapped_x1 = wrap_coordinate(x1, texture.width(), mode);
    const auto wrapped_y0 = wrap_coordinate(y0, texture.height(), mode);
    const auto wrapped_y1 = wrap_coordinate(y1, texture.height(), mode);

    const auto c00 = static_cast<Vector4F>(texture.texel(wrapped_x0, wrapped_y0));
    const auto c10 = static_cast<Vector4F>(texture.texel(wrapped_x1, wrapped_y0));
    const auto c01 = static_cast<Vector4F>(texture.texel(wrapped_x0, wrapped_y1));
    const auto c11 = static_cast<Vector4F>(texture.texel(wrapped_x1, wrapped_y1));

    const auto top = math::lerp(c00, c10, sx);
    const auto bottom = math::lerp(c01, c11, sx);
    return math::lerp(top, bottom, sy);
  }
  const Texture* texture_{nullptr};
  WrapMode wrap_{WrapMode::REPEAT};
  FilterMode filter_{FilterMode::NEAREST};
};

} // namespace rtw::sw_renderer
