#include "sw_renderer/programmable_pipeline/pipeline.h"

#include "sw_renderer/color.h"
#include "sw_renderer/programmable_pipeline/builtin_shaders.h"
#include "sw_renderer/programmable_pipeline/frame_buffer.h"
#include "sw_renderer/programmable_pipeline/pipeline_state.h"
#include "sw_renderer/programmable_pipeline/shader.h"
#include "sw_renderer/programmable_pipeline/vertex_layout.h"
#include "sw_renderer/programmable_pipeline/vertex_stream.h"
#include "sw_renderer/render_stats.h"
#include "sw_renderer/types.h"

#include "multiprecision/fixed_point.h"
#include "stl/span.h"
#include "stl/utility.h"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace rtw::sw_renderer
{
namespace
{

// This target is built via cc_test_with_fixed_point (see BUILD), whose config transition recompiles the
// whole dependency graph -- including the //sw_renderer library (pipeline.cpp) -- with
// RTW_USE_FIXED_POINT, so single_precision is FixedPoint16 and double_precision is FixedPoint32. It
// exercises the pipeline core (clip-space clip, perspective divide / viewport transform with the
// FixedPoint32-widened winding area, depth test and colour write) end-to-end in fixed-point mode and
// checks the rasterised colour and depth output.
static_assert(multiprecision::IS_FIXED_POINT_V<single_precision>,
              "This test must be built with RTW_USE_FIXED_POINT (built via cc_test_with_fixed_point; see BUILD)");

constexpr std::size_t WIDTH{8U};
constexpr std::size_t HEIGHT{8U};
constexpr std::uint32_t POSITION_LOCATION{0U};

struct Vertex
{
  std::array<float, 4> position;
};

static_assert(sizeof(Vertex) == 16U, "Vertex must be tightly packed for the byte-offset layout");

const Vector4F RED{single_precision{1}, single_precision{0}, single_precision{0}, single_precision{1}};
const Vector4F GREEN{single_precision{0}, single_precision{1}, single_precision{0}, single_precision{1}};
const Vector4F BLUE{single_precision{0}, single_precision{0}, single_precision{1}, single_precision{1}};
const Vector4F WHITE{single_precision{1}, single_precision{1}, single_precision{1}, single_precision{1}};

VertexLayout make_layout()
{
  return VertexLayout{{VertexAttribute{POSITION_LOCATION, 0U, ComponentType::FLOAT32, 4U}}, sizeof(Vertex)};
}

/// Non-owning raw stream over `vertices`; the caller keeps `vertices` alive.
RawVertexStream make_stream(const std::vector<Vertex>& vertices)
{
  return RawVertexStream{make_layout(), stl::as_bytes(stl::make_span(vertices))};
}

/// A counter-clockwise full-screen triangle: after clipping it covers every pixel in the 8x8 target.
std::vector<Vertex> full_screen_triangle()
{
  return {Vertex{{-1.0F, -1.0F, 0.0F, 1.0F}}, Vertex{{3.0F, -1.0F, 0.0F, 1.0F}}, Vertex{{-1.0F, 3.0F, 0.0F, 1.0F}}};
}

PipelineState make_state()
{
  PipelineState state;
  state.viewport = Viewport{0, 0, static_cast<std::int32_t>(WIDTH), static_cast<std::int32_t>(HEIGHT)};
  return state;
}

class ConstantColorProgram : public IShaderProgram
{
public:
  explicit ConstantColorProgram(const Vector4F& color) : color_{color} {}

  VertexShaderOutput vertex(const AttributeView& input, const VertexContext& /*context*/) const override
  {
    VertexShaderOutput out;
    out.position = input.attribute(POSITION_LOCATION);
    return out;
  }

  FragmentShaderOutput fragment(const DynamicVaryings& /*varyings*/, const FragmentContext& /*context*/) const override
  {
    FragmentShaderOutput out;
    out.color = color_;
    return out;
  }

private:
  Vector4F color_;
};

class InstanceIdColorProgram : public IShaderProgram
{
public:
  VertexShaderOutput vertex(const AttributeView& input, const VertexContext& context) const override
  {
    VertexShaderOutput out;
    out.position = input.attribute(POSITION_LOCATION);
    rtw::stl::at_unsafe(out.varyings, 0U) = Vector4F{static_cast<single_precision>(context.instance_id),
                                                     single_precision{0}, single_precision{0}, single_precision{0}};
    return out;
  }

  FragmentShaderOutput fragment(const DynamicVaryings& varyings, const FragmentContext& /*context*/) const override
  {
    const auto instance_id = static_cast<std::uint32_t>(rtw::stl::at_unsafe(varyings, 0U).x());
    FragmentShaderOutput out;
    switch (instance_id)
    {
    case 0U:
      out.color = RED;
      break;
    case 1U:
      out.color = GREEN;
      break;
    case 2U:
      out.color = BLUE;
      break;
    default:
      out.color = WHITE;
      break;
    }
    return out;
  }
};

TEST(PipelineFixedPoint, draw_arrays_fills_color_and_depth)
{
  const auto vertices = full_screen_triangle();
  const auto stream = make_stream(vertices);

  FrameBuffer framebuffer{WIDTH, HEIGHT};
  framebuffer.clear(Color{}, single_precision{1});

  const ConstantColorProgram program{RED};
  RenderStats stats;
  Pipeline pipeline;

  pipeline.draw_arrays(program, stream, make_state(), framebuffer, stats);

  // The ConstantColorProgram does no interpolation, so every covered pixel quantises exactly to red.
  EXPECT_EQ(framebuffer.color_buffer().pixel(4U, 4U), Color{0xFF'00'00'FFU});
  EXPECT_EQ(framebuffer.color_buffer().pixel(1U, 1U), Color{0xFF'00'00'FFU});
  EXPECT_EQ(framebuffer.color_buffer().pixel(6U, 6U), Color{0xFF'00'00'FFU});
  // Depth is barycentric-interpolated, so allow a small fixed-point slack around the expected 0.5.
  EXPECT_NEAR(static_cast<float>(framebuffer.depth_buffer().depth(4U, 4U)), 0.5F, 1.0e-3F);
  EXPECT_EQ(stats.triangles_submitted, 1U);
  EXPECT_GE(stats.triangles_rendered, 1U);
  EXPECT_EQ(stats.triangles_clipped, 0U);
}

TEST(PipelineFixedPoint, blending_mixes_translucent_source_over_destination)
{
  const auto vertices = full_screen_triangle();
  const auto stream = make_stream(vertices);

  FrameBuffer framebuffer{WIDTH, HEIGHT};
  framebuffer.clear(Color{GREEN}, single_precision{1}); // opaque green destination

  // Classic source-over alpha blend, with the FixedPoint16 multiplies running inside pipeline.cpp.
  auto state = make_state();
  state.blend.enabled = true;
  state.blend.src_rgb = BlendFactor::SRC_ALPHA;
  state.blend.dst_rgb = BlendFactor::ONE_MINUS_SRC_ALPHA;

  const ConstantColorProgram program{
      Vector4F{single_precision{1}, single_precision{0}, single_precision{0}, single_precision{0.5F}}};
  RenderStats stats;
  Pipeline pipeline;

  pipeline.draw_arrays(program, stream, state, framebuffer, stats);

  // rgb = red * 0.5 + green * 0.5 = (0.5, 0.5, 0); a = 0.5 * 1 + 1 * 0 = 0.5; each 0.5 -> 127.
  EXPECT_EQ(framebuffer.color_buffer().pixel(4U, 4U),
            (Color{std::uint8_t{127}, std::uint8_t{127}, std::uint8_t{0}, std::uint8_t{127}}));
}

TEST(PipelineFixedPoint, additive_blending_sums_source_and_destination)
{
  const auto vertices = full_screen_triangle();
  const auto stream = make_stream(vertices);

  FrameBuffer framebuffer{WIDTH, HEIGHT};
  framebuffer.clear(Color{GREEN}, single_precision{1}); // opaque green destination

  // Additive blend (src * 1 + dst * 1) for both RGB and alpha.
  auto state = make_state();
  state.blend.enabled = true;
  state.blend.src_rgb = BlendFactor::ONE;
  state.blend.dst_rgb = BlendFactor::ONE;
  state.blend.src_alpha = BlendFactor::ONE;
  state.blend.dst_alpha = BlendFactor::ONE;

  // Magenta added to green yields white; alpha 1 + 1 = 2 saturates (FixedPoint16 holds 2.0 exactly).
  const ConstantColorProgram program{
      Vector4F{single_precision{1}, single_precision{0}, single_precision{1}, single_precision{1}}};
  RenderStats stats;
  Pipeline pipeline;

  pipeline.draw_arrays(program, stream, state, framebuffer, stats);

  EXPECT_EQ(framebuffer.color_buffer().pixel(4U, 4U), Color{WHITE});
}

TEST(PipelineFixedPoint, templated_overload_matches_virtual_overload)
{
  const auto vertices = full_screen_triangle();
  const auto stream = make_stream(vertices);
  const auto state = make_state();
  const ConstantColorProgram program{RED};

  FrameBuffer templated_fb{WIDTH, HEIGHT};
  templated_fb.clear(Color{}, single_precision{1});
  RenderStats templated_stats;
  Pipeline templated_pipeline;
  templated_pipeline.draw_arrays(program, stream, state, templated_fb, templated_stats);

  FrameBuffer virtual_fb{WIDTH, HEIGHT};
  virtual_fb.clear(Color{}, single_precision{1});
  RenderStats virtual_stats;
  Pipeline virtual_pipeline;
  const IShaderProgram& virtual_program = program;
  virtual_pipeline.draw_arrays(virtual_program, stream, state, virtual_fb, virtual_stats);

  for (std::size_t y = 0U; y < HEIGHT; ++y)
  {
    for (std::size_t x = 0U; x < WIDTH; ++x)
    {
      EXPECT_EQ(templated_fb.color_buffer().pixel(x, y), virtual_fb.color_buffer().pixel(x, y));
      EXPECT_EQ(templated_fb.depth_buffer().depth(x, y), virtual_fb.depth_buffer().depth(x, y));
    }
  }
  EXPECT_EQ(templated_stats.triangles_rendered, virtual_stats.triangles_rendered);
}

TEST(PipelineFixedPoint, builtin_textured_fills_match_full_varying_interpolation)
{
  struct TexturedVertex
  {
    std::array<float, 4> position;
    std::array<float, 2> uv;
    std::array<float, 3> normal;
    std::array<float, 4> color;
  };
  const std::array<TexturedVertex, 3> vertices{
      {
          {{-0.5F, -0.5F, 0.0F, 0.5F}, {0.0F, 0.0F}, {0.0F, 0.0F, 1.0F}, {0.8F, 0.2F, 0.5F, 1.0F}},
          {{6.0F, -2.0F, 0.25F, 2.0F}, {2.0F, 0.0F}, {0.0F, 0.8F, 0.6F}, {0.3F, 1.0F, 0.5F, 0.7F}},
          {{-4.0F, 12.0F, 1.0F, 4.0F}, {0.0F, 2.0F}, {0.8F, 0.0F, 0.6F}, {0.2F, 0.5F, 1.0F, 0.5F}},
      },
  };
  const VertexLayout layout{
      {
          VertexAttribute{attribute_location::POSITION, offsetof(TexturedVertex, position), ComponentType::FLOAT32, 4U},
          VertexAttribute{attribute_location::UV, offsetof(TexturedVertex, uv), ComponentType::FLOAT32, 2U},
          VertexAttribute{attribute_location::NORMAL, offsetof(TexturedVertex, normal), ComponentType::FLOAT32, 3U},
          VertexAttribute{attribute_location::COLOR, offsetof(TexturedVertex, color), ComponentType::FLOAT32, 4U},
      },
      sizeof(TexturedVertex)};
  const RawVertexStream stream{layout, stl::as_bytes(stl::make_span(vertices))};
  std::array<std::uint32_t, 4> texels{0xFF'00'00'FFU, 0x00'FF'00'FFU, 0x00'00'FF'FFU, 0xFF'FF'FF'FFU};
  const Texture texture{texels.data(), 2U, 2U};
  const auto compare_draws = [&stream](const auto& program) {
    FrameBuffer textured{WIDTH, HEIGHT};
    FrameBuffer reference{WIDTH, HEIGHT};
    textured.clear(Color{}, single_precision{1});
    reference.clear(Color{}, single_precision{1});
    RenderStats stats;
    RenderStats reference_stats;
    Pipeline pipeline;
    pipeline.draw_arrays(program, stream, make_state(), textured, stats);
    pipeline.draw_arrays(static_cast<const IShaderProgram&>(program), stream, make_state(), reference, reference_stats);

    ASSERT_GT(stats.triangles_rendered, 0U);
    EXPECT_NE(reference.color_buffer().pixel(3U, 3U), Color{});
    for (std::size_t y = 0U; y < HEIGHT; ++y)
    {
      for (std::size_t x = 0U; x < WIDTH; ++x)
      {
        EXPECT_EQ(textured.color_buffer().pixel(x, y), reference.color_buffer().pixel(x, y));
        EXPECT_EQ(textured.depth_buffer().depth(x, y), reference.depth_buffer().depth(x, y));
      }
    }
  };

  const Sampler2D sampler{texture, WrapMode::REPEAT, FilterMode::LINEAR};
  TexturedShader textured;
  textured.set_sampler(sampler);
  compare_draws(textured);

  StandardShader standard;
  standard.set_sampler(sampler);
  standard.set_use_texture(true);
  compare_draws(standard);
  standard.set_use_lighting(true);
  compare_draws(standard);
  standard.set_use_vertex_color(true);
  compare_draws(standard);
}

TEST(PipelineFixedPoint, textured_base_reference_preserves_derived_shader_varyings)
{
  class UsesVaryingW : public TexturedShader
  {
  public:
    VertexShaderOutput vertex(const AttributeView& input, const VertexContext& /*context*/) const override
    {
      VertexShaderOutput out;
      out.position = input.attribute(POSITION_LOCATION);
      rtw::stl::at_unsafe(out.varyings, UV_VARYING) = Vector4F{0, 0, 0, 1};
      return out;
    }

    FragmentShaderOutput fragment(const DynamicVaryings& varyings, const FragmentContext& /*context*/) const override
    {
      FragmentShaderOutput out;
      out.color = rtw::stl::at_unsafe(varyings, UV_VARYING).w() > single_precision{0.5F} ? RED : BLUE;
      return out;
    }
  };

  const auto vertices = full_screen_triangle();
  const UsesVaryingW program;
  const TexturedShader& base = program;
  FrameBuffer framebuffer{WIDTH, HEIGHT};
  framebuffer.clear(Color{}, single_precision{1});
  RenderStats stats;
  Pipeline pipeline;
  pipeline.draw_arrays(base, make_stream(vertices), make_state(), framebuffer, stats);

  EXPECT_EQ(framebuffer.color_buffer().pixel(4U, 4U), Color{RED});
}

TEST(PipelineFixedPoint, draw_arrays_instanced_propagates_instance_id)
{
  const auto vertices = full_screen_triangle();
  const auto stream = make_stream(vertices);

  FrameBuffer framebuffer{WIDTH, HEIGHT};
  framebuffer.clear(Color{}, single_precision{1});

  auto state = make_state();
  state.depth_test_enabled = false;

  const InstanceIdColorProgram program;
  RenderStats stats;
  Pipeline pipeline;

  pipeline.draw_arrays_instanced(program, stream, 3U, state, framebuffer, stats);

  EXPECT_EQ(framebuffer.color_buffer().pixel(4U, 4U), Color{BLUE});
  EXPECT_EQ(stats.triangles_submitted, 3U);
  EXPECT_EQ(stats.triangles_rendered, 6U);
}

TEST(PipelineFixedPoint, draw_elements_instanced_propagates_instance_id)
{
  const auto vertices = full_screen_triangle();
  const auto stream = make_stream(vertices);
  const IndexBuffer indices{std::vector<std::uint32_t>{0U, 1U, 2U}};

  FrameBuffer framebuffer{WIDTH, HEIGHT};
  framebuffer.clear(Color{}, single_precision{1});

  auto state = make_state();
  state.depth_test_enabled = false;

  const InstanceIdColorProgram program;
  RenderStats stats;
  Pipeline pipeline;

  pipeline.draw_elements_instanced(program, stream, indices, 3U, state, framebuffer, stats);

  EXPECT_EQ(framebuffer.color_buffer().pixel(4U, 4U), Color{BLUE});
  EXPECT_EQ(stats.triangles_submitted, 3U);
  EXPECT_EQ(stats.triangles_rendered, 6U);
}

} // namespace
} // namespace rtw::sw_renderer
