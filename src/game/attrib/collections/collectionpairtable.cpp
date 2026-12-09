#include "game/attrib/database/current_database.h"
#include "core/hook.h"
#include "game/attrib/legacy/speech_speechhashidmap.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/database.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
unsigned NFS_THISCALL ValueOfKey(void* self, unsigned key);
void NFS_THISCALL Insert_4cb220(void* self, unsigned first, unsigned second);
}  // namespace nfs::audio



// 0x00704130, 256 bytes, cdecl, bare `ret` and no arguments -- the body reads
// no incoming frame slot at all, and nothing in it touches ecx before it is
// loaded with a constant. One caller, 0x0071DD20.
//
// The table it works on is the object at 0x009933F0: eight-byte pairs at
// +0x04, their count at +0x0C -- the same shape audio/valueofkey.cpp gives
// ValueOfKey and attrib/indexqueries.cpp gives FindPairValue_4CB270. The two
// globals the body names, 0x009933F4 and 0x009933FC, are those two fields.
//
// The first half fills the table, and only while it is empty (0x0070414D).
// Every collection of class 0xC593DD47 is walked by key -- the class object
// comes from the database at 0x0090DCBC -- and each one is entered with
// 0x004CB220 (thiscall, `ret 0x8`) under its own key, carrying the second word
// of the collection's record. A collection whose handle comes up with no base
// falls back on the shared 0x1C-byte default, and the fallback is written back
// into the handle (0x007041AC) before the record is read through it.
//
// The step to the next key is taken BEFORE the handle is released
// (0x007041CA against 0x007041DD); that is the original's order and it is kept.
//
// The second half walks the table it has just filled and looks every pair up
// twice -- once by its key with ValueOfKey, once by its value with
// FindPairValue_4CB270 -- and DROPS both answers. Neither call leaves eax
// anywhere. They are still made, because the original makes them and because
// the count and the base are re-read from the globals on every turn
// (0x007041F1 and 0x00704215), which says the calls are allowed to move the
// table underneath the walk.
//
// The MSVC exception frame -- `push -1`, the scope table at 0x0087F990, the
// fs:0 link and the trylevel writes at 0x00704198, 0x007041BA and 0x007041D5
// -- is not reproduced: its one job is to release the local handle during an
// unwind this build cannot produce.

namespace nfs::attrib {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x004CB220, not ours yet: thiscall, `ret 0x8`.
using EnterPairFn = void NFS_THISCALL(void* self, unsigned key,
                                      unsigned value);

// 0x004BA9B0, ours since audio/valueofkey.cpp.
using ValueOfKeyFn = unsigned NFS_THISCALL(void* self, unsigned key);

inline constexpr unsigned kClassKey = 0xc593dd47u;


}  // namespace

void FillCollectionPairTable_704130() {
    if (::nfs::audio::SharedSpeechHashes().count == 0u) {
        void* const described =
            DatabaseFindClass(::nfs::attrib::CurrentDatabase(), kClassKey);

        unsigned key = ClassFirstCollectionKey(described);
        while (key != 0u) {
            CollectionHandle handle;
            HandleInit(&handle, FindCollection(kClassKey, key), 0u, nullptr);

            void* base = reinterpret_cast<void*>(handle.base);
            if (base == nullptr) {
                base = DefaultValuePtr(0x1cu);
                handle.base = reinterpret_cast<unsigned>(base);
            }

            ::nfs::Named<EnterPairFn>(&::nfs::audio::Insert_4cb220)(&::nfs::audio::SharedSpeechHashes(), key,
                                                        At<unsigned>(base,
                                                                     0x4));

            key = ClassNextCollectionKey(described, key);
            HandleRelease(&handle);
        }
    }

    for (unsigned index = 0u; index < ::nfs::audio::SharedSpeechHashes().count; ++index) {
        const unsigned* const entry =
            reinterpret_cast<const unsigned*>(::nfs::audio::SharedSpeechHashes().pairs) + index * 2u;
        // Both answers are dropped; see the note above.
        ::nfs::Named<ValueOfKeyFn>(&::nfs::audio::ValueOfKey)(&::nfs::audio::SharedSpeechHashes(), entry[0]);
        SpeechHashIDMap::Lookup(entry[1]);
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00704130, nfs::attrib::FillCollectionPairTable_704130);
NFS_DIAGNOSTIC_CODE(0x00704130, nfs::attrib::FillCollectionPairTable_704130);
