#pragma once

namespace nfs::math { struct QuickSpline; }

namespace nfs::world {

struct QuickSplineRegistry final {
    static void Register(math::QuickSpline* spline);
};

}  // namespace nfs::world
