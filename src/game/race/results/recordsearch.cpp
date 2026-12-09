#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {

void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);

}  // namespace nfs::stl

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x005E8B20. A linear search across the records held inside the object
// itself: the first starts at +0x18, they are 0x194 bytes apart, and how many
// there are is the signed count at +0x1958. The answer is the address of the
// record that matched, or null.
//
// What is matched is not in the record. The record's first word is a key into
// the global pair table at 0x0092FEB4 -- whose length in pairs is at
// 0x0092FEBC, and whose end is therefore base + count * 8 -- and it is the
// second word of the pair found there that is compared against the argument.
// A record whose key is nought, and a key the table does not hold, both
// compare as nought; so an argument of nought matches the first such record
// rather than failing, and that is the original's answer, not an oversight of
// this transcription.
//
// The count is read again on every turn of the loop, at 0x005E8B6E, rather
// than once before it -- the table lookup could have changed it. Written the
// obvious way the count would be hoisted, so it is read where the original
// reads it.
void* NFS_THISCALL FindRecordByPairValue_5e8b20(void* self, const void* wanted) {
    if (At<int>(self, 0x1958) <= 0) {
        return nullptr;
    }

    unsigned char* record = static_cast<unsigned char*>(self) + 0x18;
    int index = 0;
    for (;;) {
        void* value = nullptr;
        void* const key = At<void*>(record, 0x00);
        if (key != nullptr) {
            void* const first = NFS_OBJ(bss_0092FEB0, .field_04);
            const unsigned pairs = Global<unsigned>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C)));
            const void* const last =
                static_cast<unsigned char*>(first) + pairs * 8u;
            void* const pair = ::nfs::stl::FindPairByKey_5d51f0(
                first, last, reinterpret_cast<unsigned>(key));
            if (pair != nullptr) {
                value = At<void*>(pair, 0x04);
            }
        }

        if (value == wanted) {
            return record;
        }

        ++index;
        record += 0x194;
        if (index >= At<int>(self, 0x1958)) {
            return nullptr;
        }
    }
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005e8b20, nfs::race::FindRecordByPairValue_5e8b20);
NFS_DIAGNOSTIC_CODE(0x005e8b20, nfs::race::FindRecordByPairValue_5e8b20);
