#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/input/frontend_cursor.h"
#include "game/input/bindings/cursor_state.h"
#include "game/frontend/garage/main_screen.h"
#include "game/message/queues/actionqueue.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL FirstWithField20_516a90(const void* self);
int IndexOfBit_572ff0(unsigned mask);
// These existing providers accept raw words; do not introduce float loads
// while transporting cached axis values.
template <unsigned Field>
void NFS_THISCALL SeedState(void* self, unsigned value);
}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The same four bytes seen the other way round. The original keeps the value
// in one frame slot and reads it both ways, which is two types at one address.
float FloatOf(unsigned bits) {
    float out;
    __builtin_memcpy(&out, &bits, sizeof out);
    return out;
}

unsigned WordOf(float value) {
    unsigned out;
    __builtin_memcpy(&out, &value, sizeof out);
    return out;
}

constexpr auto kSettings = NFS_DATA_LOCATION(bss_0091CF90);
constexpr auto kRegistry = NFS_DATA_LOCATION(publishedFrontendController);
constexpr auto kEnabled = NFS_DATA_LOCATION(bss_00926134);
constexpr auto kStamp = NFS_DATA_LOCATION(data_00905E24);
constexpr auto kMark = NFS_DATA_LOCATION(bss_009B9E58);
constexpr auto kPending = NFS_DATA_LOCATION(bss_009B9E5D);
constexpr auto kFirstPair = NFS_DATA_LOCATION(bss_009BA398);
constexpr auto kSecondPair = NFS_DATA_LOCATION(bss_009BA39C);

// 0x007A2608: 0x19..0x1C are read as 0x1D..0x20.
int Renamed(int identity) {
    switch (identity) {
        case 0x19: return 0x1d;
        case 0x1a: return 0x1e;
        case 0x1b: return 0x1f;
        case 0x1c: return 0x20;
        default: return identity;
    }
}

// The value turned round, rounded through the slot the original writes at
// 0x007A2474, 0x007A24BE and 0x007A2518.
float Negated(unsigned bits) {
    volatile float slot = -FloatOf(bits);
    return slot;
}

// 0x007A251E..0x007A2597. Which of the pair wins, and what it leaves behind.
void SettleLarger(GarageMainScreen* self) {
    const unsigned first = Global<unsigned>(NFS_LOCATION_ADDRESS(kFirstPair));
    const unsigned second = Global<unsigned>(NFS_LOCATION_ADDRESS(kSecondPair));
    const float left = FloatOf(first & 0x7fffffffu);
    const float right = FloatOf(second & 0x7fffffffu);
    if (left > right) {
        self->pairedAxisBits = first;
        return;
    }
    if (right > left) {
        self->pairedAxisBits = second;
        return;
    }
    if (FloatOf(second) == 0.0f && FloatOf(first) == 0.0f) {
        self->pairedAxisBits = 0u;
    }
}

void Apply(GarageMainScreen* self, void* entry, unsigned value) {
    const int identity = Renamed(entry != nullptr ? At<int>(entry, 0x00) : 0);
    switch (identity) {
        case 0x1d:
            self->firstAxisBits = value;
            SeedState<0x124u>(self->poseController, value);
            Global<int>(NFS_LOCATION_ADDRESS(kMark)) = Global<int>(NFS_LOCATION_ADDRESS(kStamp));
            break;

        case 0x1e: {
            const float turned = Negated(value);
            self->firstAxisBits = WordOf(turned);
            SeedState<0x124u>(self->poseController, WordOf(turned));
            Global<int>(NFS_LOCATION_ADDRESS(kMark)) = Global<int>(NFS_LOCATION_ADDRESS(kStamp));
            break;
        }

        case 0x1f:
            self->secondAxisBits = value;
            SeedState<0x128u>(self->poseController, value);
            Global<int>(NFS_LOCATION_ADDRESS(kMark)) = Global<int>(NFS_LOCATION_ADDRESS(kStamp));
            break;

        case 0x20: {
            const float turned = Negated(value);
            self->secondAxisBits = WordOf(turned);
            SeedState<0x128u>(self->poseController, WordOf(turned));
            Global<int>(NFS_LOCATION_ADDRESS(kMark)) = Global<int>(NFS_LOCATION_ADDRESS(kStamp));
            break;
        }

        case 0x31:
        case 0x32:
            if (entry != nullptr && At<int>(entry, 0x00) == 0x2b) {
                ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kSecondPair), value);
                Global<int>(NFS_LOCATION_ADDRESS(kMark)) = Global<int>(NFS_LOCATION_ADDRESS(kStamp));
            } else {
                Global<int>(NFS_LOCATION_ADDRESS(kMark)) = Global<int>(NFS_LOCATION_ADDRESS(kStamp));
                ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kFirstPair), Negated(value));
            }
            SettleLarger(self);
            SeedState<0x120u>(self->poseController, self->pairedAxisBits);
            break;

        case 0x88:
            SeedState<0x124u>(self->poseController, 0u);
            SeedState<0x128u>(self->poseController, 0u);
            SeedState<0x120u>(self->poseController, 0u);
            Global<int>(NFS_LOCATION_ADDRESS(kMark)) = Global<int>(NFS_LOCATION_ADDRESS(kStamp));
            break;

        default:
            break;
    }

    if (Global<int>(NFS_LOCATION_ADDRESS(kMark)) <= 0) {
        return;
    }
    if (Global<unsigned char>(NFS_LOCATION_ADDRESS(kPending)) != 0u) {
        const int held = entry != nullptr ? At<int>(entry, 0x00) : 0;
        if (entry == nullptr || (held != 0x1f && held != 0x20)) {
            SeedState<0x128u>(self->poseController, 0u);
        }
    }
    Global<unsigned char>(NFS_LOCATION_ADDRESS(kPending)) = 0u;
}

}  // namespace

message::ActionQueue* GarageMainScreen::InputQueueAt(int slot) const {
    const unsigned address = reinterpret_cast<unsigned>(this) + 0x60u +
                             static_cast<unsigned>(slot) * 4u;
    message::ActionQueue* queue;
    __builtin_memcpy(&queue, OpaqueAt<unsigned char>(address), sizeof queue);
    return queue;
}

// Legacy 0x007A2310. Disabling application still drains the input cursor.
void GarageMainScreen::DrainInputAxes() {
    void* const settings = Global<void*>(NFS_LOCATION_ADDRESS(kSettings));
    int first = 0;
    int last = 1;
    if ((At<unsigned char>(settings, 0x12c) & 4u) != 0u &&
        At<unsigned char>(settings, 0x00) == 2u) {
        void* const seat =
            FirstWithField20_516a90(Global<void*>(NFS_LOCATION_ADDRESS(kRegistry)));
        if (seat != nullptr) {
            first = IndexOfBit_572ff0(At<unsigned>(seat, 0x20));
            last = first + 1;
        }
    }
    if (first >= last) {
        return;
    }

    int slot = first;
    int remaining = last - first;
    do {
        if (InputQueueAt(slot) != nullptr &&
            InputQueueAt(slot)->IsEmpty() == 0u) {
            for (;;) {
                if (inputAxesEnabled != 0u ||
                    Global<unsigned char>(NFS_LOCATION_ADDRESS(kEnabled)) != 0u) {
                    void* const entry = InputQueueAt(slot)->GetAction();
                    const unsigned char live =
                        InputQueueAt(slot)->ActiveDevice();
                    const unsigned value =
                        (live != 0u && entry != nullptr)
                            ? At<unsigned>(entry, 0x08)
                            : 0u;
                    Apply(this, entry, value);
                }
                InputQueueAt(slot)->Advance();
                if (InputQueueAt(slot)->IsEmpty() != 0u) {
                    break;
                }
            }
        }
        ++slot;
        --remaining;
    } while (remaining != 0);
}

// Seed the paired axis from the wheel counter, then the other two axes
// from the signed device counters when enabled (legacy entry 0x007A2010).
void GarageMainScreen::SeedInputAxes() {
    if (inputAxesEnabled == 0 &&
        Global<unsigned char>(NFS_AT(bss_00926134)) == 0) {
        return;
    }
    // CounterAsFloat writes only its output and has no callbacks. Use a
    // float slot, then copy its bits into the cache without aliasing a float
    // lvalue over an unsigned member. Its integer conversion still rounds
    // through the provider's float store before the multiply.
    float counter;
    FrontendCursor::ReadWheel(&counter);
    pairedAxisBits = WordOf(counter);
    volatile float scaled = FloatOf(pairedAxisBits) * NFS_OBJ(rdata_008B7240, .field_00);
    SeedState<0x120u>(poseController, WordOf(scaled));
    NFS_OBJ(bss_009B9E58) = NFS_OBJ(data_00905E24);
    if (input::CursorState::Global().buttons[0].held == 0) {
        return;
    }
    volatile float first = static_cast<float>(input::CursorState::Global().deltaX);
    secondAxisBits = WordOf(first);
    SeedState<0x128u>(poseController, WordOf(first));
    volatile float second = static_cast<float>(input::CursorState::Global().deltaY);
    NFS_OBJ(bss_009B9E58) = NFS_OBJ(data_00905E24);
    firstAxisBits = WordOf(second);
    SeedState<0x124u>(poseController, WordOf(second));
    NFS_OBJ(bss_009B9E58) = NFS_OBJ(data_00905E24);
}

void NFS_THISCALL ApplyAxes_7a2310(void* self) {
    static_cast<GarageMainScreen*>(self)->DrainInputAxes();
}

void NFS_THISCALL Seed_7a2010(void* self) {
    static_cast<GarageMainScreen*>(self)->SeedInputAxes();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a2310, nfs::frontend::ApplyAxes_7a2310);
NFS_DIAGNOSTIC_CODE(0x007a2310, nfs::frontend::ApplyAxes_7a2310);

NFS_BIND_CODE(0x007a2010, nfs::frontend::Seed_7a2010);
NFS_DIAGNOSTIC_CODE(0x007a2010, nfs::frontend::Seed_7a2010);
