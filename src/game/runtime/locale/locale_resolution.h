#pragma once
namespace nfs::runtime {
// Shared result used by the locale-name resolver; this operation owns no memory.
class LocaleResolution final {
public:
    static void UseUserDefault();
};
} // namespace nfs::runtime
