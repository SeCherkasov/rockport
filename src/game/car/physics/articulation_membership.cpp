#include "game/car/physics/articulation_binding.h"
#include "core/hook.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
static_assert(sizeof(void*) == sizeof(Word));
static_assert(offsetof(ArticulationBinding, registryLink) == 4);
static_assert(offsetof(ArticulationBinding, first) +
              offsetof(ArticulationAnchor, body) == 0x1c);
static_assert(offsetof(ArticulationBinding, second) +
              offsetof(ArticulationAnchor, body) == 0x34);

unsigned WithAnswer(ArticulationBinding* binding, bool answer) {
    // Native changes only AL; EAX still carries the current node or sentinel.
    return (reinterpret_cast<unsigned>(binding) & 0xffffff00u) |
           static_cast<unsigned>(answer);
}
} // namespace

struct ArticulationRegistry::Membership {
    ArticulationBinding* current;
    ArticulationBinding* end;
    void* wanted;

    void CaptureHeadAndWanted(const volatile Word* actual) {
        // 48AEE0..48AEF9: convert the first link before reading original S4.
        // First/End retain the accepted nullable-link conversion and named
        // sentinel address subtraction; no extra null-node policy is added.
        current = First();
        asm volatile("" : "+r"(current) : : "memory");
        wanted = reinterpret_cast<void*>(*actual);
        asm volatile("" : "+r"(wanted) : : "memory");
        end = End();
    }

    bool CurrentMatches() const {
        // The first match must skip the second volatile body read.
        if (current->first.body == wanted) return true;
        return current->second.body == wanted;
    }

    unsigned Scan() {
        while (current != end) {
            if (CurrentMatches()) return WithAnswer(current, true);
            current = Next(current);
        }
        return WithAnswer(current, false);
    }
};

struct ArticulationMembershipEntries {
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned Pair(const volatile Word* actual) {
        ArticulationBinding* current = ArticulationRegistry::First();
        asm volatile("" : "+r"(current) : : "memory");
        void* const first = reinterpret_cast<void*>(actual[0]);
        void* const second = reinterpret_cast<void*>(actual[1]);
        ArticulationBinding* const end = ArticulationRegistry::End();
        while (current != end) {
            void* const heldFirst = current->first.body;
            if (first == heldFirst || first == current->second.body) {
                if (second == heldFirst || second == current->second.body)
                    return WithAnswer(current, true);
            }
            current = ArticulationRegistry::Next(current);
        }
        return WithAnswer(current, false);
    }

    __attribute__((noipa, force_align_arg_pointer))
    static unsigned Run(const volatile Word* actual) {
        ArticulationRegistry::Membership state;
        state.CaptureHeadAndWanted(actual);
        return state.Scan();
    }
};

// The raw cdecl1 front keeps original S4 borrowed until the head is converted,
// and returns the helper's complete EAX, with a canonical bool in AL.
__attribute__((naked)) bool ArticulationRegistry::IsJoined(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %c[run]\n\taddl $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret"
                 : : [run] "i"(&ArticulationMembershipEntries::Run) : "memory");
}

// The pair query holds both original keys after the nullable first-link
// conversion and preserves the native node/sentinel upper EAX bits.
__attribute__((naked, noipa)) bool ArticulationRegistry::ContainsPair(void*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: [body] "i"(&ArticulationMembershipEntries::Pair) : "memory");
}
} // namespace nfs::car

NFS_BIND_CODE(0x0048aee0, nfs::car::ArticulationRegistry::IsJoined);
NFS_DIAGNOSTIC_CODE(0x0048aee0, nfs::car::ArticulationRegistry::IsJoined);
NFS_BIND_CODE(0x0048ae80, nfs::car::ArticulationRegistry::ContainsPair);
NFS_DIAGNOSTIC_CODE(0x0048ae80, nfs::car::ArticulationRegistry::ContainsPair);
