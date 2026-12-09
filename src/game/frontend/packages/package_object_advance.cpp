#include "game/frontend/packages/package_object_advance.h"
#include "game/frontend/animation/object_animation_step.h"
#include "game/render/scene/render_frame_stamp.h"

#include "core/opaque.h"
#include "game/frontend/scripts/fescript.h"
#include "game/frontend/widgets/fe_code_list_box.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::frontend {
void NFS_THISCALL EmitBatch_5bec90(void* package, void* object, void* script);

namespace {
using Byte = unsigned char;
using Word = unsigned __attribute__((may_alias));

volatile Word& GlobalWord(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}

int AddWrapped(int first, int second) {
    return std::bit_cast<int>(static_cast<unsigned>(first) + static_cast<unsigned>(second));
}

int SubtractWrapped(int first, int second) {
    return std::bit_cast<int>(static_cast<unsigned>(first) - static_cast<unsigned>(second));
}

int SignedRemainder(int value, int divisor) {
    int quotient;
    int remainder;
    // The native IDIV also owns divide faults after callback-modified duration.
    asm volatile("cltd\n\tidivl %2"
                 : "=&a"(quotient), "=&d"(remainder)
                 : "rm"(divisor), "0"(value) : "cc");
    return remainder;
}

unsigned ElapsedFloatBits(const volatile int& elapsed) {
    unsigned bits;
    // Native 0x5C1A82/97: original incoming DWORD -> FILD -> F32 under current CW.
    asm volatile("fildl %1\n\tfstps %0"
                 : "=m"(bits) : "m"(elapsed) : "st", "memory");
    return bits;
}

void CountObjectPass() {
    const unsigned tick = ::nfs::render::ReadRenderFrameStampVolatile();
    if (GlobalWord(NFS_AT(bss_0091DCF8)) == tick) {
        const unsigned count = GlobalWord(NFS_AT(bss_0091DCF4));
        GlobalWord(NFS_AT(bss_0091DCF4)) = count + 1u;
    } else {
        GlobalWord(NFS_AT(bss_0091DCF4)) = 0u;
        GlobalWord(NFS_AT(bss_0091DCF8)) = tick;
    }
}

unsigned HoldMask() {
    return GlobalWord(NFS_AT(data_008F5798));
}

// Only the observed kind-5 group prefix, not an allocation/lifecycle definition.
struct __attribute__((may_alias)) GroupChildren {
    FEObject object;
    Byte unk_5c[8];
    FEObject* first;
};
static_assert(offsetof(GroupChildren, first) == 0x64);

class ObjectFrame {
public:
    ObjectFrame(FEPackage* package, FEObject* object, PackageObjectPacket& packet)
        : package_(package), object_(object), packet_(packet) {}

    void Run() {
        PublishInitialFlags();
        // Native reads the package step before selecting the current script.
        const int step = PackageFields()->field_34;
        script_ = static_cast<FEScript*>(ObjectFields()->currentScript);
        before_ = ScriptFields()->position;
        duration_ = ScriptFields()->duration;
        const int advanced = AddWrapped(step, before_);
        ScriptFields()->position = advanced;
        if (advanced < 0) {
            ScriptFields()->position = 0;
        }
        const int after = ScriptFields()->position;
        const Byte emitting = PackageFields()->field_14;
        if (after >= duration_) {
            if (emitting != 0u) {
                if (ScriptFields()->next != nullptr) {
                    CarryToNextScript();
                } else {
                    FinishScriptExtent(after);
                }
            }
        } else if (emitting != 0u && ScriptFields()->eventCount != 0u) {
            EmitInteriorRanges(after);
        }
        PublishCurrentScript();
        AdvanceWidgetKind();
        PublishFinalFlags();
    }

private:
    FEPackage* const package_;
    FEObject* const object_;
    PackageObjectPacket& packet_;
    FEScript* script_;
    int before_;
    int duration_;

    volatile FEPackage* PackageFields() const {
        return package_;
    }

    volatile FEObject* ObjectFields() const {
        return object_;
    }

    volatile FEScript* ScriptFields() const {
        return script_;
    }

    void IssueRange(int first, int last) {
        void* const engine = PackageFields()->field_30;
        FEPackage::IssueScriptEvents(package_, static_cast<FEngine*>(engine), object_, script_,
                                     static_cast<unsigned>(first), static_cast<unsigned>(last));
    }

    void PublishInitialFlags() {
        const unsigned flags = ObjectFields()->flags;
        if ((flags & 0x01c00000u) != 0u) {
            ObjectFields()->flags = flags | 0x02000000u;
        } else {
            const unsigned hold = HoldMask();
            ObjectFields()->flags = flags & (hold | 0xfdffffffu);
        }
    }

    void CarryToNextScript() {
        EmitBatch_5bec90(package_, object_, script_);
        const int carried = SubtractWrapped(ScriptFields()->position, duration_);
        const unsigned events = ScriptFields()->eventCount;
        ScriptFields()->position = 0;
        if (events != 0u) {
            IssueRange(before_, duration_);
        }
        FEScript* const next = ScriptFields()->next;
        ObjectFields()->currentScript = next;
        if (next != nullptr) {
            object_->ApplyCurrentTrackOffsets();
        }
        // Native continues with the held next pointer even if a callback changed
        // currentScript; a null next here still faults on the following access.
        script_ = ::nfs::Opaque(next);
        const unsigned nextEvents = ScriptFields()->eventCount;
        ScriptFields()->position = carried;
        if (nextEvents != 0u) {
            IssueRange(0, carried);
        }
    }

    void FinishScriptExtent(int after) {
        switch (ScriptFields()->repeatMode & 3u) {
        case 0u:
            if (ScriptFields()->eventCount != 0u) {
                IssueRange(before_, duration_);
            }
            ScriptFields()->position = AddWrapped(ScriptFields()->duration, 1);
            break;
        case 1u:
            if (duration_ <= 0) {
                ScriptFields()->position = 0;
                break;
            }
            if (ScriptFields()->eventCount != 0u) {
                IssueRange(before_, duration_);
            }
            {
                const int current = ScriptFields()->position;
                const int freshDuration = ScriptFields()->duration;
                const int wrapped = SignedRemainder(current, freshDuration);
                const unsigned events = ScriptFields()->eventCount;
                ScriptFields()->position = wrapped;
                if (events != 0u) {
                    IssueRange(0, wrapped);
                }
            }
            object_->ApplyCurrentTrackOffsets();
            break;
        case 2u:
            if (duration_ <= 0) {
                ScriptFields()->position = 0;
                break;
            }
            ScriptFields()->position = SignedRemainder(after, AddWrapped(duration_, duration_));
            break;
        default:
            break;
        }
    }

    void EmitInteriorRanges(int after) {
        switch (ScriptFields()->repeatMode & 3u) {
        case 0u:
            IssueRange(before_, after);
            break;
        case 1u:
            if (after < before_) {
                IssueRange(before_, duration_);
                IssueRange(0, ScriptFields()->position);
            } else {
                IssueRange(before_, after);
            }
            break;
        case 2u:
            if (before_ < duration_) {
                if (after >= duration_) {
                    IssueRange(before_, duration_);
                    IssueRange(duration_, SubtractWrapped(ScriptFields()->position, duration_));
                } else {
                    IssueRange(before_, after);
                }
            } else if (after >= duration_) {
                IssueRange(SubtractWrapped(before_, duration_), SubtractWrapped(after, duration_));
            } else {
                IssueRange(SubtractWrapped(before_, duration_), 0);
                IssueRange(0, ScriptFields()->position);
            }
            break;
        default:
            break;
        }
    }

    bool IsSettled() const {
        return before_ == ScriptFields()->position &&
               before_ == AddWrapped(ScriptFields()->duration, 1) &&
               (ObjectFields()->flags & 0x00400000u) == 0u;
    }

    void PublishCurrentScript() {
        if (PackageFields()->field_14 == 0u || !IsSettled()) {
            EmitBatch_5bec90(package_, object_, script_);
        }
    }

    void AdvanceWidgetKind() {
        switch (ObjectFields()->kind - 4u) {
        case 0u:
            AdvanceObjectAnimationTicks(object_, packet_.elapsed);
            break;
        case 1u:
            FEPackage::AdvanceGroup(package_, object_, packet_.elapsed);
            break;
        case 2u:
            reinterpret_cast<FECodeListBox*>(object_)->AdvancePulse(ElapsedFloatBits(packet_.elapsed));
            break;
        case 3u:
            if (PackageFields()->field_14 != 0u) {
                auto* const counter = reinterpret_cast<volatile Word*>(
                    reinterpret_cast<Byte*>(object_) + 0x5c);
                const unsigned held = *counter;
                const unsigned elapsed = static_cast<unsigned>(packet_.elapsed);
                *counter = held + elapsed;
            }
            break;
        default:
            break;
        }
    }

    void PublishFinalFlags() {
        if (PackageFields()->field_14 == 1u &&
            before_ == ScriptFields()->position &&
            before_ == AddWrapped(ScriptFields()->duration, 1)) {
            const unsigned flags = ObjectFields()->flags;
            if ((flags & 0x00400000u) == 0u) {
                const unsigned hold = HoldMask();
                ObjectFields()->flags = flags & (hold | 0xfe7fffffu);
            }
        }
        const unsigned hold = HoldMask();
        const unsigned flags = ObjectFields()->flags;
        const unsigned remaining = flags & (hold | 0xffbfffffu);
        ObjectFields()->flags = remaining;
        if ((remaining & 0x01c00000u) != 0u) {
            ObjectFields()->flags = remaining | 0x02000000u;
        }
    }
};
}  // namespace

void FEPackage::AdvanceObjectBorrowed(PackageObjectPacket& packet) {
    CountObjectPass();
    FEObject* const object = packet.object;
    ObjectFrame(this, object, packet).Run();
}

void FEPackage::AdvanceGroupBorrowed(PackageObjectPacket& packet) {
    FEObject* const group = packet.object;
    auto* const fields = reinterpret_cast<volatile GroupChildren*>(group);
    FEObject* child = fields->first;
    if (child == nullptr) {
        return;
    }
    const int heldElapsed = packet.elapsed;
    do {
        FEPackage::AdvanceObject(this, child, heldElapsed);
        const unsigned groupFlags = static_cast<volatile FEObject*>(group)->flags;
        const unsigned childFlags = static_cast<volatile FEObject*>(child)->flags;
        static_cast<volatile FEObject*>(child)->flags = childFlags | (groupFlags & 0x03c00000u);
        child = reinterpret_cast<FEObject*>(static_cast<volatile FEObject*>(child)->field_4);
    } while (child != nullptr);
}
}  // namespace nfs::frontend
