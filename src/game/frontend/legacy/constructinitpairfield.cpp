#include "game/world/streaming/track_streamer_readiness.h"
#include "game/world/roads/trackstreamer.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/world/streaming/track_streamer_loading.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/file/archives/stream_pack_lifetime.h"
#include "game/file/archives/streamed_texture_bindings.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/frontend/legacy/frontend_thread_worker.h"
#include "game/frontend/legacy/tcubic2d.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::sweep14 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::sweep14

namespace nfs::sweep07 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0050DC80. A plain field initialiser: one dword argument stored at two
// offsets (+0x24 and +0x50), a 16-bit argument stored at two other pairs of
// offsets (+0x28/+0x2a and +0x54/+0x56, each paired with a zero word), and
// everything else zeroed. `ret 0x8` -- two stack arguments; the first is
// read as a 16-bit value even though it occupies a full stack slot.
void NFS_THISCALL InitPairField(void* self, unsigned short tag, unsigned value) {
    auto* const cubic = static_cast<::nfs::frontend::tCubic2D*>(self);
    cubic->field_0 = 0;
    cubic->field_4 = 0;
    cubic->field_8 = 0;
    cubic->field_c = 0;
    cubic->field_10 = 0;
    cubic->field_14 = 0;
    cubic->field_18 = 0;
    cubic->field_1c = 0;
    cubic->field_20 = 0;
    cubic->field_24 = value;
    cubic->field_28 = 0;
    cubic->field_2a = tag;
    cubic->field_2c = 0;
    cubic->field_30 = 0;
    cubic->field_34 = 0;
    cubic->field_38 = 0;
    cubic->field_3c = 0;
    cubic->field_40 = 0;
    cubic->field_44 = 0;
    cubic->field_48 = 0;
    cubic->field_4c = 0;
    cubic->field_50 = value;
    cubic->field_54 = 0;
    cubic->field_56 = tag;
}

}  // namespace nfs::sweep07

namespace nfs::str {

char* CopyN(char* dst, const char* src, unsigned count);

}  // namespace nfs::str

namespace nfs::sweep07 {

// 0x0050E850. A ten-argument setter: three names (args 1/2/3, each falling
// back to the shared default string at 0x00890978 when null) copied via
// nfs::str::CopyN into +0x00 (16), +0x14 (16) and +0x28 (0x32) respectively;
// three plain dwords (args 4/5/6) into +0x5c/+0x60/+0x64; three flag bytes
// (args 7/8/9) into +0x68/+0x69/+0x6a; a fourth name (arg 10, same default
// rule) copied into +0x6b (0x32); and four bytes -- +0x10, +0x24, +0x5a,
// +0x9d -- each zeroed right after the copy call for the name ahead of it.
void* NFS_THISCALL InitFourNames(void* self, const char* name1,
                                 const char* name2, const char* name3,
                                 unsigned val4, unsigned val5, unsigned val6,
                                 unsigned char flag7, unsigned char flag8,
                                 unsigned char flag9, const char* name10) {
    At<unsigned>(self, 0x5c) = val4;
    At<unsigned char>(self, 0x68) = flag7;
    At<unsigned>(self, 0x60) = val5;
    At<unsigned>(self, 0x64) = val6;
    At<unsigned char>(self, 0x69) = flag8;
    At<unsigned char>(self, 0x6a) = flag9;

    const char* const src1 =
        (name1 != nullptr) ? name1
                           : reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    nfs::str::CopyN(static_cast<char*>(self) + 0x00, src1, 0x10u);
    At<unsigned char>(self, 0x10) = 0;

    const char* const src2 =
        (name2 != nullptr) ? name2
                           : reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    nfs::str::CopyN(static_cast<char*>(self) + 0x14, src2, 0x10u);
    At<unsigned char>(self, 0x24) = 0;

    const char* const src3 =
        (name3 != nullptr) ? name3
                           : reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    nfs::str::CopyN(static_cast<char*>(self) + 0x28, src3, 0x32u);
    At<unsigned char>(self, 0x5a) = 0;

    const char* const src10 =
        (name10 != nullptr) ? name10
                            : reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    nfs::str::CopyN(static_cast<char*>(self) + 0x6b, src10, 0x32u);
    At<unsigned char>(self, 0x9d) = 0;

    return self;
}

}  // namespace nfs::sweep07

namespace nfs::frontend {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x100 bytes cleared, then a handle set to -1 and three words and three bytes
// after it cleared. The original clears the first 0x100 in five pieces of
// different shapes — two rep stos, sixteen explicit stores, two more rep stos —
// which is the STL's fill breaking up around fields it was inlined between.
unsigned NFS_THISCALL ClearWithHandle(void* self) {
    for (unsigned offset = 0x00; offset < 0x100; offset += 4) {
        At<unsigned>(self, offset) = 0;
    }
    At<unsigned>(self, 0x100) = 0xffffffffu;
    At<unsigned>(self, 0x104) = 0;
    At<unsigned>(self, 0x108) = 0;
    At<unsigned>(self, 0x10c) = 0;
    At<unsigned char>(self, 0x110) = 0;
    At<unsigned char>(self, 0x112) = 0;
    At<unsigned char>(self, 0x111) = 0;
    return 0;
}
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00730390 / 0x00731160 -- TrackStreamer::WaitForCurrentLoadingToComplete
// and RefreshLoading, thiscall, bare `ret`.

// 0x00510A40, 126 bytes. Destructor body of a streamed texture holder
// (vtable 0x0089B144): when +0x7 is set the track streamer (0x009AA9D0)
// finishes its current loading unless +0x5 is set, the byte 0x009AAC81 is
// cleared and loading is refreshed; then the pack 0x0089B128 is waited
// for, the texture +0x14 and all the pack's textures unloaded, the pack
// itself unloaded when +0x4 is set, and 0x0091CA30 cleared. Thiscall,
// bare `ret`.
void NFS_THISCALL Destroy_510a40(void* self) {
    auto* const obj = static_cast<UITrackMapStreamer*>(self);
    At<unsigned>(self, 0x0u) = NFS_AT(rdata_0089B128, 0x1c);
    void* const streamer = &::nfs::world::TrackStreamer::Current();
    const char* const pack = reinterpret_cast<const char*>(NFS_AT(rdata_0089B128));
    if (obj->field_7 != 0) {
        if (obj->field_5 == 0) {
            ::nfs::world::WaitForTrackLoading(static_cast<::nfs::world::TrackStreamer*>(streamer));
        }
        Global<unsigned char>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_2b1)) = 0;
        ::nfs::world::RefreshTrackLoading(streamer);
    }
    ::nfs::file::StreamedTextureBindings::WaitForPack(pack);
    unsigned texture = obj->field_14;
    ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(&texture, 1);
    ::nfs::file::StreamPackEntryResidency::ReleaseTexturePackEntries(pack);
    if (obj->field_4 != 0) {
        ::nfs::file::StreamPackLifetime::ReleaseTexture(pack);
    }
    Global<unsigned>(NFS_AT(bss_0091CA30)) = 0;
}

}  // namespace nfs::frontend

namespace nfs::sweep14 {

// 0x00526460. Vtable, three flag/limit dwords, three zeroed dwords at
// +0x14/+0x18/+0x1c via a shared pointer (matching the original's `lea
// esi,[eax+0x14]`), then two more fields cleared. +0x8 is never written --
// neither is it in the original.
void NFS_THISCALL Construct_526460(void* self) {
    auto* const obj = static_cast<::nfs::frontend::FrontendThreadWorker*>(self);
    obj->field_0 = NFS_AT(rdata_0089CCE0);  // vtable
    obj->field_4 = 1;
    obj->bufferBytes = 0x1000;
    At<unsigned>(self, 0x10) = 0;
    obj->field_14 = 0;
    obj->field_18 = 0;
    obj->field_1c = 0;
    obj->field_20 = 0;
    obj->field_24 = 0;
}
// 0x0052C4D0. List-sentinel-at-+0xc, byte flag, vtable, two more fields
// cleared -- order kept exactly as the original (vtable after the flag
// here, unlike Construct_52c340 above).
void NFS_THISCALL Construct_52c4d0(void* self) {
    void** const node = &At<void*>(self, 0x0c);
    node[0] = node;
    node[1] = node;
    At<unsigned char>(self, 0x14) = 1;
    At<unsigned>(self, 0x00) = NFS_AT(rdata_0089D344, 0x10);  // vtable
    At<unsigned>(self, 0x18) = 0;
    At<unsigned char>(self, 0x1c) = 0;
}

}  // namespace nfs::sweep14

NFS_BIND_CODE(0x0050dc80, nfs::sweep07::InitPairField);
NFS_DIAGNOSTIC_CODE(0x0050dc80, nfs::sweep07::InitPairField);
NFS_BIND_CODE(0x0050e850, nfs::sweep07::InitFourNames);
NFS_DIAGNOSTIC_CODE(0x0050e850, nfs::sweep07::InitFourNames);
NFS_BIND_CODE(0x0050ee30, nfs::frontend::ClearWithHandle);
NFS_DIAGNOSTIC_CODE(0x0050ee30, nfs::frontend::ClearWithHandle);
NFS_BIND_CODE(0x00510a40, nfs::frontend::Destroy_510a40);
NFS_DIAGNOSTIC_CODE(0x00510a40, nfs::frontend::Destroy_510a40);
NFS_BIND_CODE(0x0051dba0,
            nfs::memory::DeleteOwnedStorage<0x0051dba0,
                &nfs::frontend::Destroy_510a40>);
NFS_DIAGNOSTIC_CODE(0x0051dba0,
            nfs::memory::DeleteOwnedStorage<0x0051dba0,
                &nfs::frontend::Destroy_510a40>);
NFS_BIND_CODE(0x00526460, nfs::sweep14::Construct_526460);
NFS_DIAGNOSTIC_CODE(0x00526460, nfs::sweep14::Construct_526460);
NFS_BIND_CODE(0x0052c4d0, nfs::sweep14::Construct_52c4d0);
NFS_DIAGNOSTIC_CODE(0x0052c4d0, nfs::sweep14::Construct_52c4d0);
