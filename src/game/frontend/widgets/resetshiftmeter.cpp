#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/original_data/split_record_addresses.h"
#include "game/input/replay/session.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/engine/fengine.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/screens/ui_date_menu.h"
#include "game/frontend/legacy/shiftupdater.h"
#include "game/frontend/screens/menuzonetrigger.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL UIMemcardBase_HandleAutoSaveError(void* self);
void PublishField_515c00(void* field, unsigned value);
}  // namespace nfs::frontend


namespace nfs::frontend {

bool Matches_514da0(const void* object, const void* expected);
void SelectEntryByKey(void* self, const void* key, char alsoClear);
void MarkSubtree(void* node);
void ClearSubtree(void* node);
void* SelectByName(const char* name, const void* key);
void* NFS_THISCALL Dispatch_4ae8f0(void* self, int code);

}  // namespace nfs::frontend

namespace nfs::frontend {
void NFS_THISCALL ClampDate_573e90(void* self, int index);

}  // namespace nfs::frontend

namespace nfs::str {

unsigned HashUpperUnsigned(const char* text);

}  // namespace nfs::str

namespace nfs::sweep31 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}


const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

void* Global(unsigned address) { return *reinterpret_cast<void**>(address); }

// The one shape the whole animation-state half of this batch is made of: if
// the node is not already showing `expected`, tell it to show it. The
// original spells the pair out at every site, including the two separate
// calls into the string hash where the same literal is hashed twice.
void SelectUnless(void* node, unsigned expected) {
    if (!::nfs::frontend::Matches_514da0(node,
                                         reinterpret_cast<const void*>(expected))) {
        ::nfs::frontend::SelectEntryByKey(
            node, reinterpret_cast<const void*>(expected), 1);
    }
}

// The same with a second state that also counts as "already there".
void SelectUnlessEither(void* node, unsigned expected, unsigned alsoAllowed) {
    if (::nfs::frontend::Matches_514da0(node,
                                        reinterpret_cast<const void*>(expected))) {
        return;
    }
    if (::nfs::frontend::Matches_514da0(
            node, reinterpret_cast<const void*>(alsoAllowed))) {
        return;
    }
    ::nfs::frontend::SelectEntryByKey(node,
                                      reinterpret_cast<const void*>(expected), 1);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00569190. Put the whole shift-meter widget tree back into its resting
// state: the two nodes the object owns at +0x3C and +0x40, the four named
// children of the screen at +0x10, and the node at +0x38.
//
// The last of the seven runs the test the other way round on purpose: the
// first six select the resting state when the node is not already in it, and
// this one selects it only when the node *is* already in 0x5079C8F8. The
// bytes are `test al,al; je` against `test al,al; jne` and there is nothing
// else to read them by.
void NFS_THISCALL ResetShiftMeter_569190(void* self) {
    auto* const menuzonetrigger = static_cast<::nfs::frontend::MenuZoneTrigger*>(self);
    SelectUnlessEither(menuzonetrigger->field_3c, 0x033113acu, 0x0016a259u);
    SelectUnlessEither(menuzonetrigger->field_40, 0x033113acu, 0x0016a259u);

    static constexpr unsigned kChildren[4] = {0x0a729b1bu, 0x717c82aeu,
                                              0xa206a0b4u, 0x7180b901u};
    for (unsigned index = 0; index < 4u; ++index) {
        void* const child = ::nfs::frontend::SelectByName(
            reinterpret_cast<const char*>(menuzonetrigger->field_10),
            reinterpret_cast<const void*>(kChildren[index]));
        if (child != nullptr) {
            SelectUnlessEither(child, 0x033113acu, 0x001744b3u);
        }
    }

    if (::nfs::frontend::Matches_514da0(
            menuzonetrigger->field_38, reinterpret_cast<const void*>(0x5079c8f8u))) {
        ::nfs::frontend::SelectEntryByKey(
            menuzonetrigger->field_38, reinterpret_cast<const void*>(0x033113acu), 1);
    }
}

// ---------------------------------------------------------------------------
// 0x00569370. Reset the meter as above, then light one node. `which` picks
// the named child through the four-entry table at 0x00569450; zero means the
// object's own node at +0x38 instead. `node`, when given, is put into
// 0x5079C8F8 first and independently of that choice.
//
// The table order is not the order the constants appear in the body:
// 3 selects 0x7180B901 and 4 selects 0xA206A0B4.
void NFS_THISCALL LightShiftMeter_569370(void* self, int which, void* node) {
    ResetShiftMeter_569190(self);

    if (node != nullptr) {
        SelectUnlessEither(node, 0x5079c8f8u, 0x0280164fu);
    }

    if (which != 0) {
        unsigned key = 0u;
        switch (which) {
            case 1: key = 0x0a729b1bu; break;
            case 2: key = 0x717c82aeu; break;
            case 3: key = 0x7180b901u; break;
            case 4: key = 0xa206a0b4u; break;
            default: break;
        }
        void* const child = ::nfs::frontend::SelectByName(
            reinterpret_cast<const char*>(At<void*>(self, 0x10)),
            reinterpret_cast<const void*>(key));
        if (child == nullptr) {
            return;
        }
        if (::nfs::frontend::Matches_514da0(
                child, reinterpret_cast<const void*>(0x5079c8f8u))) {
            return;
        }
        ::nfs::frontend::SelectEntryByKey(
            child, reinterpret_cast<const void*>(0x5079c8f8u), 1);
    } else {
        if (::nfs::frontend::Matches_514da0(
                At<void*>(self, 0x38),
                reinterpret_cast<const void*>(0x5079c8f8u))) {
            return;
        }
        ::nfs::frontend::SelectEntryByKey(
            At<void*>(self, 0x38), reinterpret_cast<const void*>(0x5079c8f8u), 1);
    }

    ::nfs::frontend::Dispatch_4ae8f0(Global(NFS_AT(bss_00911FA8)), 0x13);
}

// ---------------------------------------------------------------------------
// 0x00569780. Shift meter, one frame, in two independent halves.
//
// The first half paints the needle from the gear state at +0x50: three and
// four are the blue and green bands, five splits on the overheat fraction at
// +0x60, and anything below three -- or the suppression byte at +0x5C --
// leaves both nodes marked rather than cleared.
//
// The second half fires the "how good was that shift" caption once, when the
// counters at +0x4C, +0x54 and +0x58 agree, and clears +0x54 behind itself.
//
// The stack argument is not read; the original ends on `ret 4`.
void NFS_THISCALL ShiftUpdater_Update(void* self, void*) {
    auto* const shiftUpdater = static_cast<::nfs::frontend::ShiftUpdater*>(self);
    const int state = shiftUpdater->field_50;
    if (state < 3 || shiftUpdater->field_5c != 0u) {
        ::nfs::frontend::MarkSubtree(shiftUpdater->field_38);
        ::nfs::frontend::MarkSubtree(shiftUpdater->field_3c);
    } else if (state == 3) {
        SelectUnless(shiftUpdater->field_38,
                     ::nfs::str::HashUpperUnsigned(Text(NFS_AT(rdata_008A0600))));
        ::nfs::frontend::ClearSubtree(shiftUpdater->field_38);
        ::nfs::frontend::MarkSubtree(shiftUpdater->field_3c);
    } else if (state == 4) {
        SelectUnless(shiftUpdater->field_38,
                     ::nfs::str::HashUpperUnsigned(Text(NFS_AT(rdata_008A05F4))));
        ::nfs::frontend::ClearSubtree(shiftUpdater->field_38);
        ::nfs::frontend::MarkSubtree(shiftUpdater->field_3c);
    } else if (state == 5) {
        if (shiftUpdater->field_60 > Constant(NFS_AT(data_008F3C40))) {  // 0.5
            SelectUnless(shiftUpdater->field_3c,
                         ::nfs::str::HashUpperUnsigned(Text(NFS_AT(rdata_008A0524))));
            ::nfs::frontend::MarkSubtree(shiftUpdater->field_38);
            ::nfs::frontend::ClearSubtree(shiftUpdater->field_3c);
        } else {
            SelectUnless(shiftUpdater->field_38,
                         ::nfs::str::HashUpperUnsigned(Text(NFS_AT(rdata_008A05E8))));
            ::nfs::frontend::ClearSubtree(shiftUpdater->field_38);
            ::nfs::frontend::MarkSubtree(shiftUpdater->field_3c);
        }
    }

    if (shiftUpdater->field_4c <= 2) {
        return;
    }
    if (shiftUpdater->field_54 <= 0) {
        return;
    }
    const int grade = shiftUpdater->field_58;
    if (grade < 1) {
        return;
    }
    if (shiftUpdater->field_5c != 0u) {
        return;
    }

    using PairFn = void(void*, unsigned);
    unsigned caption = 0u;
    unsigned tint = 0u;
    switch (grade) {
        case 1: tint = 0x2202b5b9u; caption = NFS_AT(rdata_008A05E0); break;  // EARLY
        case 2: tint = 0x27d2dd45u; caption = NFS_AT(rdata_008A05D8); break;  // GOOD
        case 3: tint = 0x0598b065u; caption = NFS_AT(rdata_008A05D0); break;  // PERFECT
        case 4: tint = 0xdf61b3e5u; caption = NFS_AT(overrevShiftMeterCaption); break;  // OVERREV
        default: break;
    }
    if (caption != 0u) {
        ::nfs::Named<PairFn>(&::nfs::frontend::PublishField_515c00)(shiftUpdater->field_44, tint);
        ::nfs::Named<PairFn>(&::nfs::frontend::PublishField_515c00)(shiftUpdater->field_48, tint);
        ::nfs::frontend::SelectEntryByKey(
            shiftUpdater->field_40,
            reinterpret_cast<const void*>(
                ::nfs::str::HashUpperUnsigned(Text(caption))),
            1);
    }

    ::nfs::frontend::MarkSubtree(shiftUpdater->field_38);
    shiftUpdater->field_54 = 0;
}

// ---------------------------------------------------------------------------
// 0x00560CE0. Slot sixteen of vtable 0x0089CD78: the screen has just come up.
//
// It sets two flags on the session object at 0x0091CB20 and then goes one of
// two ways. With the byte at +0x22 set, either the mode nibble of 0x0091CBAC
// is 0xB0 or there is an object at +0xCC -- and that object, null or not, is
// handed on as a tail call; otherwise a fixed seven-argument notification
// goes out. With +0x22 clear it clears a one-shot flag on the world object
// and, if bit four of +0x12C is up, walks the list at +0xD8 of the manager at
// 0x0091CADC.
//
// The tail call leaves its answer in eax and the original's `ret` carries it
// out, but the one direct caller (0x00560DC0) drops it on the floor, so this
// stays void.
void EnterScreen_560ce0() {
    if (::nfs::replay::CaptureStateWord() != 0u) {
        ::nfs::CodeAt<void(int, int, int)>(0x00660200u)(0xf, 8, 9);
    }

    void* session = Global(NFS_AT(bss_0091CB20));
    At<unsigned char>(session, 0x17) = 1u;
    session = Global(NFS_AT(bss_0091CB20));
    if (At<int>(session, 0x40) == 3) {
        At<unsigned char>(session, 0x1b) = 1u;
        session = Global(NFS_AT(bss_0091CB20));
    }

    if (At<unsigned char>(session, 0x22) != 0u) {
        const unsigned mode = *reinterpret_cast<unsigned*>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) & 0xf0u;
        void* const target = At<void*>(session, 0xcc);
        if (static_cast<unsigned char>(mode) == 0xb0u || target != nullptr) {
            ::nfs::Named<void NFS_THISCALL(void*)>(&::nfs::frontend::UIMemcardBase_HandleAutoSaveError)(target);
            return;
        }
        ::nfs::frontend::MainMenuTransition::RequestWords(
            0, 0, 0x91, 0, 0, 0, 0);
        return;
    }

    void* world = At<void*>(Global(NFS_AT(bss_0091CF90)), 0x10);
    if (At<unsigned char>(world, 0x38) != 0u) {
        At<unsigned char>(session, 0x24) = 1u;
    }
    world = At<void*>(Global(NFS_AT(bss_0091CF90)), 0x10);
    At<unsigned char>(world, 0x38) = 0u;

    const unsigned bits = At<unsigned>(Global(NFS_AT(bss_0091CF90)), 0x12c) >> 4;
    if ((bits & 1u) == 0u) {
        return;
    }

    void* const manager = Global(NFS_AT(publishedFrontendController));
    // The original adds 0xD8 to the manager's own field and then tests the sum
    // against zero, which is why this goes through an integer.
    void* const head = reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(At<void*>(manager, 0x0)) + 0xd8u);
    if (head == nullptr) {
        return;
    }
    void* node = At<void*>(head, 0x8);
    while (node != nullptr) {
        static_cast<::nfs::frontend::FEngine*>(At<void*>(manager, 0x0))->QueueMessage(
            reinterpret_cast<void*>(0x7e998e5eu), nullptr, node,
            reinterpret_cast<void*>(0xffffffffu), nullptr);
        node = At<void*>(node, 0x4);
    }
}

// ---------------------------------------------------------------------------
// 0x005734E0. Cross-fade the two packed colours at +0xF4 and +0xF8 of the
// widget and hand the result to the sprite at target+0x10. `mix` is the
// fraction of the second one; each channel is `from * (1 - mix) + to * mix`
// truncated toward zero, which is what the CRT's _ftol at 0x007C4B80 does.
//
// The clamps the original spells out around each truncation cannot fire: it
// takes the low byte of the result before comparing, so the value is already
// 0..255. They are written out anyway because they are in the bytes.
//
// The alpha channel is overridden with 0x96 when the byte at target+0x20 is
// set, and the four channels are packed alpha-first.


// ---------------------------------------------------------------------------
// 0x00574020. One click of the date spinner. +0x48 names the field under the
// cursor, +0x2C is the array of field ids, and +0x3C and +0x38 are the ids of
// the month and day fields; the date itself is the day at +0x4C, the month at
// +0x50 and the sixteen-bit year at +0x54 with its ceiling at +0x56.
//
// Every path ends in a tail call to 0x00573E90 with the field index doubled,
// plus one when the click was a decrement. A `delta` that is neither +1 nor
// -1 returns without calling at all.
//
// The month length comes from the byte table at 0x00574268 (and its identical
// twin at 0x00574280), read here as three cases: 31, February, 30. February
// is 29 in a leap year and 28 otherwise, by the full rule.
void NFS_THISCALL StepDateField_574020(void* self, int delta) {
    auto* const object = static_cast<::nfs::frontend::UIDateMenu*>(self);
    const int field = At<int>(self, 0x48);
    const int id = At<int>(self, 0x2c + static_cast<unsigned>(field) * 4u);

    static constexpr unsigned char kMonthKind[12] = {0, 1, 0, 2, 0, 2,
                                                     0, 0, 2, 0, 2, 0};

    if (delta == 1) {
        if (id == At<int>(self, 0x3c)) {
            const int month = ++At<int>(self, 0x50);
            if (month > 0xc) {
                At<int>(self, 0x50) = 1;
            }
        } else if (id == At<int>(self, 0x38)) {
            const int day = ++At<int>(self, 0x4c);
            const unsigned index = static_cast<unsigned>(At<int>(self, 0x50)) - 1u;
            if (index <= 0xbu) {
                switch (kMonthKind[index]) {
                    case 0:
                        if (day > 0x1f) {
                            At<int>(self, 0x4c) = 1;
                        }
                        break;
                    case 1: {
                        if (day != 0x1d) {
                            if (day > 0x1d) {
                                At<int>(self, 0x4c) = 1;
                            }
                            break;
                        }
                        const int year = At<unsigned short>(self, 0x54);
                        const bool leap =
                            (year % 4) == 0 &&
                            ((year % static_cast<int>(::nfs::Opaque(100u))) != 0 ||
                             (year % static_cast<int>(
                                  ::nfs::Opaque(400u))) == 0);
                        if (!leap) {
                            At<int>(self, 0x4c) = 1;
                        }
                        break;
                    }
                    default:
                        if (day > 0x1e) {
                            At<int>(self, 0x4c) = 1;
                        }
                        break;
                }
            }
        } else {
            ++At<short>(self, 0x54);
            if (At<unsigned short>(self, 0x54) > object->field_56) {
                At<short>(self, 0x54) = 0x76c;
            }
        }
        ::nfs::frontend::ClampDate_573e90(self, field * 2);
        return;
    }

    if (delta != -1) {
        return;
    }

    if (id == At<int>(self, 0x3c)) {
        const int month = --At<int>(self, 0x50);
        if (month < 1) {
            At<int>(self, 0x50) = 0xc;
        }
    } else if (id == At<int>(self, 0x38)) {
        const int day = --At<int>(self, 0x4c);
        if (day < 1) {
            const unsigned index = static_cast<unsigned>(At<int>(self, 0x50)) - 1u;
            if (index <= 0xbu) {
                switch (kMonthKind[index]) {
                    case 0:
                        At<int>(self, 0x4c) = 0x1f;
                        break;
                    case 1: {
                        const int year = At<unsigned short>(self, 0x54);
                        const bool leap =
                            (year % 4) == 0 &&
                            ((year % static_cast<int>(::nfs::Opaque(100u))) != 0 ||
                             (year % static_cast<int>(
                                  ::nfs::Opaque(400u))) == 0);
                        At<int>(self, 0x4c) = leap ? 0x1d : 0x1c;
                        break;
                    }
                    default:
                        At<int>(self, 0x4c) = 0x1e;
                        break;
                }
            }
        }
    } else {
        --At<short>(self, 0x54);
        if (At<unsigned short>(self, 0x54) < 0x76cu) {
            At<short>(self, 0x54) = static_cast<short>(object->field_56);
        }
    }
    ::nfs::frontend::ClampDate_573e90(self, field * 2 + 1);
}


}  // namespace nfs::sweep31

NFS_BIND_CODE(0x00569190, nfs::sweep31::ResetShiftMeter_569190);
NFS_DIAGNOSTIC_CODE(0x00569190, nfs::sweep31::ResetShiftMeter_569190);
NFS_BIND_CODE(0x00569370, nfs::sweep31::LightShiftMeter_569370);
NFS_DIAGNOSTIC_CODE(0x00569370, nfs::sweep31::LightShiftMeter_569370);
NFS_BIND_CODE(0x00569780, nfs::sweep31::ShiftUpdater_Update);
NFS_DIAGNOSTIC_CODE(0x00569780, nfs::sweep31::ShiftUpdater_Update);
NFS_BIND_CODE(0x00560ce0, nfs::sweep31::EnterScreen_560ce0);
NFS_DIAGNOSTIC_CODE(0x00560ce0, nfs::sweep31::EnterScreen_560ce0);
NFS_BIND_CODE(0x00574020, nfs::sweep31::StepDateField_574020);
NFS_DIAGNOSTIC_CODE(0x00574020, nfs::sweep31::StepDateField_574020);
