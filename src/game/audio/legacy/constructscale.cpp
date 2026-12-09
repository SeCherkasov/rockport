#include "core/hook.h"
#include "core/original.h"
#include "game/audio/music/music_playback.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep26 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

unsigned char* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// -------------------------------------------------------------------------
// The audio-object base, inlined into all twenty-two constructors below.
//
// The two globals are cleared by every one of them, which is what says this
// is a base constructor and not a coincidence: an object's own constructor
// has no business zeroing a pair of file-static words, but a base that keeps
// a scratch pair does it every time it is built.
void ClearAudioBase(void* self) {
    At<unsigned short>(self, 0x1c) = 0u;
    At<unsigned>(self, 0x18) = 0u;
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned>(self, 0x0c) = 0u;
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned>(self, 0x04) = 0u;
    At<unsigned char>(self, 0x08) = 0u;
    Global<unsigned>(NFS_AT(bss_009142D8)) = 0u;
    Global<unsigned>(NFS_AT(bss_009142DC)) = 0u;
}

}  // namespace






// 0x004F6C30, vtable 0x00899988. "SFXObj_Pathfinder", 280 bytes.
void* NFS_THISCALL Construct_4f6c30(void* self) {
    ClearAudioBase(self);
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned>(self, 0x00) = NFS_AT(rdata_00899664, 0x324);
    At<unsigned>(self, 0x110) = 0u;
    At<unsigned>(self, 0x44) = 0u;
    At<unsigned>(self, 0x114) = 0x40u;
    return self;
}


// 0x004F0330. Scale two of the object's numbers by a fraction of 0x8000 read
// out of the source at +0x10, but only when the object is enabled, the target
// is enabled, and the mode at 0x00911FA8+0x70 is neither one nor eight.
//
// No source means a factor of zero, not a factor of one: the branch that
// skips the read leaves eax cleared, and both numbers become zero. The shift
// is arithmetic, so a negative number scales the way it should.
void NFS_THISCALL Scale_4f0330(void* self, unsigned) {
    auto* const obj = static_cast<::nfs::audio::MusicPlayback*>(self);
    if (At<unsigned char>(self, 0x08) == 0u) {
        return;
    }
    if (At<unsigned char>(obj->soundController, 0x97) == 0u) {
        return;
    }
    const int mode = At<int>(NFS_OBJ(bss_00911FA8, .field_00), 0x70);
    if (mode == 1 || mode == 8) {
        return;
    }

    void* const source = At<void*>(self, 0x10);
    const int factor =
        source != nullptr ? static_cast<int>(At<unsigned>(source, 0x00) & 0x7fffu)
                          : 0;

    void* const target = obj->soundController;
    At<int>(target, 0xcc) = (At<int>(target, 0xcc) * factor) >> 15;

    void* const again = obj->soundController;
    At<int>(again, 0xc4) = (At<int>(again, 0xc4) * factor) >> 15;
}

}  // namespace nfs::sweep26

NFS_BIND_CODE(0x004f6c30, nfs::sweep26::Construct_4f6c30);
NFS_DIAGNOSTIC_CODE(0x004f6c30, nfs::sweep26::Construct_4f6c30);

NFS_BIND_CODE(0x004f0330, nfs::sweep26::Scale_4f0330);
NFS_DIAGNOSTIC_CODE(0x004f0330, nfs::sweep26::Scale_4f0330);
