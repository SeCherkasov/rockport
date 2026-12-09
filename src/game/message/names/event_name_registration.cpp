#include "game/anim/resources/animation_library_allocators.h"
#include "game/message/names/name_registry.h"
#include "game/string/byte_string.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using AllocateFn = void*(unsigned bytes, const char* tag);
using ReleaseFn = void(void* block, unsigned bytes);

// 4A2DD9..4A2E10 retains the first two allocation words until both
// arrays have been published. Capacity and the allocator cell are read late.
void __attribute__((naked, noipa)) AllocateRuns(
    NameRegistry*, NfsCodePtr* /*allocatorSlot*/, const char* /*mappingTag*/,
    const char* /*namesTag*/) {
    asm volatile("pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "movl 8(%%esp),%%ebx\n\tmovl 16(%%esp),%%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "movl 16(%%ebx),%%ecx\n\tshll $3,%%ecx\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "movl 20(%%esp),%%eax\n\tcall *(%%eax)\n\t"
                 "movl 16(%%ebx),%%ecx\n\tshll $2,%%ecx\n\t"
                 "pushl 28(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "movl %%eax,8(%%ebx)\n\tmovl 28(%%esp),%%edx\n\tcall *(%%edx)\n\t"
                 "movl %%eax,12(%%ebx)\n\taddl $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
                 "popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : : "memory");
}

// 0x007C6610, str::bytes::FindSubstring.

const char* const kEventDot = reinterpret_cast<const char*>(NFS_AT(rdata_00896030));
const char* const kCsisEventDot = reinterpret_cast<const char*>(NFS_AT(rdata_00896024));
const char* const kNameTag = reinterpret_cast<const char*>(NFS_AT(rdata_00896018));
const char* const kMappingTag = reinterpret_cast<const char*>(NFS_AT(rdata_00896008));
const char* const kNamesTag = reinterpret_cast<const char*>(NFS_AT(rdata_00895FFC));

// The walk MSVC expands inline for the length: one byte at a time, and the
// answer is the difference of two cursors with the terminator counted in.
unsigned LengthWithTerminator(const char* text) {
    const char* cursor = text;
    while (*cursor != '\0') {
        ++cursor;
    }
    return static_cast<unsigned>(cursor - text) + 1u;
}

void CopyText(char* destination, const char* source) {
    for (;;) {
        const char c = *source;
        *destination = c;
        ++source;
        ++destination;
        if (c == '\0') {
            return;
        }
    }
}

unsigned* Pairs(NameRegistry* self) { return reinterpret_cast<unsigned*>(self->mappings); }
unsigned* Names(NameRegistry* self) { return reinterpret_cast<unsigned*>(self->names); }

}  // namespace

unsigned NameRegistry::RegisterHeld(NameRegistry* self, EventNameArguments& arguments, unsigned incomingEax) {
    const char* const name = reinterpret_cast<const char*>(arguments.nameOrPlace);
    unsigned result = incomingEax;
    if (name == nullptr) {
        return result & 0xffffff00u;
    }

    unsigned skip;
    if ((result = reinterpret_cast<unsigned>(::nfs::str::bytes::FindSubstring(name, kEventDot))) == reinterpret_cast<unsigned>(name)) {
        skip = 6u;
    } else if ((result = reinterpret_cast<unsigned>(::nfs::str::bytes::FindSubstring(name, kCsisEventDot))) == reinterpret_cast<unsigned>(name)) {
        skip = 0xau;
    } else {
        return result & 0xffffff00u;
    }
    const char* const bare = name + skip;

    const int found = static_cast<int>(Find(self, bare, reinterpret_cast<volatile int*>(&arguments.nameOrPlace)));
    *arguments.answer = found;
    if (found >= 0) {
        return (static_cast<unsigned>(found) & 0xffffff00u) | 1u;
    }

    const int count = self->count;
    const int room = self->capacity;

    if (count + 1 < room) {
        const int place = static_cast<int>(arguments.nameOrPlace);
        // There is room: the pairs at and above the place move up one. The
        // walk still takes its step at nought, where there is nothing above to
        // move, which is why the copy carries its own test.
        for (int cursor = count; cursor >= place; --cursor) {
            if (cursor > 0) {
                unsigned* const pairs = Pairs(self);
                pairs[cursor * 2] = pairs[cursor * 2 - 2];
                pairs[cursor * 2 + 1] = pairs[cursor * 2 - 1];
            }
        }

        Pairs(self)[place * 2] = reinterpret_cast<unsigned>(
            ::nfs::anim::ReadAnimationAllocator<AllocateFn>()(LengthWithTerminator(bare),
                                             kNameTag));
        CopyText(reinterpret_cast<char*>(Pairs(self)[place * 2]), bare);

        Names(self)[self->count] = Pairs(self)[place * 2];
        Pairs(self)[place * 2 + 1] = self->count;
    } else {
        unsigned* const oldPairs = Pairs(self);
        unsigned* const oldNames = Names(self);

        self->capacity = static_cast<int>(static_cast<unsigned>(room) + static_cast<unsigned>(self->growth));
        AllocateRuns(self, &::nfs::anim::AnimationAllocationSlot(),
                     kMappingTag, kNamesTag);
        const int place = static_cast<int>(arguments.nameOrPlace);

        // The pairs at and above the place land one slot higher, the ones
        // below it keep their slot, and both walks run downwards the way the
        // original writes them.
        for (int cursor = self->count; cursor >= place; --cursor) {
            if (cursor > 0) {
                unsigned* const pairs = Pairs(self);
                pairs[cursor * 2] = oldPairs[cursor * 2 - 2];
                pairs[cursor * 2 + 1] = oldPairs[cursor * 2 - 1];
            }
        }
        if (place - 1 >= 0) {
            int cursor = place - 1;
            do {
                --cursor;
                unsigned* const pairs = Pairs(self);
                pairs[cursor * 2 + 2] = oldPairs[cursor * 2 + 2];
                pairs[cursor * 2 + 3] = oldPairs[cursor * 2 + 3];
            } while (cursor >= 0);
        }

        Pairs(self)[place * 2] = reinterpret_cast<unsigned>(
            ::nfs::anim::ReadAnimationAllocator<AllocateFn>()(LengthWithTerminator(bare),
                                             kNameTag));
        CopyText(reinterpret_cast<char*>(Pairs(self)[place * 2]), bare);

        Names(self)[self->count] = Pairs(self)[place * 2];
        ::nfs::CopyBlock(Names(self), oldNames,
                         static_cast<unsigned>(self->count) *
                             4u);
        Pairs(self)[place * 2 + 1] = self->count;

        if (oldPairs != nullptr) {
            ::nfs::anim::ReadAnimationReleaser<ReleaseFn>()(oldPairs,
                                            static_cast<unsigned>(room) * 8u);
        }
        if (oldNames != nullptr) {
            ::nfs::anim::ReadAnimationReleaser<ReleaseFn>()(oldNames,
                                            static_cast<unsigned>(room) * 4u);
        }
    }

    self->count =
        static_cast<unsigned short>(self->count + 1);
    int* const answer = arguments.answer;
    *answer = static_cast<int>(self->count) - 1;
    return (reinterpret_cast<unsigned>(answer) & 0xffffff00u) | 1u;
}

}  // namespace nfs::message
