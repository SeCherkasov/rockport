#include "game/attrib/instances/attrib.h"
#include "game/string/formatting/formatter.h"

#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/database/database.h"
#include "game/attrib/original_data/objects.h"



// 0x00455C40 -- a collection key nothing in the class is using yet.
//
// The name is built as "<prefix>_%08x" from a global serial that never goes
// back, hashed, and looked up in the class's own table of collections; a hit
// means the name is taken and the serial is bumped again. The answer is the
// hash, which is what every collection is keyed by.

namespace nfs::attrib {
namespace {

// The format at 0x00893C98, "%s_%08x". The game's own literal is used rather
// than a copy so that the addresses in our code stay the addresses the image
// names -- see the note in core/opaque.h and what make consts is for.
inline const char* Literal(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

constexpr auto kFormat = NFS_DATA_LOCATION(rdata_00893C98);

// The serial, at 0x0090DCEC. Read and bumped once per attempt; the value the
// name gets is the one before the bump.
inline unsigned& Serial() {
    return *reinterpret_cast<unsigned*>(NFS_AT(data_0090DCEC));
}

// 0x007C6100, still the game's: the variadic formatter. Cdecl -- the call site
// cleans its own sixteen bytes.

// The original's buffer is the whole 0x40-byte frame it opens (`sub esp,0x40`
// at 0x00455C45, and the buffer is at its bottom).
constexpr unsigned kNameSize = 0x40;

}  // namespace

// The class is resolved once, before the loop; the collection table is reached
// through it on every turn, exactly where the original reaches it (0x00455CE1,
// inside the loop and above the test on the hash). A class key of zero, or one
// that names nothing, leaves a null there and the first turn faults on it --
// the original does the same, and its callers are what keep that from
// happening.
//
// The tail asks the flag whether to hash the name again instead of answering
// the hash it already has. The two are the same value whenever the name is
// non-empty, and both are zero when it is empty, so the branch decides
// nothing; it is written out because the original writes it out.
unsigned NFS_STDCALL MakeUniqueCollectionKey(unsigned class_key,
                                             const char* prefix, bool rehash) {
    void* const class_object =
        IndexTable::Lookup(database::ClassTable(), class_key);

    char name[kNameSize];
    unsigned key = 0;
    for (;;) {
        const unsigned serial = Serial()++;
        ::nfs::str::format::PrintfFormatter::PrintBuffer(name, Literal(NFS_LOCATION_ADDRESS(kFormat)), prefix,
                                          serial);
        key = ::nfs::HashString(name);

        IndexTable* const collections =
            database::ClassCollectionTable(class_object);
        if (key != 0 &&
            IndexTable::Lookup(collections, key) == nullptr) {
            break;
        }
    }

    return rehash ? ::nfs::HashString(name) : key;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00455c40, nfs::attrib::MakeUniqueCollectionKey);
NFS_DIAGNOSTIC_CODE(0x00455c40, nfs::attrib::MakeUniqueCollectionKey);
