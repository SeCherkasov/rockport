#pragma once

namespace nfs::world {

// Two flat arrays of signed section-number pairs, published at startup.
class SectionNumberTables {
public:
    static constexpr int kDefaultPairs = 134;
    static constexpr int kGameCubePairs = 129;

    static const short* Default() { return DefaultStorage(); }
    static const short* GameCube() { return GameCubeStorage(); }
    static void InitializeDefault();
    static void InitializeGameCube();

private:
    static short* DefaultStorage() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return default_;
#else
        return reinterpret_cast<short*>(0x009ab258u);
#endif
    }
    static short* GameCubeStorage() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return gameCube_;
#else
        return reinterpret_cast<short*>(0x009ab470u);
#endif
    }

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static short default_[2 * kDefaultPairs];
    static short gameCube_[2 * kGameCubePairs];
#endif
};
static_assert(sizeof(short) == 2);

}  // namespace nfs::world
