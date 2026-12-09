#include "game/frontend/scripts/fekeytrack.h"
#include "game/frontend/scripts/fescript.h"
#include "game/math/scalar/integer_conversion.h"

namespace nfs::frontend {
namespace {
template<class T>
volatile T& Field(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        static_cast<unsigned char*>(base) + offset);
}
typedef void* Pointer __attribute__((may_alias));
typedef int KeyTime __attribute__((may_alias));

// Native 5B29D2 loads the signed time before multiplying by the rounded ratio.
long double ScaledTime(void* key, const float& ratio) {
    long double value;
    asm volatile("fildl %1\n\tfmuls %2"
                 : "=t"(value) : "m"(Field<KeyTime>(key, 0xc)), "m"(ratio)
                 : "memory");
    return value;
}
}  // namespace

unsigned NFS_THISCALL FEKeyTrack::StorageSize(FEKeyTrack* self) {
    void* node = self->ResolveFirstKey();
    unsigned count = 0;
    while (node != nullptr) {
        node = Field<Pointer>(node, 4);
        ++count;
    }
    return (count << 5) + 0x38u;
}

void FEKeyTrack::InsertKeyBorrowed(void* volatile& incoming) {
    void* position = ResolveFirstKey();
    // Native 5B591A first reads the actual node word after head resolution.
    void* const node = incoming;
    if (position != nullptr) {
        const int time = Field<KeyTime>(node, 0xc);
        if (time < Field<KeyTime>(position, 0xc)) {
            FERefList::PushFront(&references, node);
            return;
        }
        for (;;) {
            void* const next = Field<Pointer>(position, 4);
            if (next == nullptr || Field<KeyTime>(next, 0xc) > time) {
                break;
            }
            position = next;
        }
    }
    FERefList::InsertAfter(&references, position, node);
}

void FEScript::RescaleKeyTimesBorrowed(volatile int& incoming) {
    float ratio;
    unsigned initialCount;
    // Native 5B2991..29A3: FILD/FIDIV, count read, then one F32 rounding.
    asm volatile("fildl %2\n\tfidivl %3\n\tmovl %4,%0\n\tfstps %1"
                 : "=&r"(initialCount), "=m"(ratio)
                 : "m"(incoming), "m"(Field<KeyTime>(this, 0xc)),
                   "m"(Field<unsigned>(this, 0x1c))
                 : "memory", "st");
    if (initialCount != 0) {
        unsigned index = 0;
        unsigned offset = 0;
        do {
            void* const block = Field<Pointer>(this, 0x20);
            auto* const track = reinterpret_cast<FEKeyTrack*>(
                reinterpret_cast<unsigned>(block) + offset);
            auto* const list = static_cast<volatile FERefList*>(&track->references);
            void* key;
            if (list->borrowed != 0) {
                key = FERefList::ResolveHead(static_cast<FERefList*>(list->head));
            } else {
                key = list->head;
            }
            while (key != nullptr) {
                Field<KeyTime>(key, 0xc) = math::IntegerConversion::ToInt32(
                    ScaledTime(key, ratio));
                key = Field<Pointer>(key, 4);
            }
            ++index;
            offset += 0x38u;
        } while (index < Field<unsigned>(this, 0x1c));
    }
    // Native 5B29F3/5B2A02 reload the original duration after all callbacks.
    Field<KeyTime>(this, 0xc) = incoming;
}
}  // namespace nfs::frontend
