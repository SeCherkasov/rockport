#include "game/frontend/engine/fengine.h"

#include "core/original.h"
#include "game/frontend/gamepadicons.h"
#include "game/frontend/input/joy_pad.h"
#include "game/frontend/text/text_input_tracker.h"
#include "game/input/controller.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
void NFS_THISCALL QuitKey_56c910(void* self, unsigned key);

namespace {
using Byte = unsigned char;
using PassBoundary = void NFS_THISCALL(void*);
using ReadSample = void NFS_THISCALL(void*, short*);
using ReadPadMask = unsigned NFS_THISCALL(void*, unsigned);

template<class Function>
Function* InputSlot(void* source, unsigned offset) {
    void* const table = *reinterpret_cast<void* volatile*>(source);
    return *reinterpret_cast<Function* volatile*>(
        static_cast<Byte*>(table) + offset);
}

class EngineFrame {
public:
    EngineFrame(FEngine* engine, const volatile int& elapsed)
        : engine_(engine), elapsed_(elapsed) {}

    void Run() {
        UpdateGamepadIcons(engine_);
        if (::nfs::input::controller::ConsumeQuitRequest()) {
            QuitKey_56c910(TextInputTracker::Global(), 'Q');
        }
        OpenInputPass();
        if (Fields()->field_0 != 0u) {
            const Byte samplePointer = Fields()->field_1;
            Fields()->field_30 = 0u;
            const int heldElapsed = SamplePointer(samplePointer);
            AdvancePads(heldElapsed);
            DispatchPackageInput();
            SpendRepeatDebits();

            // Native 0x5C5537 samples the active flag before this publication.
            const Byte stillActive = Fields()->field_0;
            Fields()->field_28 = Fields()->field_2c;
            if (stillActive != 0u) {
                AdvanceActivePackages();
                DrainPackageWork();
            } else {
                AdvancePassivePackages();
            }
        } else {
            AdvancePassivePackages();
        }
        CloseInputPass();
    }

private:
    FEngine* engine_;
    const volatile int& elapsed_;

    volatile FEngine* Fields() const {
        return engine_;
    }

    void OpenInputPass() {
        if (Fields()->field_524e != 0u) {
            void* const source = Fields()->field_108;
            InputSlot<PassBoundary>(source, 0x5c)(source);
        }
    }

    int SamplePointer(Byte enabled) {
        if (enabled != 0u) {
            short sample[4];
            void* const source = Fields()->field_108;
            InputSlot<ReadSample>(source, 0x44)(source, sample);
            const int heldElapsed = elapsed_;
            PointerSampleState::Update(&engine_->pointerSample, sample, heldElapsed);
            return heldElapsed;
        }
        return elapsed_;
    }

    void AdvancePads(int heldElapsed) {
        const unsigned count = Fields()->field_d0;
        unsigned indexWord;
        // Native 0x5C5425 writes only the low byte of the DWORD passed to +0x40.
        // The compiler output defines the other bits as opaque ABI scratch;
        // no ordinary C++ indeterminate read or invented zero extension occurs.
        asm volatile("" : "=m"(indexWord));
        Byte index = 0u;
        *reinterpret_cast<volatile Byte*>(&indexWord) = index;
        if (count == 0u) {
            return;
        }
        for (;;) {
            void* const source = Fields()->field_108;
            const unsigned argument = *static_cast<volatile unsigned*>(&indexWord);
            const unsigned mask = InputSlot<ReadPadMask>(source, 0x40)(source, argument);
            auto* const pads = static_cast<FEJoyPad*>(Fields()->field_4);
            pads[index].Advance(mask, static_cast<unsigned>(heldElapsed));
            const unsigned freshCount = Fields()->field_d0;
            ++index;
            *reinterpret_cast<volatile Byte*>(&indexWord) = index;
            if (static_cast<unsigned>(index) >= freshCount) {
                return;
            }
        }
    }

    void DispatchPackageInput() {
        FEPackage* package = Fields()->activePackages.head;
        while (package != nullptr) {
            auto* const fields = static_cast<volatile FEPackage*>(package);
            if (fields->unk_28 != 0u &&
                (Fields()->field_524c == 0u || fields->field_18 != 0u)) {
                FEngine::DispatchPackagePadEvents(engine_, package);
                if (Fields()->field_1 != 0u) {
                    engine_->DispatchPackagePointerEvents(package);
                }
            }
            package = fields->next;
        }
    }

    void SpendRepeatDebits() {
        unsigned bit = 1u;
        for (unsigned debit = 0; debit != 19u; ++debit, bit <<= 1) {
            if ((Fields()->field_30 & bit) != 0u) {
                Byte index = 0u;
                while (static_cast<unsigned>(index) < Fields()->field_d0) {
                    auto* const pads = static_cast<FEJoyPad*>(Fields()->field_4);
                    auto* const pad = static_cast<volatile FEJoyPad*>(&pads[index]);
                    const unsigned amount = Fields()->repeatDebits[debit];
                    for (unsigned counter = 0; counter != 32u; ++counter) {
                        if ((bit & (1u << counter)) != 0u) {
                            const unsigned held = pad->counters[counter];
                            pad->counters[counter] = held > amount ? held - amount : 0u;
                        }
                    }
                    ++index;
                }
            }
            Fields()->repeatDebits[debit] = 0u;
        }
    }

    void AdvanceActivePackages() {
        *reinterpret_cast<volatile int*>(NFS_AT(data_008F5798)) =
            Fields()->field_524d != 0u ? 0 : -1;
        FEPackage* package = Fields()->activePackages.head;
        while (package != nullptr) {
            auto* const fields = static_cast<volatile FEPackage*>(package);
            const Byte restricted = Fields()->field_524c;
            FEPackage* const next = fields->next;
            if (restricted == 0u || fields->field_18 != 0u) {
                const int freshElapsed = elapsed_;
                FEPackage::AdvanceFrame(package, engine_, freshElapsed);
            }
            package = next;
        }
    }

    void AdvancePassivePackages() {
        FEPackage* package = Fields()->activePackages.head;
        while (package != nullptr) {
            auto* const fields = static_cast<volatile FEPackage*>(package);
            if (Fields()->field_524c == 0u || fields->field_18 != 0u) {
                const int freshElapsed = elapsed_;
                FEPackage::AdvanceFrame(package, engine_, freshElapsed);
            }
            package = fields->next;
        }
    }

    void DrainPackageWork() {
        engine_->ProcessMessageQueue();
        if (Fields()->field_524c == 0u) {
            engine_->ProcessPackageCommands();
        }
        if (Fields()->messages.head != nullptr) {
            engine_->ProcessMessageQueue();
        }
        Fields()->field_524d = 0u;
    }

    void CloseInputPass() {
        if (Fields()->field_524e != 0u) {
            void* const source = Fields()->field_108;
            InputSlot<PassBoundary>(source, 0x60)(source);
        }
    }
};
}  // namespace

void FEngine::AdvanceFrameBorrowed(const volatile int& elapsed) {
    EngineFrame(this, elapsed).Run();
}
}  // namespace nfs::frontend
