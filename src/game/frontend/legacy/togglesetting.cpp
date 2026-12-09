#include "core/hook.h"
#include "game/frontend/settings/video_settings_row.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Ten copies of one message handler: it flips a boolean in the settings object
// and then lets the object it belongs to redraw itself.
//
// The handler answers two attribute keys and ignores every other. Its first
// argument is never read; the second is the key, and the same key is handed on
// to the first of the two virtuals below.
//
// The field it flips lives in the object the pointer at 0x0091CA20 leads to,
// at the offset that tells the copies apart -- the same ten offsets the
// setters in pairhash.cpp write to, in the same object.
//
// `xor edx,edx; test edi,edi; sete dl` is written here as the comparison it
// is: the new value is one exactly when the old one was zero.
//
// The vtable is read twice, once before each call, because the original reads
// it twice: the first virtual is free to replace it.

namespace nfs::frontend {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

using NotifyFn = void NFS_THISCALL(void*, unsigned);
using RedrawFn = unsigned NFS_THISCALL(void*);

constexpr auto kSettings = NFS_DATA_LOCATION(bss_0091CA20);

constexpr unsigned kFirstKey = 0x9120409eu;
constexpr unsigned kSecondKey = 0xb5971bf1u;

}  // namespace

template <unsigned Offset>
unsigned NFS_THISCALL ToggleSetting(void* self, unsigned /*unused*/,
                                    unsigned key) {
    if (key == kFirstKey || key == kSecondKey) {
        void* const settings = *reinterpret_cast<void**>(
            *reinterpret_cast<void**>(NFS_LOCATION_ADDRESS(kSettings)));
        At<unsigned>(settings, Offset) =
            At<unsigned>(settings, Offset) == 0 ? 1u : 0u;
    }

    void* const* const notify = *reinterpret_cast<void* const* const*>(self);
    At<unsigned char>(self, 0x2a) = 1;
    reinterpret_cast<NotifyFn*>(notify[0x38 / 4])(self, key);

    void* const* const redraw = *reinterpret_cast<void* const* const*>(self);
    const unsigned reply = reinterpret_cast<RedrawFn*>(redraw[0xc / 4])(self);
    if (key == kFirstKey || key == kSecondKey) {
        VideoSettingsRow::RedrawLevelOfDetailIfPresent();
    }
    return reply;
}

// Retain the legacy vtable target and ret 8 ABI without a second VSync state.
unsigned NFS_THISCALL RetiredVSyncAction_50fcf0(void*, unsigned, unsigned) {
    return 0;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0050faf0, nfs::frontend::ToggleSetting<0x0c>);
NFS_DIAGNOSTIC_CODE(0x0050faf0, nfs::frontend::ToggleSetting<0x0c>);
NFS_BIND_CODE(0x0050fbb0, nfs::frontend::ToggleSetting<0x48>);
NFS_DIAGNOSTIC_CODE(0x0050fbb0, nfs::frontend::ToggleSetting<0x48>);
NFS_BIND_CODE(0x0050fca0, nfs::frontend::ToggleSetting<0x4c>);
NFS_DIAGNOSTIC_CODE(0x0050fca0, nfs::frontend::ToggleSetting<0x4c>);
NFS_BIND_CODE(0x0050fcf0, nfs::frontend::RetiredVSyncAction_50fcf0);
NFS_DIAGNOSTIC_CODE(0x0050fcf0, nfs::frontend::RetiredVSyncAction_50fcf0);
NFS_BIND_CODE(0x0050fe70, nfs::frontend::ToggleSetting<0x60>);
NFS_DIAGNOSTIC_CODE(0x0050fe70, nfs::frontend::ToggleSetting<0x60>);
NFS_BIND_CODE(0x0050ff10, nfs::frontend::ToggleSetting<0x78>);
NFS_DIAGNOSTIC_CODE(0x0050ff10, nfs::frontend::ToggleSetting<0x78>);
