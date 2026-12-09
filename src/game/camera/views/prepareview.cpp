#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/camera/controllers/ice_manager.h"
#include "core/original_data/shared/objects.h"
#include <cstdint>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep29 {
}  // namespace nfs::sweep29



namespace nfs::camera {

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

}  // namespace

// 0x0046D0A0. Whether two entries of two records are the same entry: the
// three bytes that label them are equal, and the six floats that place them
// are equal to within the tolerance at 0x00890D60.
//
// The floats sit in two runs of three, at +0x1C and at +0x34, each indexed by
// a twelve-byte stride -- so the arguments are a record and the number of an
// entry inside it, twice over. The difference is made positive by comparing it
// against zero and flipping it rather than by `fabs`, and the answer is no as
// soon as one pair is too far apart.
bool EntriesMatch_46d0a0(const void* first, int first_index,
                         const void* second, int second_index) {
    if (At<unsigned char>(first, 0x0) != At<unsigned char>(second, 0x0)) {
        return false;
    }
    if (At<unsigned char>(first, 0x4) != At<unsigned char>(second, 0x4)) {
        return false;
    }
    if (At<unsigned char>(first, 0x5) != At<unsigned char>(second, 0x5)) {
        return false;
    }

    const unsigned first_at = static_cast<unsigned>(first_index) * 12u;
    const unsigned second_at = static_cast<unsigned>(second_index) * 12u;

    for (unsigned step = 0; step < 3u; ++step) {
        const unsigned offset = step * 4u;

        float place = At<float>(first, 0x1c + first_at + offset) -
                      At<float>(second, 0x1c + second_at + offset);
        if (place < Constant(NFS_AT_INT(sharedFloatZero))) {
            place = -place;
        }
        if (place > Constant(NFS_AT_INT(earlySharedFloat0p001))) {
            return false;
        }

        float extent = At<float>(first, 0x34 + first_at + offset) -
                       At<float>(second, 0x34 + second_at + offset);
        if (extent < Constant(NFS_AT_INT(sharedFloatZero))) {
            extent = -extent;
        }
        if (extent > Constant(NFS_AT_INT(earlySharedFloat0p001))) {
            return false;
        }
    }

    return true;
}
// 0x0046DD10 and 0x0046DDD0. Twins over two neighbouring slots: the first
// reads the flag byte at +0x02 of the record at +0xC4 and works on the track at
// +0x84, the second reads the byte at +0x03 and works on the track at +0x88.
// Nothing else differs between them, which is why they are written out twice
// rather than shared -- one address, one body, and no template argument in a
// name a replacement carries.
//
// With the flag set the work is somebody else's: the track goes to 0x0046C230
// with the same two arguments this was given. With it clear the body does the
// work itself over three rows of forty-four bytes each. It scales the first
// number of every row by one minus the fraction and writes those three into
// the caller's block; it gathers the third number of every row, plus a zero,
// into four words on the stack; and it hands the block, itself again, and
// those four words to 0x0045F640, which finishes the blend in place.
//
// One value is scaled at register width and two at storage width: the original
// keeps `1 - t` on the stack of the coprocessor for the first multiply and
// spills it to a single for the other two. Written the same way here, because
// the two are not always the same number.
void NFS_THISCALL SampleSlot84_46dd10(void* self, float* result, float t) {
    // Capture true formal addresses before scratch allocation. Raw reads stay
    // at their original points, including time before the first output store.
    float* const* incomingResult;
    const float* incomingTime;
    asm volatile("leal %2, %0\n\t"
                 "leal %3, %1"
                 : "=&r"(incomingResult), "=&r"(incomingTime)
                 : "m"(result), "m"(t) : "memory");
    // Used B-relative words: rest +0C, vector +10..1C, captured Z +28.
    // The layout models these words; it does not claim original frame identity.
    alignas(16) unsigned scratch[12];
    void* object = self;
    unsigned* slots = scratch;
    float* const* resultWord = incomingResult;
    const float* timeWord = incomingTime;
    asm volatile(
        "movl 0xc4(%%ecx), %%eax\n\t"
        "testl %%eax, %%eax\n\t"
        "je .Lsample_46dd43_%=\n\t"
        "movb 0x2(%%eax), %%dl\n\t"
        "testb %%dl, %%dl\n\t"
        "je .Lsample_46dd43_%=\n\t"
        "movl (%%edi), %%eax\n\t"
        "movl (%%esi), %%edx\n\t"
        "movl 0x84(%%ecx), %%ecx\n\t"
        "pushl %%eax\n\t"
        "pushl %%edx\n\t"
        "call " NFS_ASM_CODE(4637232) "\n\t"
        "jmp .Lsample_done_%=\n\t"
        ".Lsample_46dd43_%=:\n\t"
        "movl 0x84(%%ecx), %%eax\n\t"
        "movl $0x0, 0x10(%%ebx)\n\t"
        "movl $0x0, 0x14(%%ebx)\n\t"
        "movl $0x0, 0x18(%%ebx)\n\t"
        "movl $0x0, 0x1c(%%ebx)\n\t"
        "flds (%%eax)\n\t"
        "flds 0x2c(%%eax)\n\t"
        "movl 0x58(%%eax), %%ecx\n\t"
        "movl 0x8(%%eax), %%edx\n\t"
        "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "fsubs (%%edi)\n\t"
        "movl %%ecx, 0x28(%%ebx)\n\t"
        "movl %%edx, 0x10(%%ebx)\n\t"
        "movl 0x34(%%eax), %%ecx\n\t"
        "fsts 0xc(%%ebx)\n\t"
        "movl %%ecx, 0x14(%%ebx)\n\t"
        "movl 0x60(%%eax), %%edx\n\t"
        "fmul %%st(2), %%st\n\t"
        "movl (%%esi), %%eax\n\t"
        "movl (%%edi), %%ecx\n\t"
        "fstps (%%eax)\n\t"
        "pushl %%ecx\n\t"
        "movl %%edx, 0x18(%%ebx)\n\t"
        "fmuls 0xc(%%ebx)\n\t"
        "leal 0x10(%%ebx), %%edx\n\t"
        "pushl %%edx\n\t"
        "pushl %%eax\n\t"
        "fstps 0x4(%%eax)\n\t"
        "pushl %%eax\n\t"
        "fstp %%st(0)\n\t"
        "flds 0x28(%%ebx)\n\t"
        "fmuls 0xc(%%ebx)\n\t"
        "fstps 0x8(%%eax)\n\t"
        "call " NFS_ASM_CODE(4585024) "\n\t"
        "addl $16, %%esp\n\t"
        ".Lsample_done_%=:\n\t"
        : "+c"(object), "+b"(slots), "+S"(resultWord), "+D"(timeWord)
        :
        : "eax", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void NFS_THISCALL SampleSlot88_46ddd0(void* self, float* result, float t) {
    // Capture true formal addresses before scratch allocation. Raw reads stay
    // at their original points, including time before the first output store.
    float* const* incomingResult;
    const float* incomingTime;
    asm volatile("leal %2, %0\n\t"
                 "leal %3, %1"
                 : "=&r"(incomingResult), "=&r"(incomingTime)
                 : "m"(result), "m"(t) : "memory");
    // Used B-relative words: rest +0C, vector +10..1C, captured Z +28.
    // The layout models these words; it does not claim original frame identity.
    alignas(16) unsigned scratch[12];
    void* object = self;
    unsigned* slots = scratch;
    float* const* resultWord = incomingResult;
    const float* timeWord = incomingTime;
    asm volatile(
        "movl 0xc4(%%ecx), %%eax\n\t"
        "testl %%eax, %%eax\n\t"
        "je .Lsample_46de03_%=\n\t"
        "movb 0x3(%%eax), %%dl\n\t"
        "testb %%dl, %%dl\n\t"
        "je .Lsample_46de03_%=\n\t"
        "movl (%%edi), %%eax\n\t"
        "movl (%%esi), %%edx\n\t"
        "movl 0x88(%%ecx), %%ecx\n\t"
        "pushl %%eax\n\t"
        "pushl %%edx\n\t"
        "call " NFS_ASM_CODE(4637232) "\n\t"
        "jmp .Lsample_done_%=\n\t"
        ".Lsample_46de03_%=:\n\t"
        "movl 0x88(%%ecx), %%eax\n\t"
        "movl $0x0, 0x10(%%ebx)\n\t"
        "movl $0x0, 0x14(%%ebx)\n\t"
        "movl $0x0, 0x18(%%ebx)\n\t"
        "movl $0x0, 0x1c(%%ebx)\n\t"
        "flds (%%eax)\n\t"
        "flds 0x2c(%%eax)\n\t"
        "movl 0x58(%%eax), %%ecx\n\t"
        "movl 0x8(%%eax), %%edx\n\t"
        "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "fsubs (%%edi)\n\t"
        "movl %%ecx, 0x28(%%ebx)\n\t"
        "movl %%edx, 0x10(%%ebx)\n\t"
        "movl 0x34(%%eax), %%ecx\n\t"
        "fsts 0xc(%%ebx)\n\t"
        "movl %%ecx, 0x14(%%ebx)\n\t"
        "movl 0x60(%%eax), %%edx\n\t"
        "fmul %%st(2), %%st\n\t"
        "movl (%%esi), %%eax\n\t"
        "movl (%%edi), %%ecx\n\t"
        "fstps (%%eax)\n\t"
        "pushl %%ecx\n\t"
        "movl %%edx, 0x18(%%ebx)\n\t"
        "fmuls 0xc(%%ebx)\n\t"
        "leal 0x10(%%ebx), %%edx\n\t"
        "pushl %%edx\n\t"
        "pushl %%eax\n\t"
        "fstps 0x4(%%eax)\n\t"
        "pushl %%eax\n\t"
        "fstp %%st(0)\n\t"
        "flds 0x28(%%ebx)\n\t"
        "fmuls 0xc(%%ebx)\n\t"
        "fstps 0x8(%%eax)\n\t"
        "call " NFS_ASM_CODE(4585024) "\n\t"
        "addl $16, %%esp\n\t"
        ".Lsample_done_%=:\n\t"
        : "+c"(object), "+b"(slots), "+S"(resultWord), "+D"(timeWord)
        :
        : "eax", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// 0x004787C0. Walks a block of records and hangs every curve in it off the
// slot that its thing belongs to.
//
// The block opens with a word that names the kind -- read as a number four
// above the top of the range, so the four kinds are the four values that land
// at nought through three once 0x7FFC4E00 is added, and anything else is a
// fourth kind of its own -- and a length at +0x04. The records follow at +0x08
// and each carries its own length at +0x04, so the walk steps by what it reads
// rather than by a stride.
//
// Inside a record are a thing at +0x08, a count at +0x0C, and that many curves
// from +0x10 on. The curves are not a stride apart either: each is 0x28 plus
// 0x84 for every entry it holds, counted by the half word at +0x14 -- the same
// shape 0x0047B150 reads. Each is threaded onto the ring hanging off the slot
// at +0x0C and +0x10, its owner written into it at +0x08, and the slot's count
// raised.
namespace {
bool HasValidCurveRecords(const void* block) {
    if (block == nullptr) {
        return false;
    }
    const uintptr_t address = reinterpret_cast<uintptr_t>(block);
    const uintptr_t last = ~uintptr_t{0};
    if (address > last - 8u) {
        return false;
    }
    unsigned remaining = LoadWord(block, 4);
    if (remaining > last - address - 8u) {
        return false;
    }
    const bool known_kind = LoadWord(block, 0) + 0x7ffc4e00u <= 3u;
    const auto* record = static_cast<const unsigned char*>(block) + 8;
    while (remaining != 0u) {
        if (remaining < 8u) {
            return false;
        }
        const unsigned bytes = LoadWord(record, 4);
        const unsigned minimum = known_kind ? 8u : 4u;
        if (bytes < minimum || bytes > remaining - 8u) {
            return false;
        }
        // Unknown kinds cannot acquire a slot and skip their curves.
        if (known_kind) {
            int count;
            __builtin_memcpy(&count, record + 0xC, sizeof(count));
            unsigned curve_bytes = bytes - 8u;
            if (count < 0 || static_cast<unsigned>(count) > curve_bytes / 0x28u) {
                return false;
            }
            const unsigned char* curve = record + 0x10;
            for (int index = 0; index < count; ++index) {
                if (curve_bytes < 0x28u) {
                    return false;
                }
                short entries;
                __builtin_memcpy(&entries, curve + 0x14, sizeof(entries));
                if (entries < 0) {
                    return false;
                }
                const unsigned extra = static_cast<unsigned>(entries) * 0x84u;
                if (extra > curve_bytes - 0x28u) {
                    return false;
                }
                const unsigned size = 0x28u + extra;
                curve += size;
                curve_bytes -= size;
            }
        }
        const unsigned size = 8u + bytes;
        record += size;
        remaining -= size;
    }
    return true;
}
}  // namespace

void NFS_THISCALL LinkCurveRecords_4787c0(void* self, void* block) {
    if (!HasValidCurveRecords(block)) {
        return;
    }
    unsigned kind = 4;
    const unsigned named = At<unsigned>(block, 0x0) + 0x7ffc4e00u;
    if (named <= 3u) {
        kind = named;
    }

    unsigned char* const start = static_cast<unsigned char*>(block);
    unsigned char* at = start + 8;
    if (at == start + At<unsigned>(block, 0x4) + 8) {
        return;
    }

    do {
        void* const item = At<void*>(at, 0x8);
        void* const slot =
            ::nfs::Named<void* NFS_THISCALL(void*, unsigned, void*)>(&::nfs::camera::FindOrAddSlot_4786e0)(self, kind, item);
        if (slot != nullptr) {
            int left = At<int>(at, 0xc);
            if (left > 0) {
                unsigned char* const ring =
                    static_cast<unsigned char*>(slot) + 0xc;
                unsigned char* curve = at + 0x10;
                do {
                    At<void*>(curve, 0x8) = slot;
                    unsigned char* const first = At<unsigned char*>(ring, 0x4);
                    At<unsigned char*>(first, 0x0) = curve;
                    At<unsigned char*>(ring, 0x4) = curve;
                    At<unsigned char*>(curve, 0x4) = first;
                    At<unsigned char*>(curve, 0x0) = ring;
                    At<int>(slot, 0x8) = At<int>(slot, 0x8) + 1;
                    curve = curve + At<short>(curve, 0x14) * 0x84 + 0x28;
                    --left;
                } while (left != 0);
            }
        }
        at = at + At<unsigned>(at, 0x4) + 8;
    } while (at != start + At<unsigned>(block, 0x4) + 8);
}


}  // namespace nfs::camera

NFS_BIND_CODE(0x004787c0, nfs::camera::LinkCurveRecords_4787c0);
NFS_DIAGNOSTIC_CODE(0x004787c0, nfs::camera::LinkCurveRecords_4787c0);
NFS_BIND_CODE(0x0046dd10, nfs::camera::SampleSlot84_46dd10);
NFS_DIAGNOSTIC_CODE(0x0046dd10, nfs::camera::SampleSlot84_46dd10);
NFS_BIND_CODE(0x0046ddd0, nfs::camera::SampleSlot88_46ddd0);
NFS_DIAGNOSTIC_CODE(0x0046ddd0, nfs::camera::SampleSlot88_46ddd0);
NFS_BIND_CODE(0x0046d0a0, nfs::camera::EntriesMatch_46d0a0);
NFS_DIAGNOSTIC_CODE(0x0046d0a0, nfs::camera::EntriesMatch_46d0a0);
