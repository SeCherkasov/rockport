#include "core/original_data/shared/text_tokens.h"
#include "game/car/original_data/decal_slot_hash.h"
#include "game/render/scene/default_alpha_material.h"
#include "game/world/vehicles/vehicle_chunk_publication.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned Hash(const char* text);
unsigned HashSeeded(const char* text, unsigned seed);
}  // namespace nfs::str



// A fiftieth slice of the 0x0065A470..0x007661D0 band; the file header of
// band65a470.cpp describes the band.
//
// One body: 0x0074DA80, CarRenderInfo::UpdateDecalTextures, called from
// CarRenderInfo::SetPlayerDamage_Dup1 (0x0075F5D0).

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00460BF0 bStringHash -- cdecl, one stack argument, bare `ret`.  Starts at
// -1 and folds every byte as `hash * 0x21 + byte`.
using HashFn = unsigned(const char* text);

// 0x00460C20 bStringHash_Dup1 -- cdecl, two stack arguments, bare `ret`.  The
// same fold, but the running value is handed in rather than started at -1, so
// the second argument is a seed and not a string.
using HashSeedFn = unsigned(const char* text, unsigned seed);

// 0x00460C70 bStrCpy -- cdecl, two stack arguments, bare `ret`.
using CopyFn = void(char* destination, const char* text);

unsigned Hash(unsigned textAddress) {
    return ::nfs::Named<HashFn>(&::nfs::str::Hash)(
        reinterpret_cast<const char*>(textAddress));
}

// The attribute registry at 0x009B09D4 keeps, at +0x14, a short array in which
// an object's handle names a count followed by that many slot numbers, and at
// +0x1C a table of eight-byte entries -- key, then value -- indexed by slot.
//
// Answers the entry whose key is `key`, or null when none matches.  A zero key
// answers the very first slot without reading it: the original tests the key
// before it tests the entry, at 0x0074DCE6, 0x0074DD80 and 0x0074DE18 alike.
// A null answer also covers the case the original checks separately -- a match
// whose entry address came out zero, which needs the entry table itself to be
// null -- because both of its paths lead to the same place.
const unsigned* FindEntry(const unsigned char* table, const short* head,
                          int count, unsigned key) {
    for (int index = 0; index < count; ++index) {
        const unsigned char* const entry =
            table + static_cast<int>(head[1 + index]) * 8;
        if (key == 0) {
            return reinterpret_cast<const unsigned*>(entry);
        }
        if (*reinterpret_cast<const unsigned*>(entry) == key) {
            return reinterpret_cast<const unsigned*>(entry);
        }
    }
    return nullptr;
}

}  // namespace

// 0x0074DA80, thiscall, `ret 4` -- one stack argument.  The caller overwrites
// eax right after the call, so nothing is returned.
//
// Refreshes the texture-name entries the car render info keeps in two arrays,
// each entry twelve bytes: a name hash, a collection hash and a cache index
// that is invalidated -- set to -1 -- whenever the collection hash changes.
//
//     self+0x470   thirteen records of two entries, named by the twenty-six
//                  words at 0x009B3670
//     self+0x914   forty-eight entries, named by the eight DUMMY_DECAL1..6,
//                  DUMMY_NUMBER_LEFT and DUMMY_NUMBER_RIGHT hashes, cycling
//
// The collection hash is the same for all of them: bStringHash("DEFAULTALPHA").
//
// The rest of the body then overwrites the *collection* word of the second
// array -- self+0x918 plus twelve per entry, which is the second word of the
// twelve, not the first -- with a hash computed per decal, and invalidates the
// index the same way.  The forty-eight are read as six groups of eight: group
// k answers to the holder at argument+0x160+4k and to the eight decals at
// argument+0x194+0x20k.
//
// A group is skipped whole unless the holder is there, argument+0x144 is not
// null, the holder's handle at +0xA is not 0xFFFF, its slot list is not empty,
// and the registry has entries for both SIZE and SHAPE.  The SHAPE entry's
// value picks a suffix -- "_SQUARE", "_RECT" or "_WIDE" -- by comparing it
// against the hashes of SQUARE, RECT and WIDE.
//
// Per decal: the NAME entry's value is the seed, and the answer is that seed
// folded over the suffix through bStringHash_Dup1.  A decal with no handle, no
// slots or no NAME entry seeds from zero instead.
//
// Four things here are the original's:
//
//   * the hashes of SMALL, MEDIUM and LARGE are computed at 0x0074DC41,
//     0x0074DC4B and 0x0074DC55 and never stored anywhere.  They are kept
//     because bStringHash is called through its address and the calls are
//     therefore real, not because anything reads them.
//   * a third scan of the slot list, for SIZE again, sits between the second
//     and the fourth at 0x0074DD43.  It writes nothing, calls nothing and
//     leaves no register alive past 0x0074DD71; it cannot even fault where the
//     first scan did not.  It is dropped, since a loop with no effect cannot
//     be kept alive at -O3 without pretending it has one.
//   * the second and fourth scans are the same scan for SHAPE, run once to
//     decide whether to go on and once to read the value.  One call answers
//     both.
//   * the suffix buffer is left uninitialised on purpose.  When the shape
//     value matches none of the three names the original copies nothing into
//     it and hashes whatever is there -- the previous decal's suffix, or, on
//     the very first, the stack.  Its address escapes into bStrCpy and
//     bStringHash_Dup1, so the compiler has to keep the buffer and cannot
//     assume anything about its contents.  The original's is 128 bytes wide,
//     from its frame down to the next live local.
void NFS_THISCALL CarRenderInfo_UpdateDecalTextures(void* self, void* source) {
    const unsigned collection = Hash(NFS_AT(defaultAlphaMaterial, 0x4));  // "DEFAULTALPHA"

    // The original's cursor starts on the second word of the first pair --
    // 0x009B3674 -- and reads the pair as [ecx-4] and [ecx], stopping at
    // 0x009B36D8. Naming 0x009B3670 here put in our code an address the
    // original never mentions.
    const unsigned* cursor = reinterpret_cast<const unsigned*>(
        static_cast<unsigned>(NFS_AT(decalSlotHash)));
    asm("" : "+r"(cursor));
    const unsigned* const names = cursor - 1;

    unsigned char* record = static_cast<unsigned char*>(self) + 0x470u;
    for (int index = 0; index < 13; ++index) {
        At<unsigned>(record, 0x00u) = names[index * 2];
        if (At<unsigned>(record, 0x04u) != collection) {
            At<unsigned>(record, 0x04u) = collection;
            At<unsigned>(record, 0x08u) = 0xffffffffu;
        }
        At<unsigned>(record, 0x0cu) = names[index * 2 + 1];
        if (At<unsigned>(record, 0x10u) != collection) {
            At<unsigned>(record, 0x10u) = collection;
            At<unsigned>(record, 0x14u) = 0xffffffffu;
        }
        record += 0x18u;
    }

    const unsigned dummies[8] = {
        Hash(NFS_AT(rdata_008B4D74)), Hash(NFS_AT(rdata_008B4D64)), Hash(NFS_AT(rdata_008B4D54)),
        Hash(NFS_AT(rdata_008B4D44)), Hash(NFS_AT(rdata_008B4D34)), Hash(NFS_AT(rdata_008B4D24)),
        Hash(NFS_AT(rdata_008B4D10)), Hash(NFS_AT(rdata_008B4CFC))};

    unsigned char* slot = static_cast<unsigned char*>(self) + 0x914u;
    for (int index = 0; index < 48; ++index) {
        At<unsigned>(slot, 0x00u) = dummies[index & 7];
        if (At<unsigned>(slot, 0x04u) != collection) {
            At<unsigned>(slot, 0x04u) = collection;
            At<unsigned>(slot, 0x08u) = 0xffffffffu;
        }
        slot += 0x0cu;
    }

    const bool enabled = At<void*>(source, 0x144u) != nullptr;

    const unsigned sizeKey = Hash(NFS_AT(sizeFieldToken));   // "SIZE"
    const unsigned shapeKey = Hash(NFS_AT(shapeFieldToken));  // "SHAPE"
    static_cast<void>(Hash(NFS_AT(rdata_008B4CEC)));         // "SMALL", dropped
    static_cast<void>(Hash(NFS_AT(rdata_008B4CE4)));         // "MEDIUM", dropped
    static_cast<void>(Hash(NFS_AT(rdata_008B4CDC)));         // "LARGE", dropped
    const unsigned squareKey = Hash(NFS_AT(rdata_008B4CD4));  // "SQUARE"
    const unsigned rectKey = Hash(NFS_AT(rdata_008B4CCC));    // "RECT"
    const unsigned wideKey = Hash(NFS_AT(rdata_008B4CC4));    // "WIDE"

    char suffix[128];

    for (unsigned group = 0; group < 6u; ++group) {
        void* const holder = At<void*>(source, 0x160u + group * 4u);
        if (holder == nullptr) {
            continue;
        }
        if (!enabled) {
            continue;
        }

        const unsigned short handle = At<unsigned short>(holder, 0x0au);
        if (handle == 0xffffu) {
            continue;
        }

        void* const registry = ::nfs::world::VehiclePartRegistry().registry;
        const short* const head =
            static_cast<const short*>(At<void*>(registry, 0x14u)) + handle;
        const int total = head[0];
        if (total <= 0) {
            continue;
        }
        const unsigned char* const entries =
            static_cast<const unsigned char*>(At<void*>(registry, 0x1cu));

        if (FindEntry(entries, head, total, sizeKey) == nullptr) {
            continue;
        }
        const unsigned* const shapeEntry =
            FindEntry(entries, head, total, shapeKey);
        if (shapeEntry == nullptr) {
            continue;
        }
        const unsigned shape = shapeEntry[1];

        unsigned char* target =
            static_cast<unsigned char*>(self) + 0x918u + group * 0x60u;
        unsigned char* feed =
            static_cast<unsigned char*>(source) + 0x194u + group * 0x20u;

        for (int step = 0; step < 8; ++step) {
            void* const decal = At<void*>(feed, 0u);
            if (decal != nullptr) {
                const unsigned nameKey = Hash(NFS_AT(nameFieldToken));  // "NAME"

                unsigned seed = 0;
                const unsigned short decalHandle =
                    At<unsigned short>(decal, 0x0au);
                if (decalHandle != 0xffffu) {
                    void* const decalRegistry = ::nfs::world::VehiclePartRegistry().registry;
                    const short* const decalHead =
                        static_cast<const short*>(
                            At<void*>(decalRegistry, 0x14u)) +
                        decalHandle;
                    const int decalTotal = decalHead[0];
                    if (decalTotal > 0) {
                        const unsigned char* const decalEntries =
                            static_cast<const unsigned char*>(
                                At<void*>(decalRegistry, 0x1cu));
                        const unsigned* const nameEntry = FindEntry(
                            decalEntries, decalHead, decalTotal, nameKey);
                        if (nameEntry != nullptr) {
                            seed = nameEntry[1];
                        }
                    }
                }

                if (shape == squareKey) {
                    ::nfs::CodeAt<CopyFn>(0x00460c70u)(
                        suffix, reinterpret_cast<const char*>(NFS_AT(rdata_008B4CB4)));
                } else if (shape == rectKey) {
                    ::nfs::CodeAt<CopyFn>(0x00460c70u)(
                        suffix, reinterpret_cast<const char*>(NFS_AT(rdata_008B4CAC)));
                } else if (shape == wideKey) {
                    ::nfs::CodeAt<CopyFn>(0x00460c70u)(
                        suffix, reinterpret_cast<const char*>(NFS_AT(rdata_008B4CA4)));
                }

                const unsigned combined =
                    ::nfs::Named<HashSeedFn>(&::nfs::str::HashSeeded)(suffix, seed);
                if (At<unsigned>(target, 0x00u) != combined) {
                    At<unsigned>(target, 0x00u) = combined;
                    At<unsigned>(target, 0x04u) = 0xffffffffu;
                }
            }

            feed += 4u;
            target += 0x0cu;
        }
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0074da80, nfs::world::CarRenderInfo_UpdateDecalTextures);
NFS_DIAGNOSTIC_CODE(0x0074da80, nfs::world::CarRenderInfo_UpdateDecalTextures);
