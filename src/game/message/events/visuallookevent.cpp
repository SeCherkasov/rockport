#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/render/postprocess/visual_treatment.h"
#include "game/message/events/visual_look_event.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/lua/state/value_stack.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/message/events/arena.h"
#include "platform/runtime_cleanup.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
void* Find_502820(unsigned key);
}

namespace nfs::message {
namespace {

using RawWord = unsigned __attribute__((may_alias));

volatile RawWord& WordAt(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile RawWord*>(
        reinterpret_cast<unsigned>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    auto* place = reinterpret_cast<volatile T*>(address);
    __asm__("" : "+r"(place));
    return *place;
}

// The native carry is cdecl with one stack word; its broader contract is opaque.
using CarryFn = void(unsigned value);

constexpr auto kVtable = NFS_DATA_LOCATION(rdata_008A70B4, 0x10);
constexpr unsigned kMaterialKey = 0x93c0eaf6u;
constexpr auto kMaterial = NFS_DATA_LOCATION(bss_00915FF8);
constexpr auto kFirstKept = NFS_DATA_LOCATION(bss_009204B0);
constexpr auto kFirstHeld = NFS_DATA_LOCATION(bss_009204B4);
constexpr auto kSecondKept = NFS_DATA_LOCATION(bss_009204A8);
constexpr auto kSecondHeld = NFS_DATA_LOCATION(bss_009204AC);
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);
constexpr auto kTwo = NFS_DATA_LOCATION(earlySharedFloatTwo);

// Each comparison loads the event amount anew and retains native FCOMPS status,
// including the unordered path and x87 exception behavior.
unsigned short CompareAmount(const void* event, unsigned offset,
                             unsigned boundAddress) {
    unsigned short status;
    auto& amount = *reinterpret_cast<volatile float*>(
        reinterpret_cast<unsigned>(event) + offset);
    __asm__ volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax"
                     : "=a"(status)
                     : "m"(amount), "m"(Global<float>(boundAddress))
                     : "st", "memory");
    return status;
}

bool ApplyOverride(const VisualLookEvent* event, unsigned amountOffset,
                   void* material, unsigned materialOffset,
                   unsigned keptAddress, unsigned heldAddress) {
    const unsigned char wasHeld = Global<unsigned char>(heldAddress);
    if (wasHeld == 0) {
        Global<RawWord>(keptAddress) = WordAt(material, materialOffset);
    }

    bool inRange = (CompareAmount(event, amountOffset, NFS_LOCATION_ADDRESS(kZero)) &
                    0x0100u) == 0;
    if (inRange) {
        const unsigned upper =
            CompareAmount(event, amountOffset, NFS_LOCATION_ADDRESS(kTwo)) & 0x4100u;
        inRange = upper == 0x0100u || upper == 0x4000u;
    }
    if (inRange) {
        WordAt(material, materialOffset) = WordAt(event, amountOffset);
        Global<unsigned char>(heldAddress) = 1;
        return true;
    }
    if (wasHeld != 0) {
        WordAt(material, materialOffset) = Global<RawWord>(keptAddress);
        Global<unsigned char>(heldAddress) = 0;
        return true;
    }
    return false;
}

struct Construction {
    VisualLookEvent* event;
    volatile unsigned* words;
    volatile bool armed;
};

struct MessageAdmission {
    void* const volatile* message;
    VisualLookEvent* volatile event;
    VisualLookEvent* result;
    volatile bool armed;
};

struct LuaAdmission {
    ::nfs::lua::ValueStack* volatile state;
    VisualLookEvent* volatile event;
    volatile bool armed;
};

unsigned StoredFloatWord(volatile float& value) {
    return *reinterpret_cast<volatile RawWord*>(&value);
}

}  // namespace

struct VisualLookEventEntries {
    static VisualLookEvent* Construct(void* storage, volatile unsigned* words)
        __attribute__((noinline, noipa)) {
        return VisualLookEvent::InitializeBorrowed(storage, words);
    }

    static void CompleteConstruction(void* payload) {
        auto& construction = *static_cast<Construction*>(payload);
        construction.event->InitializeFields(construction.words,
                                              construction.armed);
        construction.event->ApplyLook(construction.words);
        construction.armed = false;
    }

    static void ResetBaseOnUnwind(void* payload) {
        auto& construction = *static_cast<Construction*>(payload);
        if (construction.armed) {
            construction.armed = false;
            reinterpret_cast<QueuedEvent*>(construction.event)->ResetBase();
        }
    }

    static void AdmitMessage(void* payload) {
        auto& admission = *static_cast<MessageAdmission*>(payload);
        admission.event = static_cast<VisualLookEvent*>(EventArena::Allocate(0x20));
        admission.armed = true;
        if (admission.event != nullptr) {
            void* const message = *admission.message;
            volatile unsigned words[6];
            words[5] = WordAt(message, 0x18);
            words[4] = WordAt(message, 0x14);
            words[3] = WordAt(message, 0x10);
            words[2] = WordAt(message, 0x0c);
            words[1] = WordAt(message, 0x08);
            words[0] = WordAt(message, 0x04);
            admission.result = VisualLookEvent::InitializeBorrowed(
                admission.event, words);
        }
        admission.armed = false;
    }

    static void AccountMessageOnUnwind(void* payload) {
        auto& admission = *static_cast<MessageAdmission*>(payload);
        if (admission.armed) {
            admission.armed = false;
            EventArena::Account(admission.event);
        }
    }

    static void AdmitLua(void* payload) {
        auto& admission = *static_cast<LuaAdmission*>(payload);
        admission.event = static_cast<VisualLookEvent*>(EventArena::Allocate(0x20));
        admission.armed = true;
        if (admission.event != nullptr) {
            volatile unsigned words[6];
            volatile float sixth = admission.state->Number(6);
            words[5] = StoredFloatWord(sixth);
            volatile float fifth = admission.state->Number(5);
            words[4] = StoredFloatWord(fifth);
            words[3] = static_cast<unsigned>(::nfs::math::IntegerConversion::ToInt32(
                admission.state->Number(4)));
            volatile float third = admission.state->Number(3);
            words[2] = StoredFloatWord(third);
            volatile float second = admission.state->Number(2);
            words[1] = StoredFloatWord(second);
            volatile float first = admission.state->Number(1);
            words[0] = StoredFloatWord(first);
            VisualLookEvent::InitializeBorrowed(admission.event, words);
        }
        admission.armed = false;
    }

    static void AccountLuaOnUnwind(void* payload) {
        auto& admission = *static_cast<LuaAdmission*>(payload);
        if (admission.armed) {
            admission.armed = false;
            EventArena::Account(admission.event);
        }
    }
};

VisualLookEvent* VisualLookEvent::Initialize(void* storage, unsigned first,
                                            unsigned second, unsigned third,
                                            unsigned fourth,
                                            unsigned firstAmountBits,
                                            unsigned secondAmountBits) {
    volatile unsigned words[6] = {
        first, second, third, fourth, firstAmountBits, secondAmountBits};
    return InitializeBorrowed(storage, words);
}

VisualLookEvent* VisualLookEvent::InitializeBorrowed(void* storage,
                                                    volatile unsigned* words) {
    auto* event = static_cast<VisualLookEvent*>(storage);
    Construction construction{event, words, false};
    ::nfs::platform::RunWithRuntimeCleanup(
        &VisualLookEventEntries::CompleteConstruction,
        &VisualLookEventEntries::ResetBaseOnUnwind, &construction);
    return event;
}

void VisualLookEvent::InitializeFields(volatile unsigned* words,
                                      volatile bool& armed) {
    WordAt(this, 0x04) = 0x20;
    const unsigned first = words[0];
    const unsigned second = words[1];
    const unsigned third = words[2];
    WordAt(this, 0x08) = first;
    const unsigned fourth = words[3];
    WordAt(this, 0x0c) = second;
    const unsigned firstAmount = words[4];
    WordAt(this, 0x10) = third;
    const unsigned secondAmount = words[5];
    armed = true;
    WordAt(this, 0x00) = NFS_LOCATION_ADDRESS(kVtable);
    WordAt(this, 0x14) = fourth;
    WordAt(this, 0x18) = firstAmount;
    WordAt(this, 0x1c) = secondAmount;
}

void VisualLookEvent::ApplyLook(volatile unsigned* words) {
    if (::nfs::render::VisualTreatment::Acquire() != nullptr) {
        words[0] = WordAt(this, 0x08);
        void* const firstTarget = ::nfs::render::VisualTreatment::Acquire();
        WordAt(firstTarget, 0x1dc) = words[0];
        words[0] = WordAt(this, 0x0c);
        void* const secondTarget = ::nfs::render::VisualTreatment::Acquire();
        WordAt(secondTarget, 0x1e0) = words[0];
    }
    ::nfs::CodeAt<CarryFn>(0x0073db00u)(WordAt(this, 0x10));
    void* const material = ::nfs::render::Find_502820(kMaterialKey);
    Global<void*>(NFS_LOCATION_ADDRESS(kMaterial)) = material;
    if (material != nullptr) {
        ApplyMaterialOverrides(material);
    }
}

void VisualLookEvent::ApplyMaterialOverrides(void* material) {
    if (ApplyOverride(this, 0x18, material, 0x90,
                      NFS_LOCATION_ADDRESS(kFirstKept), NFS_LOCATION_ADDRESS(kFirstHeld))) {
        material = Global<void*>(NFS_LOCATION_ADDRESS(kMaterial));
    }
    ApplyOverride(this, 0x1c, material, 0x80,
                  NFS_LOCATION_ADDRESS(kSecondKept), NFS_LOCATION_ADDRESS(kSecondHeld));
}

VisualLookEvent* VisualLookEvent::FromMessage(void* const volatile& message) {
    MessageAdmission admission{&message, nullptr,
        reinterpret_cast<VisualLookEvent*>(0x20u), false};
    ::nfs::platform::RunWithRuntimeCleanup(
        &VisualLookEventEntries::AdmitMessage,
        &VisualLookEventEntries::AccountMessageOnUnwind, &admission);
    return admission.result;
}

int VisualLookEvent::FromLua(::nfs::lua::ValueStack* state) {
    // Count can rewrite the incoming physical argument cell. Keep the state
    // in the admission's own cell before that callback, as the native ESI does.
    LuaAdmission admission{state, nullptr, false};
    if (::nfs::lua::ValueStack::Count(admission.state) != 6) {
        return 0;
    }
    ::nfs::platform::RunWithRuntimeCleanup(
        &VisualLookEventEntries::AdmitLua,
        &VisualLookEventEntries::AccountLuaOnUnwind, &admission);
    return 0;
}

// Borrow the six original stack words: the first is also the native lookup's
// output cell and must be reloaded after each callback. ECX supplies storage.
__attribute__((naked, noinline))
void* NFS_THISCALL MakeVisualLookEvent_6236c0(void*, unsigned, unsigned, unsigned,
                                            unsigned, unsigned, unsigned) {
    __asm__ volatile("lea 4(%%esp), %%eax\n\t"
                     "push %%eax\n\t"
                     "push %%ecx\n\t"
                     "call %P0\n\t"
                     "lea 8(%%esp), %%esp\n\t"
                     "ret $24"
                     : : "i"(&VisualLookEventEntries::Construct) : "memory");
}

}  // namespace nfs::message

NFS_BIND_CODE(0x006236c0, nfs::message::MakeVisualLookEvent_6236c0);
NFS_DIAGNOSTIC_CODE(0x006236c0, nfs::message::MakeVisualLookEvent_6236c0);
