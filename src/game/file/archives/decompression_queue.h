#pragma once

namespace nfs::file {
class ResourceDecompressionQueue {
public:
    static void Drain();

    static int& ReadCursor() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return cursors_.read;
#else
        return *reinterpret_cast<int*>(0x00925904u);
#endif
    }

    static int& WriteCursor() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return cursors_.write;
#else
        return *reinterpret_cast<int*>(0x00925908u);
#endif
    }

private:
    struct Cursors {
        int read;
        int write;
    };
    static_assert(sizeof(Cursors) == 8 && alignof(Cursors) == 4);
    static Cursors cursors_;
};
}
