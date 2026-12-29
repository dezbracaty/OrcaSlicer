#pragma once

#include <cstdint>

namespace libslicer {

struct SliceVertex
{
    float x{0.0f};
    float y{0.0f};
    float z{0.0f};
};

struct SliceTriangle
{
    std::uint32_t vertex_a{0};
    std::uint32_t vertex_b{0};
    std::uint32_t vertex_c{0};
};

} // namespace libslicer
