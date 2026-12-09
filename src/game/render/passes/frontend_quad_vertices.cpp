#include "game/render/passes/frontend_quad_vertices.h"
#include "game/math/precision_arithmetic.h"
#include <cstring>

namespace nfs::render {
QuadSampleRange SurfaceSampleRange(unsigned extent) {
    return math::WithPrecision([&]<class Real>() {
        const int signedExtent = std::bit_cast<int>(extent);
        auto size = math::Calculation(signedExtent);
        if (signedExtent < 0) size = math::RoundCalculation<Real>(size + 0x1p32);
        const float offset = math::StoreCalculation32(math::RoundCalculation<Real>(-0.5 / size));
        return QuadSampleRange{-offset, math::StoreCalculation32(math::Calculation(1) - offset)};
    });
}

void SetTintedSurfaceQuad(FrontendQuadShape& shape, unsigned width, unsigned height, unsigned colour) {
    const auto u = SurfaceSampleRange(width), v = SurfaceSampleRange(height);
    const unsigned rgba = (colour & 0xff00ff00u) | ((colour & 255) << 16) | ((colour >> 16) & 255);
    for (unsigned i = 0; i < 4; ++i) {
        const bool right = i == 1 || i == 2, bottom = i >= 2;
        shape.position[i][0] = right ? 640 : 0;
        shape.position[i][1] = bottom ? 480 : 0;
        shape.position[i][2] = 0;
        shape.uv[0][i][0] = right ? u.last : u.first;
        shape.uv[0][i][1] = bottom ? v.last : v.first;
        shape.colour[i] = rgba;
    }
    shape.flags = 0;
}

void BuildFrontendQuad(const FrontendQuadShape& shape, float sx, float sy,
                       FrontendQuadVertex (&out)[4]) {
    math::WithPrecision([&]<class Real>() {
        for (unsigned i = 0; i < 4; ++i) {
            const auto* p = shape.position[i];
            const auto x = math::RoundCalculation<Real>(math::Calculation(p[0]) * sx);
            const auto y = math::RoundCalculation<Real>(math::Calculation(p[1]) * sy);
            out[i].x = math::StoreCalculation32(math::RoundCalculation<Real>(x - 1));
            out[i].y = math::StoreCalculation32(-math::RoundCalculation<Real>(y - 1));
            if (shape.flags & 2) std::memcpy(&out[i].depth, p + 2, sizeof(float));
            else out[i].depth = 1;
            const unsigned c = shape.colour[i];
            out[i].colour = (c & 0xff00ff00u) | ((c & 255) << 16) | ((c >> 16) & 255);
            for (unsigned layer = 0; layer < 2; ++layer)
                std::memcpy(out[i].uv[layer], shape.uv[layer][i], 2 * sizeof(float));
        }
    });
}

void AdjustFrontendTexels(FrontendQuadVertex (&vertices)[4], QuadTextureSize first,
                          const QuadTextureSize* second) {
    math::WithPrecision([&]<class Real>() {
        for (unsigned layer = 0; layer < (second ? 2u : 1u); ++layer) {
            const auto size = layer ? *second : first;
            const auto du = math::RoundCalculation<Real>(math::Calculation(0.5) / size.width);
            const auto dv = math::RoundCalculation<Real>(math::Calculation(0.5) / size.height);
            for (unsigned i = 0; i < 4; ++i) {
                auto* uv = vertices[i].uv[layer];
                uv[0] = math::StoreCalculation32(math::RoundCalculation<Real>(
                    i == 1 || i == 2 ? uv[0] - du : uv[0] + du));
                uv[1] = math::StoreCalculation32(math::RoundCalculation<Real>(
                    i >= 2 ? uv[1] - dv : uv[1] + dv));
            }
        }
    });
}
}
