#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/original_data/objects.h"

// 0x004A25E0 -- move a loaded module to a new base address: add the difference
// between the base it is being given and the base it was loaded at to every
// pointer the module carries, and apply the fixup entries its sections list.
//
// thiscall, one stack argument, `ret 0x4` (0x004A27EB): the object comes in
// ecx and the new base is the only thing pushed.
//
// The name is not a guess -- the arithmetic says it outright. `delta` is
// `new base - self->+0x10`, the field that is itself moved by `delta` at the
// end (0x004A2794) and so is the base the module stands at; the same `delta`
// is then added to four pointer fields of the header, three of every section,
// one of every entry of two tables, and, through the fixup dispatch, to words
// and half-words inside the module's own image.
//
// Layout, as the body proves it:
//
//   self+0x00  the header
//   self+0x04  count of the table at +0x08
//   self+0x08  table of eight-byte records; the word at +0x04 of each is moved
//   self+0x10  the base the module stands at
//   self+0x20  count of the pointer array at +0x28
//   self+0x28  array of pointers, each to a word that is moved
//   self+0x2c  set to 1 once the pass is over
//
//   header+0x08  base of the string blob names are counted from
//   header+0x14  base of the record table fixups name by index
//   header+0x18  the section table, whose first entry starts at +0x10
//   header+0x1c  the directory, whose word at +0x30 counts the sections
//
// A section is 0x28 bytes and the cursor stands 0x10 bytes into it, so the
// section's own type word is at cursor-0x0C. Only type 9 carries fixups: its
// +0x04 is the byte length of the entry run and +0x0C the addend every entry's
// target offset is taken from. An entry is eight bytes -- the target offset,
// then a word whose low byte is the fixup kind and whose top three bytes index
// the record table sixteen bytes to the record.
//
// The record's byte at +0x0D picks where the value comes from. 2 means the
// value is exported by some other module: the list at 0x009117E4 is walked and
// every module but this one is asked for the name at header+0x08 plus the
// record's own +0x00; the first that answers replaces the whole delta with
// `answer - what the target holds now`. 3, 4 and 5 mean the entry is not
// applied at all -- the original jumps straight past the dispatch. Everything
// else, including 0 and 1 and anything above 5, applies the plain delta.
//
// The dispatch itself is the jump table at 0x004A27F0, indexed by the kind
// byte less two and bounded at four:
//
//   2  the whole word takes the value
//   3  nothing
//   4  the low 26 bits are a word-scaled field: the value is added to the
//      field times four and the sum shifted back down two, and only those 26
//      bits of the target change
//   5  the half-word takes the value shifted down sixteen
//   6  the half-word takes the value

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The module image is written a word at a time by two fixup kinds and a
// half-word at a time by two others, so the same four bytes are reached under
// two widths. Both go through memcpy rather than a typed store: at -O3 the
// typed form is undefined and the two kinds may be reordered against each
// other.
inline unsigned LoadWord(void* at) {
    unsigned value;
    __builtin_memcpy(&value, at, sizeof value);
    return value;
}

inline void SaveWord(void* at, unsigned value) {
    __builtin_memcpy(at, &value, sizeof value);
}

inline unsigned short LoadHalf(void* at) {
    unsigned short value;
    __builtin_memcpy(&value, at, sizeof value);
    return value;
}

inline void SaveHalf(void* at, unsigned short value) {
    __builtin_memcpy(at, &value, sizeof value);
}

// 0x00491DD0 -- ask one module for the address a name stands at, or nothing.
// cdecl and a bare `ret`, one stack argument; but MSVC also handed it the
// module in **ebx**, which its second instruction reads (`mov eax,DWORD PTR
// [ebx+0x14]` at 0x00491DD1) without ever writing. No C++ convention can say
// that, so the call goes through the mirror thunk in src/core/preserve.h.
// The caller here holds the module in ebx for the whole walk -- it is the list
// node itself, loaded at 0x004A2688 and stepped at 0x004A26B0.
NFS_PASS_EBX_CDECL_R(1, unsigned, Lookup_491dd0,
                     ([[maybe_unused]] unsigned name,
                      [[maybe_unused]] void* module),
                     0x00491dd0u)

constexpr auto kModuleList = NFS_DATA_LOCATION(bss_009117E4);

}  // namespace

void NFS_THISCALL ApplyRelocations_4a25e0(void* self, unsigned base) {
    void* const header = reinterpret_cast<void*>(At<unsigned>(self, 0x00));
    const unsigned delta = base - At<unsigned>(self, 0x10);

    void* const directory = reinterpret_cast<void*>(At<unsigned>(header, 0x1c));
    unsigned char* const records =
        reinterpret_cast<unsigned char*>(At<unsigned>(header, 0x14));
    unsigned char* cursor =
        reinterpret_cast<unsigned char*>(At<unsigned>(header, 0x18)) + 0x10;

    // The section count is re-read every turn (0x004A274C), so it is read here
    // every turn as well.
    for (int section = 0;
         section < static_cast<int>(At<unsigned short>(directory, 0x30));
         ++section, cursor += 0x28) {
        if (At<int>(cursor, -0x0c) == 9) {
            const int entries = At<int>(cursor, 0x04) / 8;
            if (entries != 0) {
                const unsigned addend = At<unsigned>(cursor, 0x0c);
                unsigned char* entry =
                    reinterpret_cast<unsigned char*>(At<unsigned>(cursor, 0x00));

                for (int left = entries; left != 0; --left, entry += 8) {
                    // The original loads the record index before the walk and
                    // the kind byte after it, out of the same word; nothing on
                    // either path writes it.
                    const unsigned info = At<unsigned>(entry, 0x04);
                    unsigned char* const record = records + ((info >> 8) << 4);
                    unsigned char* const target =
                        reinterpret_cast<unsigned char*>(At<unsigned>(entry, 0x00) +
                                                         addend);

                    unsigned value = delta;
                    const unsigned kind = At<unsigned char>(record, 0x0d);
                    if (kind == 2) {
                        for (void* node =
                                 reinterpret_cast<void*>(Global<unsigned>(NFS_LOCATION_ADDRESS(kModuleList)));
                             node != nullptr;
                             node = reinterpret_cast<void*>(At<unsigned>(node, 0x00))) {
                            if (node == header) {
                                continue;
                            }
                            const unsigned found = Lookup_491dd0(
                                At<unsigned>(header, 0x08) + At<unsigned>(record, 0x00),
                                node);
                            if (found != 0) {
                                value = found - LoadWord(target);
                                break;
                            }
                        }
                    } else if (kind >= 3 && kind <= 5) {
                        continue;
                    }

                    switch (info & 0xffu) {
                        case 2:
                            SaveWord(target, LoadWord(target) + value);
                            break;
                        case 4: {
                            const unsigned held = LoadWord(target);
                            const unsigned field = held & 0x3ffffffu;
                            const int scaled =
                                static_cast<int>(value + field * 4u) >> 2;
                            unsigned mixed = static_cast<unsigned>(scaled) ^ held;
                            mixed &= 0x3ffffffu;
                            mixed ^= held;
                            SaveWord(target, mixed);
                            break;
                        }
                        case 5:
                            SaveHalf(target,
                                     static_cast<unsigned short>(
                                         LoadHalf(target) +
                                         (static_cast<int>(value) >> 16)));
                            break;
                        case 6:
                            SaveHalf(target, static_cast<unsigned short>(
                                                 LoadHalf(target) + value));
                            break;
                        default:
                            break;
                    }
                }
            }
        }

        unsigned held = At<unsigned>(cursor, 0x00);
        if (held != 0) {
            At<unsigned>(cursor, 0x00) = held + delta;
        }
        held = At<unsigned>(cursor, 0x08);
        if (held != 0) {
            At<unsigned>(cursor, 0x08) = held + delta;
        }
        held = At<unsigned>(cursor, 0x0c);
        if (held != 0) {
            At<unsigned>(cursor, 0x0c) = held + delta;
        }
    }

    unsigned held = At<unsigned>(header, 0x1c);
    if (held != 0) {
        At<unsigned>(header, 0x1c) = held + delta;
    }
    held = At<unsigned>(header, 0x18);
    if (held != 0) {
        At<unsigned>(header, 0x18) = held + delta;
    }
    held = At<unsigned>(header, 0x14);
    if (held != 0) {
        At<unsigned>(header, 0x14) = held + delta;
    }
    held = At<unsigned>(header, 0x08);
    if (held != 0) {
        At<unsigned>(header, 0x08) = held + delta;
    }
    held = At<unsigned>(self, 0x10);
    if (held != 0) {
        At<unsigned>(self, 0x10) = held + delta;
    }

    // The table pointer is re-read inside the loop because the original reads
    // it inside the loop (0x004A27B0), and the walk runs backwards: the count
    // is decremented once before the first turn and the loop ends when the
    // index goes negative.
    if (At<unsigned>(self, 0x08) != 0) {
        for (int index = At<int>(self, 0x04) - 1; index >= 0; --index) {
            unsigned char* const table =
                reinterpret_cast<unsigned char*>(At<unsigned>(self, 0x08));
            At<unsigned>(table, index * 8 + 0x04) += delta;
        }
    }

    for (int index = 0; index < At<int>(self, 0x20); ++index) {
        void* const array = reinterpret_cast<void*>(At<unsigned>(self, 0x28));
        void* const slot =
            reinterpret_cast<void*>(At<unsigned>(array, index * 4));
        At<unsigned>(slot, 0x00) += delta;
    }

    At<unsigned char>(self, 0x2c) = 1;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004a25e0, nfs::audio::ApplyRelocations_4a25e0);
NFS_DIAGNOSTIC_CODE(0x004a25e0, nfs::audio::ApplyRelocations_4a25e0);
