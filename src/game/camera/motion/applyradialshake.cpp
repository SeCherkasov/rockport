#include "core/field.h"
#include "game/anim/resources/scene_resource_state.h"
#include "game/anim/directory/scene_name_directory.h"
#include "core/hook.h"
#include "game/camera/controllers/camera_scene_tables.h"
#include "game/camera/controllers/camera_track_kinds.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {

// string/string.cpp -- 0x00460E30 and 0x00460BF0.
int CompareNoCaseN(const char* first, const char* second, int limit);
unsigned Hash(const char* text);

}  // namespace nfs::str

namespace nfs::sweep38 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

template <class T>
T Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}


}  // namespace


namespace {

// ---------------------------------------------------------------------------
// 0x00478320, 719 bytes, bare `ret`, thiscall with no stack arguments.
//
// Fills four parallel lists on self out of three sources: the table at
// 0x0090D9E4, the six records at 0x008EE3A4 and the two names at 0x008EDEE4.
// Every list holds twenty-byte records whose first word is the key and whose
// second is a tag; the tag is written before the key, and the base of the
// list is re-read from self between the two stores. That re-read is kept.
//
// The strings are "FMV" at 0x00894FD0, "replay" at 0x00894FC8 and "clip" at
// 0x00894FC0, and the first loop drops an entry whose name matches any of
// them while the second keeps only the ones that match "FMV".
//
// The `lea eax,[base + index*20]; test eax,eax; jne` after a hit is the
// inline construct MSVC emits for a pointer that cannot be null; it is
// carried over as written rather than folded away.
// ---------------------------------------------------------------------------

const char* Text(unsigned address) { return ::nfs::OpaqueAt<const char>(address); }

unsigned TableKeyAt(const unsigned* table, unsigned index) {
    if (table != nullptr && index < table[0]) {
        // The original also copies table[2 + index*2] into a stack slot that
        // nothing reads afterwards; the slot is local, so it is dropped.
        return table[1u + index * 2u];
    }
    return 0u;
}

void TableNameFor(const unsigned* table, unsigned key, char* out) {
    out[0] = '\0';
    if (table == nullptr) {
        return;
    }
    out[0] = '\0';
    const unsigned total = table[0];
    unsigned index = 0u;
    if (total > 0u) {
        const unsigned* probe = table + 1u;
        for (;;) {
            if (key == *probe) {
                ::nfs::anim::AnimationSceneDirectory::CopyNameSegment(
                    reinterpret_cast<::nfs::anim::AnimationSceneDirectory*>(
                        const_cast<unsigned*>(table)), index, out);
                break;
            }
            ++index;
            probe += 2u;
            if (index >= total) {
                break;
            }
        }
    }
}

template <unsigned ListOffset, unsigned CountOffset, int Limit, unsigned Tag>
void RememberKey(void* self, unsigned key) {
    const int count = At<int>(self, CountOffset);
    int index = 0;
    if (count > 0) {
        unsigned char* const base = At<unsigned char*>(self, ListOffset);
        const unsigned char* probe = base;
        for (;;) {
            if (key == *reinterpret_cast<const unsigned*>(probe)) {
                unsigned char* const found = base + index * 20;
                if (found != nullptr) {
                    return;
                }
                break;
            }
            ++index;
            probe += 20;
            if (index >= At<int>(self, CountOffset)) {
                break;
            }
        }
    }
    if (count >= Limit) {
        return;
    }
    At<unsigned>(At<unsigned char*>(self, ListOffset) + count * 20, 4u) = Tag;
    const int reread = At<int>(self, CountOffset);
    At<unsigned>(At<unsigned char*>(self, ListOffset) + reread * 20, 0u) = key;
    At<int>(self, CountOffset) = reread + 1;
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using CompareNoCaseNFn = decltype(::nfs::str::CompareNoCaseN);

void NFS_THISCALL CollectTrackKeys_478320(void* self) {
    const unsigned tableSlot = NFS_ADDR(::nfs::anim::SceneChunk37060());
    const unsigned* table = Global<const unsigned*>(tableSlot);
    unsigned total = 0u;
    if (table != nullptr) {
        total = table[0];
    }

    if (total > 0u) {
        unsigned index = 0u;
        do {
            const unsigned key = TableKeyAt(table, index);
            // A valid middle segment of a 64-byte directory name can be 62
            // characters; reserve its terminator as well.
            char name[64];
            TableNameFor(table, key, name);

            if (::nfs::Named<CompareNoCaseNFn>(&::nfs::str::CompareNoCaseN)(name, Text(NFS_AT(rdata_00894FC8, 0x8)),
                                                      3) != 0 &&
                ::nfs::Named<CompareNoCaseNFn>(&::nfs::str::CompareNoCaseN)(name, Text(NFS_AT(rdata_00894FC8)),
                                                      6) != 0 &&
                ::nfs::Named<CompareNoCaseNFn>(&::nfs::str::CompareNoCaseN)(name, Text(NFS_AT(rdata_00894FC0)),
                                                      4) != 0) {
                RememberKey<0x0u, 0x14u, 0x100, 0u>(self, key);
            }

            table = Global<const unsigned*>(tableSlot);
            ++index;
        } while (index < total);
    }

    if (total > 0u) {
        unsigned index = 0u;
        do {
            const unsigned key = TableKeyAt(table, index);
            char name[64];
            TableNameFor(table, key, name);

            if (::nfs::Named<CompareNoCaseNFn>(&::nfs::str::CompareNoCaseN)(name, Text(NFS_AT(rdata_00894FC8, 0x8)),
                                                      3) == 0) {
                RememberKey<0x4u, 0x18u, 0xa, 1u>(self, key);
            }

            ++index;
            if (index < total) {
                table = Global<const unsigned*>(tableSlot);
            }
        } while (index < total);
    }

    for (const auto& kind : camera::CameraTrackKinds()) {
        RememberKey<0x8u, 0x1cu, 0x32, 2u>(self, kind.key);
    }

    for (const void* name : camera::CameraTrackNames().names) {
        RememberKey<0xcu, 0x20u, 0x32, 3u>(self, ::nfs::str::Hash(static_cast<const char*>(name)));
    }
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
}  // namespace nfs::sweep38

NFS_BIND_CODE(0x00478320, nfs::sweep38::CollectTrackKeys_478320);
NFS_DIAGNOSTIC_CODE(0x00478320, nfs::sweep38::CollectTrackKeys_478320);
