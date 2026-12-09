#pragma once

namespace nfs::attrib {
// Owns the frontend image and its separately retained attribute byte span.
class FrontendAttributes {
public:
    static void Load(bool temporaryAllocator);
    static void Unload();
};
}  // namespace nfs::attrib
