#include "core/original_data/shared/shared_float_operands.h"
#include "core/field.h"
#include "platform/imports.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/anim/resources/fixed_animation_kinds.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/dead/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
int ArcSine_45dd10(float sine);
void MultiplyMatrix4(const float* a, const float* b, float* out);
}  // namespace nfs::math
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str



namespace nfs::dead {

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

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// A word read that is a copy of the bytes rather than an access through a
// type, the mirror of ::nfs::StoreWord. The records these move hold floats,
// and reading them as `unsigned` lvalues would be the same aliasing fault the
// store side avoids.
inline unsigned LoadWord(const void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value,
                     static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

// The one instruction, not a call: there is no libm beside the game, and a
// square root spelled any other way in C++ reaches for one.
inline long double SquareRoot(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

// The zero fills the original writes as `rep stos DWORD`, kept as that one
// instruction. Runs of a hundred and twenty-eight words are too long to write
// out, and spelled as a loop -O3 hands them to memset, which the original
// does not call.
inline void ZeroWords(void* destination, unsigned count) {
    __asm__ volatile("rep stosl"
                     : "+D"(destination), "+c"(count)
                     : "a"(0u)
                     : "memory", "cc");
}

// Thirty-two bytes, eight words at a time, the way `rep movs DWORD` moves
// them. Written out rather than looped: at -O3 a loop here becomes a call to
// memcpy, and the original makes no call there.
inline void CopyRecord32(void* to, const void* from) {
    ::nfs::StoreWord(to, 0x00, LoadWord(from, 0x00));
    ::nfs::StoreWord(to, 0x04, LoadWord(from, 0x04));
    ::nfs::StoreWord(to, 0x08, LoadWord(from, 0x08));
    ::nfs::StoreWord(to, 0x0c, LoadWord(from, 0x0c));
    ::nfs::StoreWord(to, 0x10, LoadWord(from, 0x10));
    ::nfs::StoreWord(to, 0x14, LoadWord(from, 0x14));
    ::nfs::StoreWord(to, 0x18, LoadWord(from, 0x18));
    ::nfs::StoreWord(to, 0x1c, LoadWord(from, 0x1c));
}

}  // namespace

// 0x0049E2E0. Marks, in a bitmap of two hundred and fifty-six bits, the node
// asked about together with everything on its line: first the chain of parents
// above it, then -- when the flag says so -- every node below it that comes
// back to it.
//
// The nodes are 0x70 bytes apart starting at the object itself, how many there
// are is at +0x08, and each one names the one above it by number at +0x1C. The
// walk upwards stops at `floor`: a parent numbered below it is not followed
// and not marked.
//
// The downward pass is the same chain walked from each later node in turn,
// which is why it costs a walk per node rather than a single sweep. A node
// whose chain passes over the one asked about without landing on it is not
// marked.
void NFS_THISCALL MarkLineageBits_49e2e0(void* self, int node, bool descendants,
                                         unsigned* marks, int floor) {
    marks[0] = 0;
    marks[1] = 0;
    marks[2] = 0;
    marks[3] = 0;
    marks[4] = 0;
    marks[5] = 0;
    marks[6] = 0;
    marks[7] = 0;

    int walk = node;
    do {
        marks[walk >> 5] |= 1u << (walk & 0x1f);
        walk = At<int>(self, static_cast<unsigned>(walk) * 0x70u + 0x1c);
    } while (walk >= floor);

    if (!descendants) {
        return;
    }

    int below = At<int>(self, 0x8) - 1;
    while (below > node) {
        int chain = At<int>(self, static_cast<unsigned>(below) * 0x70u + 0x1c);
        while (chain > node) {
            chain = At<int>(self, static_cast<unsigned>(chain) * 0x70u + 0x1c);
        }
        if (chain == node) {
            marks[below >> 5] |= 1u << (below & 0x1f);
        }
        --below;
    }
}

// 0x0049E390. The same bitmap taken one step up the tree: for every node the
// source has marked, the answer marks the one it names at +0x3C instead. The
// answer holds only what the step produced -- it is cleared first, and a node
// that was marked is not marked again unless something else steps onto it.
//
// The two bitmaps are allowed to be the same one, and the original says so by
// copying the source into a slot on the stack before it clears the answer.
// Without that copy the first word cleared would take the marks the loop has
// not read yet.
void NFS_THISCALL MapBitsUpward_49e390(void* self, const unsigned* source,
                                       unsigned* result) {
    unsigned held[8];

    if (source == result) {
        CopyRecord32(held, source);
        source = held;
    }

    result[0] = 0;
    result[1] = 0;
    result[2] = 0;
    result[3] = 0;
    result[4] = 0;
    result[5] = 0;
    result[6] = 0;
    result[7] = 0;

    for (int node = 0; node < At<int>(self, 0x8); ++node) {
        if ((source[node >> 5] & (1u << (node & 0x1f))) == 0) {
            continue;
        }
        const int stepped =
            At<int>(self, static_cast<unsigned>(node) * 0x70u + 0x3c);
        result[stepped >> 5] |= 1u << (stepped & 0x1f);
    }
}

// 0x0049E4A0. The step of 0x0049E390 with what it stepped from kept as well:
// the answer holds both the marked nodes and the ones they name at +0x3C.
//
// Where the two bitmaps are the same one there is nothing to keep and nothing
// to clear -- the marks are already there -- so that case is the loop alone,
// and a node stepped onto ahead of the sweep is stepped from again when the
// sweep reaches it. That is the original's behaviour and not an oversight of
// the transcription.
void NFS_THISCALL MapBitsUpwardKeeping_49e4a0(void* self,
                                              const unsigned* source,
                                              unsigned* result) {
    if (source == result) {
        for (int node = 0; node < At<int>(self, 0x8); ++node) {
            if ((source[node >> 5] & (1u << (node & 0x1f))) == 0) {
                continue;
            }
            const int stepped =
                At<int>(self, static_cast<unsigned>(node) * 0x70u + 0x3c);
            result[stepped >> 5] |= 1u << (stepped & 0x1f);
        }
        return;
    }

    result[0] = 0;
    result[1] = 0;
    result[2] = 0;
    result[3] = 0;
    result[4] = 0;
    result[5] = 0;
    result[6] = 0;
    result[7] = 0;

    for (int node = 0; node < At<int>(self, 0x8); ++node) {
        const unsigned bit = 1u << (node & 0x1f);
        if ((source[node >> 5] & bit) == 0) {
            continue;
        }
        const int stepped =
            At<int>(self, static_cast<unsigned>(node) * 0x70u + 0x3c);
        result[stepped >> 5] |= 1u << (stepped & 0x1f);
        result[node >> 5] |= bit;
    }
}
namespace {

// 0x004A0F60. An entry looked up by name, first in the table the whole game
// shares at 0x0048EC70 and then, when that has none, in the object's own.
//
// The object's entries are twelve bytes each starting one word in, and the
// name is the word they begin with. They are in order, so the search halves
// the range each step; the answer is the address of the name inside the entry
// rather than the entry itself, and nothing found is a null.
//
// The comparison is MSVC's inlined `strcmp`, two bytes to the turn, and the
// sign comes off the carry of a byte compare -- so the bytes are unsigned,
// which is what the loop below says with `unsigned char`.

inline int CompareNames(const unsigned char* left, const unsigned char* right) {
    while (*left == *right) {
        if (*left == 0) {
            return 0;
        }
        ++left;
        ++right;
    }
    return *left < *right ? -1 : 1;
}

}  // namespace

void* NFS_THISCALL FindNamedEntry_4a0f60(void* self, const char* name) {
    void* const shared = anim::FixedAnimationKinds::Find(name);
    if (shared != nullptr) {
        return shared;
    }

    int low = 0;
    int high = At<int>(self, 0x0) - 1;

    while (high >= 0) {
        const int middle = (low + high) >> 1;
        const unsigned char* const held = At<const unsigned char*>(
            self, static_cast<unsigned>(middle) * 12u + 4u);

        const int order =
            CompareNames(reinterpret_cast<const unsigned char*>(name), held);
        if (order > 0) {
            low = middle + 1;
        } else if (order < 0) {
            high = middle - 1;
        } else {
            return static_cast<unsigned char*>(self) +
                   static_cast<unsigned>(middle) * 12u + 4u;
        }

        if (low > high) {
            return nullptr;
        }
    }

    return nullptr;
}
namespace {

// 0x004A9280 and 0x004A9390. A matrix scaled and a matrix moved: each lays out
// the plain form of what it does -- a diagonal in one case, an identity with a
// last row in the other -- multiplies the object by it through 0x00494380, and
// copies the sixteen words of the answer back over the object.
//
// The answer goes to a second block on the stack rather than straight onto the
// object because the multiply reads all of both sides: writing into the object
// as it went would feed the later rows values from the new matrix. The copy
// afterwards is what makes it safe, and it is why the object may be either
// side of the multiply.
//
// Neither one is reached from anywhere in the image. They are here because the
// pair states the layout plainly -- row major, the moving part last -- and
// because a matrix helper that answers differently from the game's would be
// found late and by its effects.

inline void CopyMatrix64(void* to, const void* from) {
    for (unsigned word = 0; word < 16u; ++word) {
        ::nfs::StoreWord(to, word * 4u, LoadWord(from, word * 4u));
    }
}

using MultiplyFn = void(const float* left, const float* right, float* result);

}  // namespace

void NFS_THISCALL ScaleMatrix_4a9280(void* self, float across, float up,
                                     float along, float weight) {
    float scale[16];
    float product[16];

    scale[0] = across;
    scale[1] = 0.0f;
    scale[2] = 0.0f;
    scale[3] = 0.0f;
    scale[4] = 0.0f;
    scale[5] = up;
    scale[6] = 0.0f;
    scale[7] = 0.0f;
    scale[8] = 0.0f;
    scale[9] = 0.0f;
    scale[10] = along;
    scale[11] = 0.0f;
    scale[12] = 0.0f;
    scale[13] = 0.0f;
    scale[14] = 0.0f;
    scale[15] = weight;

    ::nfs::Named<MultiplyFn>(&::nfs::math::MultiplyMatrix4)(
        scale, static_cast<const float*>(self), product);
    CopyMatrix64(self, product);
}

void NFS_THISCALL MoveMatrix_4a9390(void* self, float across, float up,
                                    float along) {
    float move[16];
    float product[16];

    move[0] = 1.0f;
    move[1] = 0.0f;
    move[2] = 0.0f;
    move[3] = 0.0f;
    move[4] = 0.0f;
    move[5] = 1.0f;
    move[6] = 0.0f;
    move[7] = 0.0f;
    move[8] = 0.0f;
    move[9] = 0.0f;
    move[10] = 1.0f;
    move[11] = 0.0f;
    move[12] = across;
    move[13] = up;
    move[14] = along;
    move[15] = 1.0f;

    ::nfs::Named<MultiplyFn>(&::nfs::math::MultiplyMatrix4)(
        move, static_cast<const float*>(self), product);
    CopyMatrix64(self, product);
}

struct NamedRegistryNode;

// The named-node base table leaves slot 3 inactive.
__attribute__((naked, noipa)) unsigned NFS_THISCALL NamedRegistryNodeDefaultSlot3(const NamedRegistryNode*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

// 0x00462540. The constructor of a named node that puts itself on a global
// list. It writes its table pointer, hashes the name it is given, keeps up to
// sixty-three characters of that name inside itself, clears the three runs of
// words that follow, and links itself in at the tail of the list whose end is
// held at 0x00910EE4.
//
// The hash is the plain one: start at minus one, and for each character
// multiply by thirty-three and add the byte. The name is copied by hand rather
// than by a library call, stopping at the terminator or at sixty-three
// characters, whichever comes first; the sixty-fourth byte is already zero
// from the clear above it, so a name that fills the field still ends.
//
// The list is circular and intrusive, and the node is the pair of words at
// +0x04 rather than the object itself: the tail's forward word is pointed at
// the node, the node's back word at the old tail, and the node's forward word
// at the head sentinel 0x00910EE0. The old tail is read before any of that is
// written, so an empty list -- where the tail slot holds the sentinel -- links
// correctly without a special case.
void* NFS_THISCALL ConstructNamedNode_462540(void* self, const char* name) {
    ::nfs::StoreWord(self, 0x0, NFS_AT(rdata_00894264));

    unsigned hash = 0xffffffffu;
    for (const unsigned char* letter =
             reinterpret_cast<const unsigned char*>(name);
         *letter != 0; ++letter) {
        hash = hash * 0x21u + *letter;
    }
    ::nfs::StoreWord(self, 0xc, hash);

    char* const kept = static_cast<char*>(self) + 0x10;
    ZeroWords(kept, 0x10);

    unsigned room = 0x3f;
    char* place = kept;
    for (;;) {
        const char letter = name[place - kept];
        --room;
        *place = letter;
        if (letter == 0) {
            break;
        }
        ++place;
        if (room == 0) {
            break;
        }
    }

    ZeroWords(static_cast<unsigned char*>(self) + 0x50, 0x20);
    ZeroWords(static_cast<unsigned char*>(self) + 0xd0, 0x80);

    unsigned char* const node = static_cast<unsigned char*>(self) + 4;
    const unsigned tail = *reinterpret_cast<const unsigned*>(NFS_AT_INT(bss_00910EE0, __builtin_offsetof(::nfs::copy::Bss_00910EE0, field_04)));
    ::nfs::StoreWordAt(tail, reinterpret_cast<unsigned>(node));
    ::nfs::StoreWordAt(NFS_AT_INT(bss_00910EE0, __builtin_offsetof(::nfs::copy::Bss_00910EE0, field_04)), reinterpret_cast<unsigned>(node));
    ::nfs::StoreWord(node, 0x4, tail);
    ::nfs::StoreWord(node, 0x0, NFS_AT(bss_00910EE0));
    return self;
}

// 0x0045D770. Walks a block of chunks and answers whether it is whole. Every
// chunk is eight bytes of header -- a tag and a length -- and its body; a tag
// with its top bit set means the body is chunks again, and the walk goes down
// into it. Nothing in the block is trusted: the length comes out of the data,
// so it can send the walk backwards or past the end, and both ends are checked
// on every turn as well as at the start.
//
// The block must add up exactly. The lengths seen are summed and the answer is
// that sum against the length the caller says it should be -- not "at least",
// and not "did we finish": a walk that stops early because it ran out of room
// answers no.
//
// The first thing it does is ask the operating system whether the pointer can
// be read at all, through the import at 0x0089018C. The running total the
// caller passes is raised by eight for the header and by the body's length,
// and a total past the limit fails outright rather than stopping the walk.
bool ValidateChunks_45d770(void* node, int expected, int* used, int limit,
                           const void* low, const void* high) {
    unsigned char* at = static_cast<unsigned char*>(node);
    int total = 0;

    using IsBadReadFn = int NFS_STDCALL(const void*, unsigned);
    if ((*reinterpret_cast<IsBadReadFn**>(static_cast<int>(NFS_IMPORT_AT(IsBadReadPtr))))(at, 1) != 0) {
        return false;
    }

    if (reinterpret_cast<unsigned>(at) >= reinterpret_cast<unsigned>(low)) {
        for (;;) {
            if (reinterpret_cast<unsigned>(at) >=
                reinterpret_cast<unsigned>(high)) {
                break;
            }
            if (total >= expected) {
                break;
            }

            const int size = At<int>(at, 0x4);
            const int taken = *used;
            if (taken + size + 8 > limit) {
                return false;
            }
            *used = taken + 8;

            if (At<int>(at, 0x0) < 0) {
                using SelfFn = bool(void*, int, int*, int, const void*,
                                    const void*);
                if (!::nfs::Named<SelfFn>(&::nfs::dead::ValidateChunks_45d770)(at + 8, At<int>(at, 0x4),
                                                       used, limit, low,
                                                       high)) {
                    return false;
                }
            } else {
                *used = taken + 8 + size;
            }

            total = total + size + 8;
            at = at + At<int>(at, 0x4) + 8;
            if (reinterpret_cast<unsigned>(at) <
                reinterpret_cast<unsigned>(low)) {
                break;
            }
        }
    }

    return total == expected;
}

// 0x0047A200. Runs a point through three curves and hands back two numbers.
//
// The curves are described where they are used: five words on the stack -- how
// many points, the place of the first, the place of the last, how many steps
// there are to a unit of place, and where the values are -- and Table::GetValue
// reads that. Two of the three describe the same pair of values, -0.01 and
// 1.01, laid down once on the stack and pointed at twice; the middle one reads
// the pair inside the object at +0x08.
//
// The first curve turns the point's across into a fraction between the object's
// +0x14 and +0x10, and what the caller gets back is one *less* that fraction.
// That remainder feeds the middle curve, whose answer becomes the range of the
// third -- from its own negative to itself -- and the point's along, negated,
// is read against that.
//
// Where the original keeps a value on the coprocessor's stack it is kept at
// register width here, and where it spills it to a word it is rounded, because
// the third curve's range is built out of one of each.
void NFS_THISCALL MapPointThroughCurves_47a200(void* self, const float* point,
                                               float* across, float* rest_out) {
    unsigned pair[2];
    ::nfs::StoreWord(pair, 0x0, 0xbc23d70au);
    ::nfs::StoreWord(pair, 0x4, 0x3f8147aeu);

    using ValueFn = long double NFS_THISCALL(void*, float);

    unsigned described[5];
    ::nfs::StoreWord(described, 0x0, 2u);
    ::nfs::StoreWord(described, 0x4, LoadWord(self, 0x14));
    ::nfs::StoreWord(described, 0x8, LoadWord(self, 0x10));
    const float step = static_cast<float>(
        Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) /
        (static_cast<long double>(At<float>(self, 0x10)) - At<float>(self, 0x14)));
    ::nfs::StoreWord(described, 0xc, LoadWord(&step, 0));
    ::nfs::StoreWord(described, 0x10, reinterpret_cast<unsigned>(pair));

    const long double first =
        ::nfs::CodeAt<ValueFn>(0x006533b0u)(described, point[0]);
    const float rest = static_cast<float>(Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) - first);

    ::nfs::StoreWord(described, 0x0, 2u);
    ::nfs::StoreWord(described, 0x4, 0u);
    ::nfs::StoreWord(described, 0x8, 0x3f800000u);
    ::nfs::StoreWord(described, 0xc, 0x3f800000u);
    ::nfs::StoreWord(described, 0x10,
                     reinterpret_cast<unsigned>(
                         static_cast<unsigned char*>(self) + 8));

    const long double second = ::nfs::CodeAt<ValueFn>(0x006533b0u)(described, rest);
    const float negated = static_cast<float>(-second);
    const float shown = static_cast<float>(second);
    const float step2 =
        static_cast<float>(Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) / (second - negated));

    ::nfs::StoreWord(described, 0x0, 2u);
    ::nfs::StoreWord(described, 0x4, LoadWord(&negated, 0));
    ::nfs::StoreWord(described, 0x8, LoadWord(&shown, 0));
    ::nfs::StoreWord(described, 0xc, LoadWord(&step2, 0));
    ::nfs::StoreWord(described, 0x10, reinterpret_cast<unsigned>(pair));

    const long double third = ::nfs::CodeAt<ValueFn>(0x006533b0u)(
        described, static_cast<float>(-static_cast<long double>(point[1])));

    *rest_out = rest;
    *across = static_cast<float>(third);
}

// 0x00478170. Answers the name hash of the entry a given number of places from
// the one that carries the hash it is given.
//
// The list is the block at +0x10 -- how many at its head, the entries reached
// through 0x0045D380 from +0x04 -- and a name sits fifteen bytes into an entry.
// The search stops at the first entry whose name hashes to what was asked for;
// a hash of nought matches the first entry there is, and the step is one less
// in that case, so asking for nought and one place lands where asking for
// nought and nought would have.
//
// The step wraps around *one more* than the count, not around the count, and a
// negative landing place is walked forward by that same number until it is not
// negative before the remainder is taken. Neither is what one would write, and
// both are kept.
//
// Nothing found, an entry that is not there, or the end of the list where an
// entry was expected all answer nought.
unsigned NFS_THISCALL StepToNeighbourHash_478170(void* self, unsigned hash,
                                                 int step) {
    if (hash == 0) {
        --step;
    }

    unsigned char* const list = At<unsigned char*>(self, 0x10);
    if (list == nullptr) {
        return 0;
    }

    const int count = At<int>(list, 0x0);
    if (count <= 0) {
        return 0;
    }

    using EntryFn = unsigned char* NFS_THISCALL(void*, int);
    using HashFn = unsigned(const char*);

    unsigned char* const entries = list + 4;
    int at = 0;
    for (;;) {
        unsigned char* const entry =
            ::nfs::CodeAt<EntryFn>(0x0045d380u)(entries, at);
        if (entry != entries && entry != nullptr) {
            const unsigned found = ::nfs::Named<HashFn>(&::nfs::str::Hash)(
                reinterpret_cast<const char*>(entry + 0xf));
            if (found == hash || hash == 0) {
                break;
            }
        }
        ++at;
        if (at >= count) {
            return 0;
        }
    }

    int wrap = At<int>(list, 0x0) + 1;
    int place = at + step;
    if (wrap <= 0) {
        place = 0;
    } else {
        while (place < 0) {
            place += wrap;
        }
        place = place - place / wrap * wrap;
    }

    unsigned char* const landed =
        ::nfs::CodeAt<EntryFn>(0x0045d380u)(entries, place);
    if (landed == entries || landed == nullptr) {
        return 0;
    }
    return ::nfs::Named<HashFn>(&::nfs::str::Hash)(
        reinterpret_cast<const char*>(landed + 0xf));
}

// 0x0049F9C0. Walks the object's run of records -- how many at +0x08, forty
// eight bytes to a record on the way in, sixty four on the way out -- hands
// ten of each record's words to 0x00493FF0, and scales three of what comes
// back by the word the hand-off skipped, at +0x0C of the record.
//
// A bit map may be given: with one, only the records whose bit is set are
// touched, and the original writes that loop out twice rather than test the
// map for being there once. Both copies do the same thing and there is one
// loop here.
void NFS_THISCALL ApplyScaledEntries_49f9c0(void* self, void* source,
                                            void* target,
                                            const unsigned* chosen) {
    using MakeFn = void NFS_THISCALL(void*, unsigned, unsigned, unsigned,
                                     unsigned, unsigned, unsigned, unsigned,
                                     unsigned, unsigned, unsigned);

    const int count = At<int>(self, 0x8);
    for (int at = 0; at < count; ++at) {
        if (chosen != nullptr &&
            (chosen[at >> 5] & (1u << (at & 0x1f))) == 0) {
            continue;
        }

        unsigned char* const record =
            static_cast<unsigned char*>(source) + at * 0x30;
        unsigned char* const made =
            static_cast<unsigned char*>(target) + at * 0x40;

        ::nfs::CodeAt<MakeFn>(0x00493ff0u)(
            made, LoadWord(record, 0x0), LoadWord(record, 0x4),
            LoadWord(record, 0x8), LoadWord(record, 0x10),
            LoadWord(record, 0x14), LoadWord(record, 0x18),
            LoadWord(record, 0x1c), LoadWord(record, 0x20),
            LoadWord(record, 0x24), LoadWord(record, 0x28));

        const float scale = At<float>(record, 0xc);
        ::nfs::StoreWord(made, 0x0,
                         static_cast<float>(static_cast<long double>(scale) *
                                            At<float>(made, 0x0)));
        ::nfs::StoreWord(made, 0x10,
                         static_cast<float>(
                             static_cast<long double>(At<float>(made, 0x10)) *
                             scale));
        ::nfs::StoreWord(made, 0x20,
                         static_cast<float>(
                             static_cast<long double>(At<float>(made, 0x20)) *
                             scale));
    }
}

// 0x00418990. Pushes a point away from another: the direction between them
// made a unit long by 0x0040FE20, weighted by the square of the number the
// caller gives against the square of the distance squared, and added to what
// the first argument points at.
//
// The weight never falls below one -- the square of the number is taken
// against one and the larger kept -- so the push is at its weakest an inverse
// fourth power of the distance and never nothing at all.
//
// The distance is worked out twice, once for the direction and once from the
// unturned difference, and the second is the one that divides. That is the
// original's order and it matters: the first has been through the unit call by
// then.
void Repel_418990(float* into, const float* from, float strength,
                  const float* away_from) {
    float offset[3];
    ::nfs::StoreWord(offset, 0x0,
                     static_cast<float>(static_cast<long double>(from[0]) -
                                        away_from[0]));
    ::nfs::StoreWord(offset, 0x4,
                     static_cast<float>(static_cast<long double>(from[1]) -
                                        away_from[1]));
    ::nfs::StoreWord(offset, 0x8,
                     static_cast<float>(static_cast<long double>(from[2]) -
                                        away_from[2]));
    ::nfs::Named<float*(const float*, float*)>(
        &::nfs::math::NormaliseIntoGated)(offset, offset);

    const long double across = static_cast<long double>(from[0]) - away_from[0];
    const long double up = static_cast<long double>(from[1]) - away_from[1];
    const long double along = static_cast<long double>(from[2]) - away_from[2];
    const float squared =
        static_cast<float>(across * across + up * up + along * along);

    long double weight = static_cast<long double>(strength) * strength;
    if (!(weight > Constant(NFS_AT_INT(sharedUnitAndBaseInterface)))) {
        weight = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }

    const long double part =
        static_cast<long double>(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) / squared;
    const long double share = weight * (part * part);

    into[0] = static_cast<float>(
        static_cast<long double>(offset[0]) * share + into[0]);
    into[1] = static_cast<float>(
        static_cast<long double>(offset[1]) * share + into[1]);
    into[2] = static_cast<float>(
        static_cast<long double>(offset[2]) * share + into[2]);
}

// 0x004628B0. The angle of a point about the origin, a whole turn to sixty
// five thousand five hundred and thirty six.
//
// Which side of each axis the point lies decides the quarter, and the quarter
// is kept as a number of its own: nought, one for a point left of the axis,
// and both of those turned by three when the point is below it. What is left
// is an angle inside the first quarter, and it is taken from whichever of the
// two lengths is the shorter -- the arc sine of the short side against the
// distance, which is the arc cosine of the long one, and 0x0045DD10 answers
// both from the same table.
//
// A point closer to the origin than a ten thousandth answers along the axis,
// and so does an exact nought on the side being divided by, which is the
// division the body will not do.
//
// The answer is the whole of eax: three of the four ways out write it whole,
// and the fourth writes only `mov ax,[esp+0x1c]`, over the arc sine's answer
// still in eax -- so the high half there is the arc sine's.
int ArcTangent2_4628b0(float across, float up) {
    int quarter = 0;
    if (across < Constant(NFS_AT_INT(sharedFloatZero))) {
        quarter = 1;
    }
    if (up < Constant(NFS_AT_INT(sharedFloatZero))) {
        quarter ^= 3;
    }

    const float tall = __builtin_fabsf(up);
    const float wide = __builtin_fabsf(across);
    const long double reach = static_cast<long double>(across) * across +
                              static_cast<long double>(up) * up;
    const float kept = static_cast<float>(reach);

    float part = Constant(NFS_AT_INT(sharedFloatZero));
    int angle;
    int arc;
    if (tall < wide) {
        if (reach > Constant(NFS_AT_INT(sharedGeometryEpsilon)) && up != Constant(NFS_AT_INT(sharedFloatZero))) {
            part = static_cast<float>(tall / SquareRoot(kept));
        }
        arc = ::nfs::Named<int(float)>(&::nfs::math::ArcSine_45dd10)(part);
        angle = arc;
    } else {
        if (reach > Constant(NFS_AT_INT(sharedGeometryEpsilon)) &&
            across != Constant(NFS_AT_INT(sharedFloatZero))) {
            part = static_cast<float>(wide / SquareRoot(kept));
        }
        arc = ::nfs::Named<int(float)>(&::nfs::math::ArcSine_45dd10)(part);
        angle = 0x4000 - arc;
    }

    if (quarter == 0) {
        return static_cast<int>((static_cast<unsigned>(arc) & 0xffff0000u) |
                                (static_cast<unsigned>(angle) & 0xffffu));
    }
    if (quarter == 3) {
        return 0x10000 - angle;
    }
    if (quarter == 1) {
        return 0x8000 - angle;
    }
    return angle + 0x8000;
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x004628b0, nfs::dead::ArcTangent2_4628b0);
NFS_DIAGNOSTIC_CODE(0x004628b0, nfs::dead::ArcTangent2_4628b0);
NFS_BIND_CODE(0x00418990, nfs::dead::Repel_418990);
NFS_DIAGNOSTIC_CODE(0x00418990, nfs::dead::Repel_418990);
NFS_BIND_CODE(0x0049f9c0, nfs::dead::ApplyScaledEntries_49f9c0);
NFS_DIAGNOSTIC_CODE(0x0049f9c0, nfs::dead::ApplyScaledEntries_49f9c0);
NFS_BIND_CODE(0x00478170, nfs::dead::StepToNeighbourHash_478170);
NFS_DIAGNOSTIC_CODE(0x00478170, nfs::dead::StepToNeighbourHash_478170);
NFS_BIND_CODE(0x0045d770, nfs::dead::ValidateChunks_45d770);
NFS_DIAGNOSTIC_CODE(0x0045d770, nfs::dead::ValidateChunks_45d770);
NFS_BIND_CODE(0x0047a200, nfs::dead::MapPointThroughCurves_47a200);
NFS_DIAGNOSTIC_CODE(0x0047a200, nfs::dead::MapPointThroughCurves_47a200);
NFS_BIND_CODE(0x00462540, nfs::dead::ConstructNamedNode_462540);
NFS_DIAGNOSTIC_CODE(0x00462540, nfs::dead::ConstructNamedNode_462540);
NFS_BIND_CODE(0x004a9280, nfs::dead::ScaleMatrix_4a9280);
NFS_DIAGNOSTIC_CODE(0x004a9280, nfs::dead::ScaleMatrix_4a9280);
NFS_BIND_CODE(0x004a9390, nfs::dead::MoveMatrix_4a9390);
NFS_DIAGNOSTIC_CODE(0x004a9390, nfs::dead::MoveMatrix_4a9390);
NFS_BIND_CODE(0x004a0f60, nfs::dead::FindNamedEntry_4a0f60);
NFS_DIAGNOSTIC_CODE(0x004a0f60, nfs::dead::FindNamedEntry_4a0f60);
NFS_BIND_CODE(0x0049e2e0, nfs::dead::MarkLineageBits_49e2e0);
NFS_DIAGNOSTIC_CODE(0x0049e2e0, nfs::dead::MarkLineageBits_49e2e0);
NFS_BIND_CODE(0x0049e390, nfs::dead::MapBitsUpward_49e390);
NFS_DIAGNOSTIC_CODE(0x0049e390, nfs::dead::MapBitsUpward_49e390);
NFS_BIND_CODE(0x0049e4a0, nfs::dead::MapBitsUpwardKeeping_49e4a0);
NFS_DIAGNOSTIC_CODE(0x0049e4a0, nfs::dead::MapBitsUpwardKeeping_49e4a0);

NFS_BIND_CODE(0x004625e0, nfs::dead::NamedRegistryNodeDefaultSlot3);
NFS_DIAGNOSTIC_CODE(0x004625e0, nfs::dead::NamedRegistryNodeDefaultSlot3);
