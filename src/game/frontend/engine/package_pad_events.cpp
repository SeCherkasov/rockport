#include "game/frontend/engine/fengine.h"

#include "core/original.h"
#include "game/frontend/input/joy_pad.h"

namespace nfs::frontend {
void* NFS_THISCALL FindNearestAlongAxis_5b9640(void* self, void* origin,
                                            int axis, void* context, unsigned lanes);

namespace {
using Byte = unsigned char;

struct __attribute__((may_alias)) PadKeyAction {
    unsigned kind;
    unsigned unk_04;
    unsigned unk_08;
};

struct __attribute__((may_alias)) PadKeyBinding {
    unsigned unk_00;
    PadKeyBinding* next;
    unsigned unk_08;
    unsigned key;
    unsigned count;
    PadKeyAction* actions;
};

struct __attribute__((may_alias)) PadTarget {
    Byte unk_00[0x1c];
    unsigned flags;
    Byte unk_20[0x1c];
    PadKeyBinding* keys;
};

struct DirectionCombination {
    Byte first;
    Byte second;
    unsigned short axis;
};

static_assert(sizeof(PadKeyAction) == 0xc);
static_assert(offsetof(PadKeyBinding, next) == 4);
static_assert(offsetof(PadKeyBinding, key) == 0xc);
static_assert(offsetof(PadKeyBinding, count) == 0x10);
static_assert(offsetof(PadKeyBinding, actions) == 0x14);
static_assert(offsetof(PadTarget, flags) == 0x1c);
static_assert(offsetof(PadTarget, keys) == 0x3c);
static_assert(offsetof(DirectionCombination, axis) == 2);
static_assert(sizeof(DirectionCombination) == 4);

constexpr unsigned kPadEventCount = 19;
constexpr unsigned kDirectionCount = 8;
constexpr unsigned kFirstHeldEvent = 7;
constexpr unsigned kLastHeldEvent = 8;

constinit const volatile unsigned kDirectionMessageKeys[] = {
    0x72619778u, 0x6fd81b16u, 0xb5971bf1u, 0xab1a49c9u,
    0x911c0a4bu, 0x79891376u, 0x9120409eu, 0x6ffb6f23u
};

constinit const volatile DirectionCombination kDirectionCombinations[] = {
    {0, 2, 7}, {0, 3, 1}, {1, 2, 5}, {1, 3, 3},
    {0, 0xff, 0}, {2, 0xff, 6}, {1, 0xff, 4}, {3, 0xff, 2}
};

// 0x005C2556 indexes all 19 keys, including the seven that followed the
// first copied label. The hold lookup at 0x005C249F uses only events 7 and 8.
constinit const volatile unsigned kPressedMessageKeys[] = {
    0u, 0u, 0u, 0u, 0x406415e3u,
    0x911ab364u, 0xb5af2461u, 0x5073ef13u, 0xd9feec59u, 0xc519bfbfu,
    0xc519bfc0u, 0xc519bfc1u, 0xc519bfc2u, 0xc519bfc3u, 0xc519bfc4u,
    0xc519bfc5u, 0xc519bfc6u, 0xc519bfc7u, 0xc519bfc8u
};

constinit const volatile unsigned kHeldMessageKeys[] = {0x447315afu, 0x20ad4eb5u};

constinit const volatile unsigned kReleasedMessageKeys[] = {
    0u, 0u, 0u, 0u, 0xc12e9e27u,
    0xc2f8fcc8u, 0xebfcda65u, 0x091dcd57u, 0x7a39195du, 0xd4671f83u,
    0xd871b0a4u, 0xdc7c41c5u, 0xe086d2e6u, 0xe4916407u, 0xe89bf528u,
    0xeca68649u, 0xf0b1176au, 0xf4bba88bu, 0xf8c639acu
};

static_assert(sizeof(kDirectionMessageKeys) == kDirectionCount * sizeof(unsigned));
static_assert(sizeof(kDirectionCombinations) == kDirectionCount * sizeof(DirectionCombination));
static_assert(sizeof(kPressedMessageKeys) == kPadEventCount * sizeof(unsigned));
static_assert(sizeof(kHeldMessageKeys) == (kLastHeldEvent - kFirstHeldEvent + 1) * sizeof(unsigned));
static_assert(sizeof(kReleasedMessageKeys) == kPadEventCount * sizeof(unsigned));

unsigned Bit(unsigned index) {
    return 1u << (index & 31u);
}

Byte PadBit(Byte index) {
    return static_cast<Byte>(Bit(index));
}

void* Word(unsigned value) {
    return reinterpret_cast<void*>(value);
}

PadKeyBinding* FindKey(PadKeyBinding* node, unsigned key) {
    while (node != nullptr) {
        auto* const fields = static_cast<volatile PadKeyBinding*>(node);
        if (fields->key == key) {
            return node;
        }
        node = fields->next;
    }
    return nullptr;
}

PadKeyBinding* TargetKey(void* target, unsigned key) {
    return FindKey(static_cast<volatile PadTarget*>(target)->keys, key);
}

PadKeyBinding* PackageKey(FEPackage* package, unsigned key) {
    return FindKey(static_cast<PadKeyBinding*>(
        static_cast<volatile FEPackage*>(package)->field_5c), key);
}

void Queue(FEngine* engine, unsigned key, void* second, FEPackage* package,
           void* fourth, unsigned pads) {
    engine->QueueMessage(Word(key), second, package, fourth, Word(pads));
}

// One invocation owns only its private event arrays. The package reference
// borrows S+4 of the actual incoming packet and is reloaded at native boundaries.
class PackagePadDispatch {
public:
    PackagePadDispatch(FEngine* engine, FEPackage* const volatile& package)
        : engine_(engine), package_(package) {}

    void Run() {
        if (!HasActivity()) {
            return;
        }
        DispatchButtons();
        GatherDirections();
        DispatchNavigation();
    }

private:
    struct EventChanges {
        unsigned pressed = 0;
        unsigned released = 0;
        unsigned held = 0;
    };

    FEngine* engine_;
    FEPackage* const volatile& package_;
    unsigned holdTime_[kPadEventCount] = {};
    Byte pressed_[kPadEventCount] = {};
    Byte released_[kPadEventCount] = {};
    Byte held_[kPadEventCount] = {};
    unsigned directions_ = 0;

    volatile FEngine* Fields() const {
        return engine_;
    }

    FEPackage* CurrentPackage() const {
        return package_;
    }

    FEJoyPad* Pad(Byte index) const {
        auto* const base = static_cast<FEJoyPad*>(Fields()->field_4);
        return base + index;
    }

    bool HasActivity() const {
        const unsigned mask = static_cast<volatile FEPackage*>(CurrentPackage())->messageMask;
        if (mask == 0u || Fields()->field_d0 == 0u) {
            return false;
        }
        const unsigned count = Fields()->field_d0;
        Byte any = 0;
        Byte index = 0;
        do {
            if ((mask & Bit(index)) != 0u) {
                auto* const pad = static_cast<volatile FEJoyPad*>(Pad(index));
                const unsigned current = pad->currentMask;
                const unsigned previous = pad->previousMask;
                any |= (current | previous) != 0u ? 1u : 0u;
            }
            ++index;
        } while (index < count);
        return any != 0;
    }

    void KeepLonger(unsigned event, FEJoyPad* pad, unsigned mask) {
        const unsigned first = pad->SmallestCounter(mask);
        if (holdTime_[event] <= first) {
            holdTime_[event] = pad->SmallestCounter(mask);
        }
    }

    void GatherEvent(unsigned event, unsigned padMask, bool alternate,
                     EventChanges& changes) {
        const unsigned bit = Bit(event);
        const unsigned sampleBit = alternate ? 0x40u : bit;
        for (Byte index = 0; index < Fields()->field_d0; ++index) {
            if ((padMask & Bit(index)) == 0u) {
                continue;
            }
            FEJoyPad* const pad = Pad(index);
            auto* const fields = static_cast<volatile FEJoyPad*>(pad);
            // The accept alias reads only the low bytes; ordinary events read words.
            auto current = [&]() -> unsigned {
                return alternate
                    ? *reinterpret_cast<volatile Byte*>(&fields->currentMask)
                    : fields->currentMask;
            };
            auto previous = [&]() -> unsigned {
                return alternate
                    ? *reinterpret_cast<volatile Byte*>(&fields->previousMask)
                    : fields->previousMask;
            };
            if ((current() & sampleBit) == sampleBit &&
                (previous() & sampleBit) != sampleBit) {
                changes.pressed |= bit;
                pressed_[event] |= PadBit(index);
            }
            if ((current() & sampleBit) != sampleBit &&
                (previous() & sampleBit) == sampleBit) {
                changes.released |= bit;
                released_[event] |= PadBit(index);
            }
            if ((current() & sampleBit) == sampleBit &&
                (previous() & sampleBit) == sampleBit) {
                changes.held |= bit;
                KeepLonger(event, pad, sampleBit);
                held_[event] |= PadBit(index);
            }
        }
    }

    void FreshTargetPair(unsigned key, void* target, unsigned pads) {
        FEPackage* package = CurrentPackage();
        Queue(engine_, key, nullptr, package, target, pads);
        package = CurrentPackage();
        Queue(engine_, key, target, package, Word(0xfffffffbu), pads);
    }

    void FreshPackagePair(unsigned key, unsigned pads) {
        FEPackage* package = CurrentPackage();
        Queue(engine_, key, nullptr, package, Word(0xfffffffdu), pads);
        package = CurrentPackage();
        Queue(engine_, key, nullptr, package, Word(0xfffffffbu), pads);
    }

    void Announce(unsigned key, void* target, unsigned pads) {
        if (target != nullptr && TargetKey(target, key) != nullptr) {
            FreshTargetPair(key, target, pads);
        } else if (PackageKey(CurrentPackage(), key) != nullptr) {
            FreshPackagePair(key, pads);
        }
    }

    void DispatchAccept(void* target) {
        Fields()->unk_80[4] = reinterpret_cast<unsigned>(target);
        if (target != nullptr && TargetKey(target, 0x0c407210u) != nullptr) {
            const unsigned pads = pressed_[4];
            FEPackage* package = CurrentPackage();
            void* focus = static_cast<volatile FEPackage*>(package)->field_8c;
            Queue(engine_, 0x0c407210u, nullptr, package, focus, pads);
            package = CurrentPackage();
            focus = static_cast<volatile FEPackage*>(package)->field_8c;
            Queue(engine_, 0x0c407210u, focus, package, Word(0xfffffffbu), pads);
        } else if (PackageKey(CurrentPackage(), 0x406415e3u) != nullptr) {
            FreshPackagePair(0x406415e3u, pressed_[4]);
        }
    }

    void DispatchRelease(unsigned event, void* target) {
        const unsigned pads = released_[event];
        unsigned key = kReleasedMessageKeys[event];
        if (Fields()->unk_80[event] == reinterpret_cast<unsigned>(target) && target != nullptr) {
            Fields()->unk_80[event] = 0;
            if (event == 4u) {
                key = 0x936a6a7fu;
            }
            if (TargetKey(target, key) != nullptr) {
                FreshTargetPair(key, target, pads);
            }
        }
        if (PackageKey(CurrentPackage(), key) != nullptr) {
            // Release fallback captures the package once for both messages.
            FEPackage* const package = CurrentPackage();
            Queue(engine_, key, nullptr, package, Word(0xfffffffdu), pads);
            Queue(engine_, key, nullptr, package, Word(0xfffffffbu), pads);
        }
    }

    void PumpPending() {
        if (Fields()->messages.count != 0u) {
            engine_->ProcessMessageQueue();
        }
    }

    void DispatchButtons() {
        for (unsigned event = 4; event < kPadEventCount; ++event) {
            auto* const package = static_cast<volatile FEPackage*>(CurrentPackage());
            if (package->unk_28 == 0u) {
                break;
            }
            const unsigned mask = package->messageMask;
            EventChanges changes;
            GatherEvent(event, mask, false, changes);
            if (event == 4u &&
                static_cast<volatile FEPackage*>(CurrentPackage())->field_17 != 0u) {
                GatherEvent(event, mask, true, changes);
            }
            if ((changes.pressed | changes.released | changes.held) == 0u) {
                continue;
            }
            void* const target = static_cast<volatile FEPackage*>(CurrentPackage())->field_8c;
            const unsigned bit = Bit(event);
            if (event == 4u) {
                if ((changes.pressed & bit) != 0u) {
                    DispatchAccept(target);
                }
            } else {
                if ((event == kFirstHeldEvent || event == kLastHeldEvent) && (changes.held & bit) != 0u) {
                    const unsigned pads = pressed_[event];
                    Announce(kHeldMessageKeys[event - kFirstHeldEvent], target, pads);
                }
                if ((changes.pressed & bit) != 0u) {
                    const unsigned pads = pressed_[event];
                    Fields()->unk_80[event] = reinterpret_cast<unsigned>(target);
                    Announce(kPressedMessageKeys[event], target, pads);
                }
            }
            if ((changes.released & bit) != 0u) {
                DispatchRelease(event, target);
            }
            PumpPending();
        }
    }

    void GatherDirections() {
        auto* const package = static_cast<volatile FEPackage*>(CurrentPackage());
        const unsigned mask = package->messageMask;
        const Byte live = package->unk_28;
        for (unsigned event = 0; event < 4 && live != 0; ++event) {
            const unsigned bit = Bit(event);
            for (Byte index = 0; index < Fields()->field_d0; ++index) {
                if ((mask & Bit(index)) == 0u) {
                    continue;
                }
                FEJoyPad* const pad = Pad(index);
                auto* const fields = static_cast<volatile FEJoyPad*>(pad);
                if ((fields->currentMask & bit) == bit && (fields->previousMask & bit) != bit) {
                    directions_ |= bit;
                    pressed_[event] |= PadBit(index);
                }
                if ((fields->currentMask & bit) == bit && (fields->previousMask & bit) == bit) {
                    KeepLonger(event, pad, bit);
                    held_[event] |= PadBit(index);
                }
            }
        }
    }

    void PublishRepeat(const volatile DirectionCombination* entry, unsigned delay) {
        Fields()->repeatDebits[entry->first] = delay;
        const Byte second = entry->second;
        if (second != 0xffu) {
            Fields()->repeatDebits[second] = delay;
        }
        if (entry->second != 0xffu) {
            const Byte first = entry->first;
            const Byte next = entry->second;
            holdTime_[first] = 0;
            holdTime_[next] = 0;
            Fields()->field_30 = Fields()->field_30 | Bit(next) | Bit(first);
        } else {
            const Byte first = entry->first;
            holdTime_[first] = 0;
            Fields()->field_30 = Fields()->field_30 | Bit(first);
        }
    }

    bool RetainsFocus(PadKeyBinding* node) {
        auto* const fields = static_cast<volatile PadKeyBinding*>(node);
        const unsigned count = fields->count;
        if (count != 0u) {
            auto* action = static_cast<volatile PadKeyAction*>(fields->actions);
            for (unsigned i = 0; i < count; ++i, ++action) {
                if (action->kind == 0x104u) {
                    return true;
                }
            }
        }
        return false;
    }

    void* FindNext(FEPackage* package, void* target, unsigned index) {
        const unsigned lanes = Fields()->field_cc;
        void* const context = Fields()->field_108;
        return FindNearestAlongAxis_5b9640(&package->field_90, target,
                                           static_cast<int>(index), context, lanes);
    }

    void ReleasePressed(void* target, FEPackage* package) {
        for (unsigned event = 4; event < kPadEventCount; ++event) {
            if (Fields()->unk_80[event] == 0u) {
                continue;
            }
            Fields()->unk_80[event] = 0;
            unsigned key = kReleasedMessageKeys[event];
            if (event == 4u) {
                key = 0x936a6a7fu;
            }
            if (TargetKey(target, key) != nullptr) {
                Queue(engine_, key, nullptr, package, target, released_[event]);
                Queue(engine_, key, target, package, Word(0xfffffffbu), released_[event]);
            }
        }
    }

    void TransferFocus(FEPackage* package, void* next) {
        auto* const fields = static_cast<volatile FEPackage*>(package);
        void* focus = fields->field_8c;
        if (focus != nullptr) {
            auto* owner = static_cast<FEngine*>(fields->field_30);
            Queue(owner, 0x55d1e635u, nullptr, package, focus, 0);
            focus = fields->field_8c;
            owner = static_cast<FEngine*>(fields->field_30);
            Queue(owner, 0x55d1e635u, focus, package, Word(0xfffffffbu), 0);
        }
        auto* owner = static_cast<FEngine*>(fields->field_30);
        Queue(owner, 0xabc08912u, nullptr, package, next, 0);
        owner = static_cast<FEngine*>(fields->field_30);
        Queue(owner, 0xabc08912u, next, package, Word(0xfffffffbu), 0);
        fields->field_8c = next;
    }

    void Navigate(const volatile DirectionCombination* entry, void* target, unsigned pads) {
        const unsigned initialIndex = entry->axis;
        if (target == nullptr) {
            FEPackage* const package = CurrentPackage();
            const unsigned key = kDirectionMessageKeys[initialIndex];
            if (PackageKey(package, key) != nullptr) {
                Queue(engine_, key, nullptr, package, Word(0xfffffffdu), pads);
                Queue(engine_, key, nullptr, package, Word(0xfffffffbu), pads);
            }
            return;
        }
        const unsigned key = kDirectionMessageKeys[initialIndex];
        PadKeyBinding* const node = TargetKey(target, key);
        FEPackage* package;
        void* next = nullptr;
        if (node != nullptr) {
            package = CurrentPackage();
            Queue(engine_, key, nullptr, package, target, pads);
            if ((static_cast<volatile PadTarget*>(target)->flags & 0x80000u) == 0u &&
                !RetainsFocus(node)) {
                const unsigned lanes = Fields()->field_cc;
                void* const context = Fields()->field_108;
                const unsigned index = entry->axis;
                next = FindNearestAlongAxis_5b9640(&package->field_90, target,
                                                   static_cast<int>(index), context, lanes);
            }
        } else {
            const unsigned flags = static_cast<volatile PadTarget*>(target)->flags;
            package = CurrentPackage();
            if ((flags & 0x80000u) == 0u) {
                next = FindNext(package, target, initialIndex);
            }
            Queue(engine_, key, nullptr, package, Word(0xfffffffdu), pads);
        }
        Queue(engine_, key, target, package, Word(0xfffffffbu), pads);
        if (next != nullptr) {
            ReleasePressed(target, package);
            TransferFocus(package, next);
        }
    }

    void DispatchNavigation() {
        for (unsigned combo = 0; combo < kDirectionCount; ++combo) {
            auto* const package = static_cast<volatile FEPackage*>(CurrentPackage());
            if (package->unk_28 == 0u) {
                return;
            }
            void* const target = package->field_8c;
            auto* const entry = &kDirectionCombinations[combo];
            const unsigned first = entry->first;
            const unsigned second = entry->second;
            unsigned time;
            unsigned fresh;
            unsigned pads;
            if (second != 0xffu) {
                const unsigned a = holdTime_[first];
                const unsigned b = holdTime_[second];
                time = a < b ? a : b;
                fresh = (directions_ >> (second & 31u)) & (directions_ >> (first & 31u));
                pads = (pressed_[second] & pressed_[first]) | (held_[second] & held_[first]);
            } else {
                time = holdTime_[first];
                pads = pressed_[first] | held_[first];
                fresh = directions_ >> (first & 31u);
            }
            fresh &= 1u;
            const unsigned bit = Bit(combo);
            const unsigned delay = (Fields()->field_28 & bit) != 0u ? 120u : 320u;
            bool fire;
            if (time >= delay) {
                if (time != 0u) {
                    Fields()->field_2c = Fields()->field_2c | bit;
                }
                fire = true;
            } else if (fresh != 0u) {
                fire = time == 0u;
            } else {
                if (time == 0u) {
                    Fields()->field_2c = Fields()->field_2c & ~bit;
                }
                fire = false;
            }
            if (!fire) {
                PumpPending();
                continue;
            }
            PublishRepeat(entry, delay);
            Navigate(entry, target, pads);
            return;
        }
    }
};
}  // namespace

void FEngine::DispatchPackagePadEventsBorrowed(FEPackage* const volatile& package) {
    PackagePadDispatch(this, package).Run();
}
}  // namespace nfs::frontend
