#pragma once

namespace nfs::world {
// Stateless refresh protocol over the existing loaded-record registry and
// frontend-car ring. This declares no registry or render-info object layout.
struct RenderInfoRefresh final {
    static void RefreshMatchingLoaded(int filter);
    static void RefreshMatchingFrontend(int key);
};
}  // namespace nfs::world
