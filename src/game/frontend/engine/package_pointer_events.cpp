#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/engine/package_pointer_events.h"

#include "core/original.h"
#include "game/input/controller.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void ElementCentre_524ee0(void* element, float* across, float* down);


namespace {
using Byte = unsigned char;
using FloatBits = unsigned __attribute__((may_alias));
using Inside = Byte NFS_THISCALL(void*, float, float, void*);

// A native ABI seam: these are already-published F32 representations.
// Integer pushes avoid an additional x87 load of a subnormal coordinate.
__attribute__((naked, noipa))
Byte AskInsidePublishedWords(Inside*, void*, unsigned, unsigned, void*) {
    asm volatile("movl 4(%%esp),%%eax\n\t"
                 "movl 8(%%esp),%%ecx\n\t"
                 "pushl 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call *%%eax\n\t.cfi_adjust_cfa_offset -12\n\tret"
                 ::: "memory");
}

struct __attribute__((may_alias)) PointerElement {
    Byte unk_00[0x1c];
    unsigned flags;
};
static_assert(offsetof(PointerElement, flags) == 0x1c);

void Announce(unsigned key, FEPackage* package, void* element) {
    const char* const name = static_cast<volatile FEPackage*>(package)->name;
    void* const owner = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(owner), reinterpret_cast<void*>(key), name,
        reinterpret_cast<int>(element));
}

// State snapshots belong to one spot. Only the incoming hit byte and the
// announcement owner/package name are reloaded after announcements.
class PointerSpotDispatch {
public:
    PointerSpotDispatch(FEngine* engine, PackagePointerPacket& packet)
        : engine_(engine), packet_(packet), state_(packet.state),
          element_(static_cast<volatile PackageMouseState*>(state_)->element) {}

    void Run() {
        if (!input::controller::MousePointerEnabled()) {
            ClearPointerState();
            return;
        }
        if (Suppressed()) {
            return;
        }
        HitTest();
        const unsigned short buttons = static_cast<volatile FEngine*>(engine_)->field_16;
        first_ = (buttons & 1u) != 0u;
        second_ = (buttons & 2u) == 2u;
        const unsigned previous = Fields()->state;
        const Byte wasOver = *reinterpret_cast<volatile Byte*>(&Fields()->state) & 1u;
        const bool wasFirst = (previous & 2u) != 0u;
        const bool wasSecond = (previous & 4u) != 0u;
        package_ = packet_.package;
        AnnounceHover(wasOver);
        AnnounceButton(first_, wasFirst, 0x1e646b2eu, 0xf459b307u, 0x7eabca56u);
        AnnounceButton(second_, wasSecond, 0x0da2f4e1u, 0xce59c3dau, 0x98adf589u);
        PublishState();
    }

private:
    FEngine* engine_;
    PackagePointerPacket& packet_;
    PackageMouseState* state_;
    void* element_;
    FEPackage* package_ = nullptr;
    bool first_ = false;
    bool second_ = false;

    volatile PackageMouseState* Fields() const {
        return state_;
    }

    volatile Byte& InsideByte() const {
        return *reinterpret_cast<volatile Byte*>(&packet_.down);
    }

    bool Suppressed() const {
        if (element_ == nullptr) {
            return false;
        }
        const unsigned flags = static_cast<volatile PointerElement*>(element_)->flags;
        return (flags & 0x14000000u) == 0x14000000u;
    }

    void ClearPointerState() {
        const unsigned previous = Fields()->state;
        if ((previous & 7u) == 0u) {
            return;
        }
        if ((previous & 1u) != 0u && !Suppressed()) {
            Announce(0xb30793c1u, packet_.package, element_);
        }
        // Cancel held buttons without delivering a mouse-up to the widget.
        Fields()->state = Fields()->state & ~7u;
    }

    void HitTest() {
        float centreAcross;
        float centreDown;
        ElementCentre_524ee0(element_, &centreAcross, &centreDown);
        // Both subtractions stay wide until their own native F32 publication.
        const long double deltaAcross = static_cast<long double>(Fields()->acrossOffset) - centreAcross;
        void* const owner = static_cast<volatile FEngine*>(engine_)->field_108;
        void* const table = *reinterpret_cast<void* volatile*>(owner);
        packet_.across = static_cast<float>(static_cast<long double>(packet_.across) - deltaAcross);
        const long double deltaDown = static_cast<long double>(Fields()->downOffset) - centreDown;
        packet_.down = static_cast<float>(static_cast<long double>(packet_.down) - deltaDown);
        auto* const ask = *reinterpret_cast<Inside* volatile*>(
            static_cast<Byte*>(table) + 0x48);
        const unsigned downBits = *reinterpret_cast<volatile FloatBits*>(&packet_.down);
        const unsigned acrossBits = *reinterpret_cast<volatile FloatBits*>(&packet_.across);
        const Byte inside = AskInsidePublishedWords(ask, owner, acrossBits, downBits, element_);
        InsideByte() = inside;
    }

    void AnnounceHover(Byte wasOver) {
        if (InsideByte() != 0u) {
            Announce(wasOver != 0u ? 0xb30d0683u : 0x13f4bd45u, package_, element_);
        } else if (wasOver != 0u) {
            Announce(0xb30793c1u, package_, element_);
        }
    }

    void AnnounceButton(bool down, bool wasDown, unsigned heldKey,
                        unsigned pressedKey, unsigned releasedKey) {
        if (down) {
            if (wasDown) {
                Announce(heldKey, package_, element_);
            } else if (InsideByte() != 0u) {
                Announce(pressedKey, package_, element_);
            }
        } else if (wasDown && InsideByte() != 0u) {
            Announce(releasedKey, package_, element_);
        }
    }

    void PublishState() {
        unsigned value = Fields()->state;
        value = InsideByte() != 0u ? value | 1u : value & ~1u;
        Fields()->state = value;
        value = first_ ? value | 2u : value & ~2u;
        Fields()->state = value;
        value = Fields()->state;
        Fields()->state = second_ ? value | 4u : value & ~4u;
    }
};
}  // namespace

void FEngine::DispatchPackagePointerEvents(FEPackage* package) {
    auto* const fields = static_cast<volatile FEPackage*>(package);
    if ((fields->messageMask & 1u) == 0u || fields->unk_28 == 0u) {
        return;
    }
    auto* const engine = static_cast<volatile FEngine*>(this);
    volatile float across = static_cast<float>(engine->field_8);
    const int count = static_cast<int>(fields->field_b0);
    volatile float down = static_cast<float>(engine->field_c);
    PackageMouseState* state = fields->mouseStates;
    for (int left = count; left > 0; --left, ++state) {
        UpdatePackagePointerState(this, package, state, across, down);
    }
}

void FEngine::UpdatePackagePointerStateBorrowed(PackagePointerPacket& packet) {
    PointerSpotDispatch(this, packet).Run();
}
}  // namespace nfs::frontend
