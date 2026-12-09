#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/attrib/keys/attrib_hashmap.h"

namespace nfs::attrib {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x00452A60. Four bytes written out as eight lowercase hex digits and a
// terminator, high nibble first, in address order.
//
// Neither argument comes in on the stack: the source is in esi and the
// destination in eax, which is what the three call sites in 0x00454A70 set up
// before the call. That is not a convention C++ can say, so the replacement is
// the thunk from preserve.h and the body below is what it calls.
//
// The digits are the arithmetic form -- below ten add '0', otherwise add 0x57
// -- written out four times over, once per source byte, with no loop.
void FormatHexWord_452a60Body(const unsigned char* source, char* result) {
    for (unsigned index = 0; index < 4u; ++index) {
        const unsigned byte = source[index];

        const unsigned high = byte >> 4;
        result[index * 2] =
            static_cast<char>(high <= 9u ? high + 0x30u : high + 0x57u);

        const unsigned low = byte & 0xfu;
        result[index * 2 + 1] =
            static_cast<char>(low <= 9u ? low + 0x30u : low + 0x57u);
    }
    result[8] = '\0';
}

NFS_TAKE_ESI_EAX_CDECL(0, FormatHexWord_452a60, (void),
                       FormatHexWord_452a60Body)

// 0x00453B00. How many separate blocks of memory a lookup for one key would
// touch. The table is open addressed with twelve byte entries; the answer is
// the number of distinct values the entry address takes when shifted right by
// the count the caller passes, which is to say the number of pages, or cache
// lines, or whatever unit that shift names.
//
// The starting bucket is the key rotated left by the width kept at +0x0E and
// reduced modulo the bucket count at +0x04 -- the same opening a real lookup
// has. The walk is bounded by the byte at +0x0A of the *first* entry, the
// length of that bucket's run, and stops early where a real lookup would stop:
// at the entry holding the key. An entry answers with its first word, except
// that an entry without bit 0x10 in its flags and pointing at itself from +0x04
// is empty and answers with nothing.
//
// The rotate is written with the shift counts masked to five bits because that
// is what the instruction does -- the original divides by taking `32 - width`
// into cl, and a width of zero leaves the key alone rather than clearing it.
int NFS_THISCALL Attrib_HashMap_CountSearchCacheLines(void* self, unsigned key,
                                         unsigned shift) {
    auto* const hashMap = static_cast<::nfs::attrib::Attrib_HashMap*>(self);
    if (hashMap->field_8 == 0) {
        return 0;
    }
    if (key == 0) {
        return 0;
    }

    const unsigned width = hashMap->field_e;
    const unsigned buckets = hashMap->field_4;
    unsigned char* const table = hashMap->field_0;

    const unsigned spread =
        (key << (width & 31u)) | (key >> ((32u - width) & 31u));
    unsigned index = spread % buckets;

    unsigned char* entry = table + index * 12u;
    const unsigned steps = entry[0xa];

    unsigned last = reinterpret_cast<unsigned>(entry) >> shift;
    int blocks = last != 0 ? 1 : 0;
    if (steps == 0) {
        return blocks;
    }

    unsigned stepped = 0;
    for (;;) {
        const unsigned char flags = entry[0xb];
        unsigned held;
        if ((flags & 0x10u) == 0 && At<unsigned char*>(entry, 0x4) == entry) {
            held = 0;
        } else {
            held = At<unsigned>(entry, 0x0);
        }
        if (held == key) {
            break;
        }

        index = (index + 1u) % buckets;
        entry = table + index * 12u;

        const unsigned here = reinterpret_cast<unsigned>(entry) >> shift;
        if (here != last) {
            ++blocks;
            last = here;
        }

        ++stepped;
        if (stepped >= steps) {
            break;
        }
    }
    return blocks;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00453b00, nfs::attrib::Attrib_HashMap_CountSearchCacheLines);
NFS_DIAGNOSTIC_CODE(0x00453b00, nfs::attrib::Attrib_HashMap_CountSearchCacheLines);
NFS_BIND_CODE(0x00452a60, nfs::attrib::FormatHexWord_452a60);
NFS_DIAGNOSTIC_CODE(0x00452a60, nfs::attrib::FormatHexWord_452a60);
