#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "platform/debug_break.h"
#include "platform/runtime_cleanup.h"

namespace nfs::message {
unsigned* RBComplexParams_TypeName(unsigned*);
}
namespace nfs::car::body_creation {
using Word = unsigned __attribute__((may_alias));

template <class T>
T Read(const void* object, unsigned displacement) {
    return *reinterpret_cast<const volatile T*>(reinterpret_cast<unsigned>(object) + displacement);
}

// The factory preserves the physical 0x38-byte record, including the untouched
// word 0C and padding bytes 2D..2F. The existing base constructor owns its use.
struct BodyParameters {
    volatile unsigned unk_00, unk_04, unk_08, unk_0c;
    volatile unsigned unk_10, unk_14, unk_18, unk_1c;
    volatile unsigned unk_20, unk_24, unk_28;
    volatile unsigned char unk_2c;
    unsigned char padding_2d[3];
    volatile unsigned unk_30, unk_34;

    void CopyFrom(const void* parameters) {
        const unsigned first = Read<Word>(parameters, 0);
        const unsigned second = Read<Word>(parameters, 4);
        unk_00 = first;
        const unsigned third = Read<Word>(parameters, 8);
        unk_04 = second;
        const unsigned fourth = Read<Word>(parameters, 0x10);
        unk_08 = third;
        const unsigned fifth = Read<Word>(parameters, 0x14);
        unk_10 = fourth;
        const unsigned sixth = Read<Word>(parameters, 0x18);
        unk_14 = fifth;
        const unsigned seventh = Read<Word>(parameters, 0x1c);
        unk_18 = sixth;
        const unsigned eighth = Read<Word>(parameters, 0x20);
        unk_1c = seventh;
        const unsigned ninth = Read<Word>(parameters, 0x24);
        unk_20 = eighth;
        const unsigned tenth = Read<Word>(parameters, 0x28);
        unk_24 = ninth;
        const unsigned char byte = Read<unsigned char>(parameters, 0x2c);
        unk_28 = tenth;
        const unsigned eleventh = Read<Word>(parameters, 0x30);
        const unsigned twelfth = Read<Word>(parameters, 0x34);
        unk_2c = byte;
        unk_30 = eleventh;
        unk_34 = twelfth;
    }
};
static_assert(sizeof(BodyParameters) == 0x38);
static_assert(offsetof(BodyParameters, unk_2c) == 0x2c);
static_assert(offsetof(BodyParameters, unk_30) == 0x30);

template <class Owner>
struct BodyCreation {
    volatile unsigned* const originalWord;
    void** const source;
    void* result = nullptr;
    volatile bool allocationCredit = false;

    const void* ReadParameters() {
        const void* record = reinterpret_cast<const void*>(Read<Word>(source, 0));
        message::RBComplexParams_TypeName(const_cast<unsigned*>(originalWord));
        if (Read<Word>(record, 4) != 0xa6b47facu) {
            record = nullptr;
        } else {
            unsigned recordName = Read<Word>(record, 0);
            asm volatile("" : "+r"(recordName) : : "memory");
            if (recordName != *originalWord) {
                ::nfs::platform::BreakIntoDebugger();
                record = nullptr;
            }
        }
        // A rejected record still reaches the native read at address 8.
        return reinterpret_cast<const void*>(Read<Word>(record, 8));
    }
    static void Build(void* payload) {
        auto& state = *static_cast<BodyCreation*>(payload);
        BodyParameters parameters;
        parameters.CopyFrom(state.ReadParameters());
        void* allocation = memory::FastMemAlloc(memory::kFastMem, sizeof(Owner), nullptr);
        *state.originalWord = reinterpret_cast<unsigned>(allocation);
        asm volatile("" : "+r"(allocation) : : "memory");
        state.allocationCredit = true;
        if (allocation != nullptr) {
            state.result = Owner::ConstructEntry(allocation, state.source, &parameters);
        }
        state.allocationCredit = false;
    }
    static void Release(void* payload) {
        auto& state = *static_cast<BodyCreation*>(payload);
        if (state.allocationCredit) {
            state.allocationCredit = false;
            memory::FastMem::ReleaseBlock(reinterpret_cast<void*>(*state.originalWord), sizeof(Owner));
        }
    }
};

// Entry fronts retain the original physical caller word; the shared stages
// never replace it with a copy, including during native unwind.
template <class Owner>
void* Create(volatile unsigned* originalWord) {
    void** const source = reinterpret_cast<void**>(*originalWord);
    BodyCreation<Owner> creation{originalWord, source};
    platform::RunWithRuntimeCleanup(BodyCreation<Owner>::Build, BodyCreation<Owner>::Release, &creation);
    return creation.result;
}
}  // namespace nfs::car::body_creation
