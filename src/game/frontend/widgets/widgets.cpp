#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/widgets/fe_toggle_widget.h"
#include "game/frontend/manager/manager.h"
#include "game/text/game_language.h"
#include "core/hook.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "core/original.h"
#include "game/frontend/legacy/iconpanel.h"
#include "game/frontend/widgets/iconscroller.h"
#include "game/frontend/widgets/arrayscroller.h"
#include "game/frontend/legacy/class_008a139c.h"
#include "game/frontend/legacy/class_008a1450.h"
#include "game/frontend/legacy/ol_cu_enterbirthday.h"
#include "game/frontend/screens/uiwidgetmenu.h"
#include "game/frontend/screens/loading_button_keys.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void ElementExtent_515520(void* element, float* across, float* down);
void ElementOrigin_514fd0(void* element, float* across, float* down);
void PlaceElementCentre_525050(void* element, float across, float down);
void PlaceElementOrigin_524cc0(void* element, float across, float down);
}  // namespace nfs::frontend


// The 0x00572E80..0x00575550 stretch: the front-end widgets that sit between
// the screen records and the layout primitives at 0x00514FD0/0x00515520.
//
// Four shapes hold the file together. First, the broadcast handlers: read one
// object out of the widget, hand it to the announcer at 0x00524920 or to the
// tree walker at 0x00514D10 together with a name hash, and repeat that for the
// two or four objects the widget owns. Second, the geometry setters: fetch a
// pair of floats for a child through 0x00514FD0 or 0x00515520, shift it by the
// difference between the widget's own coordinate and its anchor, and hand the
// pair back through 0x00524CC0. Third, the key handlers: compare the first
// stack argument against one or two name hashes, and answer either -1 or the
// argument behind it. Fourth, three small pieces of arithmetic -- a date
// clamp, a grid snap and a star-mask formatter -- that touch no game state at
// all beyond the widget in ecx.
//
// Everything the originals call that is ours already is called by name: going
// through OriginalAt would meet our own jump at the callee's first byte and
// come straight back. The declarations below are copied from the definitions
// word for word so that a signature drifting apart is a build error.

namespace nfs::frontend {
}  // namespace nfs::frontend

namespace nfs::frontend {
void Sync_516f70();
}  // namespace nfs::frontend

namespace nfs::shape21 {
bool StateIsOneOfSix();
}  // namespace nfs::shape21

namespace nfs::str {
unsigned WideLength(const unsigned short* text);
unsigned HashUpperUnsigned(const char* text);
unsigned Length(const char* text);
}  // namespace nfs::str

namespace nfs::frontend {
void ClearSubtree(void* node);
void* NFS_THISCALL LookupName(void* self, const char* name);
void MarkSubtree(void* node);
void SelectEntryByKey(void* self, const void* key, char alsoClear);
void SetField24_515b90(void* object, unsigned value);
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

const void* Key(unsigned hash) {
    return reinterpret_cast<const void*>(hash);
}

// The four the game's own code still owns.
//
// 0x00514FD0 and 0x00515520 both read a pair of floats out of a screen record
// through a twelve-way jump table; 0x00524CC0 and 0x00525050 write a pair back
// the same way. 0x00515830 copies four words out of a record into the caller's
// buffer and answers that buffer. 0x00515D70 is the formatter: object, format
// string, then as many words as the format asks for -- spelled out per arity
// rather than declared variadic, because cdecl lays both out identically and a
// fixed list says how many words the original actually pushed.
using PairOut = void(void* record, float* first, float* second);
using PairIn = void(void* record, float first, float second);
using Format1 = int (void* object, const char* format, unsigned first);
using Format3 = int (void* object, const char* format, unsigned first,
                     unsigned second, unsigned third);
using Notify = void(void* first, void* second);

void GetOrigin(void* record, float* first, float* second) {
    ::nfs::Named<PairOut>(&::nfs::frontend::ElementOrigin_514fd0)(record, first, second);
}

void GetExtent(void* record, float* first, float* second) {
    ::nfs::Named<PairOut>(&::nfs::frontend::ElementExtent_515520)(record, first, second);
}

void SetOrigin(void* record, float first, float second) {
    ::nfs::Named<PairIn>(&::nfs::frontend::PlaceElementOrigin_524cc0)(record, first, second);
}

}  // namespace


// 0x00572FD0. One word out of the table at 0x0091D278, whose rows are five
// words wide: the row index arrives second, the column first.
unsigned Row_572fd0(int column, int row) {
    return *LoadingButtonKeys::Cell(static_cast<unsigned>(row), static_cast<unsigned>(column));
}

// 0x00573060. Fill the destination with as many asterisks as the text has
// characters, stopping one short of the given width, and terminate. The two
// bounds are separate: the width bound leaves the loop early, the length bound
// ends it, and both land on the same terminating store.
//
// The stores go through a volatile pointer on purpose. Written plainly the
// loop is a memset to GCC, and at -O3 it becomes one -- a call the original
// does not make.
void MaskWithStars_573060(char* destination, int width, const char* text) {
    if (width <= 0) {
        return;
    }
    volatile char* const out = destination;
    const int length = static_cast<int>(str::Length(text));
    int count = 0;
    if (length > 0) {
        const int last = width - 1;
        while (count != last) {
            out[count] = '*';
            ++count;
            if (count >= length) {
                break;
            }
        }
    }
    out[count] = '\0';
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using WideLengthFn = decltype(::nfs::str::WideLength);

// 0x005730A0. The same over a UTF-16 source: the count comes from the wide
// length, the output stays a byte string.
void MaskWithStars_5730a0(char* destination, int width,
                          const unsigned short* text) {
    if (width <= 0) {
        return;
    }
    volatile char* const out = destination;
    const int length = static_cast<int>(::nfs::Named<WideLengthFn>(&::nfs::str::WideLength)(
        text));
    int count = 0;
    if (length > 0) {
        const int last = width - 1;
        while (count != last) {
            out[count] = '*';
            ++count;
            if (count >= length) {
                break;
            }
        }
    }
    out[count] = '\0';
}

// 0x005730E0. Look the named record up in the registry at 0x0091CADC, park the
// value in its +0x34, and hand the same value to every link of the chain that
// hangs off its +0x4C. The chain is walked by +0x04 and is not checked for a
// cycle -- neither is the original.
void Broadcast_5730e0(const char* name, void* value) {
    void* const record = frontend::LookupName(NFS_OBJ(publishedFrontendController), name);
    if (record == nullptr) {
        return;
    }
    At<void*>(record, 0x34) = value;
    void* link = At<void*>(record, 0x4c);
    while (link != nullptr) {
        FEPackage::AdvanceObject(
            static_cast<FEPackage*>(record), static_cast<FEObject*>(link),
            reinterpret_cast<int>(value));
        link = At<void*>(link, 0x4);
    }
}

// 0x00573120. Publish the value at 0x0091CAD8 for the duration of one sync and
// take it back down afterwards. The read of 0x0091CAE0 between the two is the
// original's, and its answer goes nowhere: 0x00516F70 takes no arguments and
// sets up its own ecx.
void SyncWith_573120(void* value) {
    NFS_OBJ(bss_0091CAD8) = value;
    (void)FEManager::Current();
    frontend::Sync_516f70();
    NFS_OBJ(bss_0091CAD8) = nullptr;
}

// 0x00573170. Measure the record at +0x14 into the four floats at +0x18: the
// origin goes out as it stands, the two spans as absolute differences. Six
// stack slots carry the intermediates, and the order in which the four calls
// overwrite each other's outputs is what decides which pair ends up where --
// the second origin call reuses the slot the first extent call is about to
// take, so the sum at the end is not the pair the names would suggest.
//
// With no record the four calls are skipped, the three carried slots stay zero
// and the running total keeps the constant loaded at entry, which is 0.0f --
// so all four fields come out zero.
void NFS_THISCALL Measure_573170(void* self) {
    float low = 0.0f;
    float mid = 0.0f;
    float high = 0.0f;
    float total = NFS_OBJ(sharedFloatZero);
    void* const record = At<void*>(self, 0x14);
    if (record != nullptr) {
        float first = 0.0f;
        float second = 0.0f;
        float third = 0.0f;
        GetOrigin(record, &second, &first);
        mid = first;
        GetOrigin(record, &high, &second);
        low = high;
        GetExtent(record, &second, &third);
        high = second + high;
        GetExtent(record, &third, &second);
        total = second + first;
    }
    At<float>(self, 0x18) = low;
    At<float>(self, 0x1c) = mid;
    At<float>(self, 0x20) = __builtin_fabsf(low - high);
    At<float>(self, 0x24) = __builtin_fabsf(mid - total);
}


// 0x005733B0. Half of +0xCC against +0xD4: outside the band the subtree is
// marked, inside it is cleared. Both tests come off the same x87 stack, and
// the second one is only reached when the first says no -- an unordered
// compare therefore lands on the clearing arm, which is what `test ah,5`
// followed by `jnp` says and not what the mnemonics suggest.


// Only the dispatch prefix is shared with the embedded four-hash record.
struct WidgetHashRecordDispatch { unsigned table; };

__attribute__((naked, noipa))
void NFS_THISCALL RestoreWidgetHashRecord(WidgetHashRecordDispatch*) {
    asm volatile("movl $%c[table],(%%ecx)\n\tret"
                 : : [table] "i"(NFS_AT(rdata_0089B0F4, 0x18)) : "memory");
}

__attribute__((naked, noipa))
WidgetHashRecordDispatch* NFS_THISCALL DeleteWidgetHashRecord(WidgetHashRecordDispatch*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(rdata_0089B0F4, 0x18), &memory::runtime::ReleaseUnspecified);
}

// 0x00573980. The constructor of a four-hash record. The strings are the
// game's own -- taken by address rather than spelled out again, so that the
// hashes come from the same bytes the original hashed.
void* NFS_THISCALL Construct_573980(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_0089B0F4, 0x18);
    At<unsigned>(self, 0x8) =
        str::HashUpperUnsigned(reinterpret_cast<const char*>(NFS_AT_INT(initFieldToken)));
    At<unsigned>(self, 0x4) =
        str::HashUpperUnsigned(reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A0BAC, 0x4)));
    At<unsigned>(self, 0xc) =
        str::HashUpperUnsigned(reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089E0B8)));
    At<unsigned>(self, 0x10) =
        str::HashUpperUnsigned(reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089E0C4)));
    return self;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using SetField24_515b90Fn = decltype(::nfs::frontend::SetField24_515b90);

// 0x00573AE0. One field of the record at +0x0C, written through the setter the
// game keeps for it.
void NFS_THISCALL Set_573ae0(void* self, unsigned value) {
    ::nfs::Named<SetField24_515b90Fn>(&::nfs::frontend::SetField24_515b90)(At<void*>(self, 0xc), value);
}

// 0x00573BA0. One announcement for the object at +0x2C.
void NFS_THISCALL Announce_573ba0(void* self) {
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
        static_cast<const char*>(At<void*>(self, 0x2c)), 0x06745352u, 0x0016a259u, 1);
}


// 0x00573E90. Clamp the day at +0x4C to the month at +0x50, print the three
// fields into the three text objects at +0x38, and then move the selection to
// one of the seven records at +0x58.
//
// The month arrives as a jump table over 2..11 whose ten byte entries pick one
// of three arms: February, the four thirty-day months, and everything else.
// The year is read as an unsigned word, so the leap rule below never sees a
// negative -- the original's `and 0x80000003` with its sign fixup is the
// signed remainder MSVC 7.1 emits regardless.
void NFS_THISCALL ClampDate_573e90(void* self, int index) {
    const int month = At<int>(self, 0x50);
    if (month == 2) {
        if (At<int>(self, 0x4c) > 28) {
            const unsigned year = At<unsigned short>(self, 0x54);
            bool leap = false;
            if (year % 4u == 0u) {
                leap = year % 100u != 0u || year % 400u == 0u;
            }
            At<int>(self, 0x4c) = leap ? 29 : 28;
        }
    } else if (month == 4 || month == 6 || month == 9 || month == 11) {
        if (At<int>(self, 0x4c) > 30) {
            At<int>(self, 0x4c) = 30;
        }
    }
    const char* const format = reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089D748, 0x1c));
    ::nfs::frontend::FEString::Format(At<void*>(self, 0x38), format,
                                    At<unsigned>(self, 0x4c));
    ::nfs::frontend::FEString::Format(At<void*>(self, 0x3c), format,
                                    At<unsigned>(self, 0x50));
    ::nfs::frontend::FEString::Format(At<void*>(self, 0x40), format,
                                    At<unsigned short>(self, 0x54));
    if (index >= 0 && index <= 6) {
        frontend::SelectEntryByKey(
            At<void*>(self, static_cast<unsigned>(index) * 4u + 0x58u),
            Key(0x0280164fu), 1);
    }
}

// 0x00573F80. Step the cursor at +0x48 around a ring of three, dropping the
// selection on the record it leaves and taking it on the record it lands on.
// Only +1 and -1 do anything; every other argument falls through.
void NFS_THISCALL Step_573f80(void* self, int direction) {
    if (direction == 1) {
        frontend::SelectEntryByKey(
            At<void*>(self, static_cast<unsigned>(At<int>(self, 0x48)) * 4u +
                                0x2cu),
            Key(0x7ab5521au), 1);
        const int next = At<int>(self, 0x48) + 1;
        At<int>(self, 0x48) = next;
        if (next > 2) {
            At<int>(self, 0x48) = 0;
        }
        frontend::SelectEntryByKey(
            At<void*>(self, static_cast<unsigned>(At<int>(self, 0x48)) * 4u +
                                0x2cu),
            Key(0x249db7b7u), 1);
        return;
    }
    if (direction == -1) {
        frontend::SelectEntryByKey(
            At<void*>(self, static_cast<unsigned>(At<int>(self, 0x48)) * 4u +
                                0x2cu),
            Key(0x7ab5521au), 1);
        const int previous = At<int>(self, 0x48) - 1;
        At<int>(self, 0x48) = previous;
        if (previous < 0) {
            At<int>(self, 0x48) = 2;
        }
        frontend::SelectEntryByKey(
            At<void*>(self, static_cast<unsigned>(At<int>(self, 0x48)) * 4u +
                                0x2cu),
            Key(0x249db7b7u), 1);
    }
}

// 0x005742D0. Place the owner at +0x2C, then drag the child at +0x24 along by
// the same amount. Two flag bits of the owner's +0x6C choose how the first
// coordinate is built: bit 0 takes +0x0C as it stands, bit 1 adds +0x30 whole,
// and neither halves +0x30 first. The second coordinate is built the same way
// as the third case and does not look at the flags at all.
void NFS_THISCALL Place_5742d0(void* self) {
    auto* const obj = static_cast<::nfs::frontend::Class_008A139C*>(self);
    void* const owner = At<void*>(self, 0x2c);
    const unsigned flags = At<unsigned>(owner, 0x6c);
    const float second =
        obj->field_34 * NFS_OBJ(sharedGeneralHalf) + obj->field_10;
    float first;
    if ((flags & 1u) != 0) {
        first = obj->field_c;
    } else if ((flags & 2u) != 0) {
        first = obj->field_30 + obj->field_c;
    } else {
        first = obj->field_30 * NFS_OBJ(sharedGeneralHalf) +
                obj->field_c;
    }
    ::nfs::Named<PairIn>(&::nfs::frontend::PlaceElementCentre_525050)(owner, first, second);
    void* const child = obj->field_24;
    if (child != nullptr) {
        SetOrigin(child, obj->field_c - obj->field_1c,
                  obj->field_10 - obj->field_20);
    }
}

// 0x005743A0. Notify, then move the selection onto the owner and the child.
void NFS_THISCALL Activate_5743a0(void* self, void* record) {
    ::nfs::CodeAt<Notify>(0x00515e90u)(record,
                                   At<void*>(At<void*>(self, 0x2c), 0x10));
    frontend::SelectEntryByKey(At<void*>(self, 0x2c), Key(0x249db7b7u), 1);
    void* const child = At<void*>(self, 0x24);
    if (child != nullptr) {
        frontend::SelectEntryByKey(child, Key(0x249db7b7u), 1);
    }
}

// 0x005743F0. The same without the notify and with the other hash.
void NFS_THISCALL Deactivate_5743f0(void* self) {
    auto* const obj = static_cast<::nfs::frontend::Class_008A139C*>(self);
    frontend::SelectEntryByKey(At<void*>(self, 0x2c), Key(0x7ab5521au), 1);
    void* const child = obj->field_24;
    if (child != nullptr) {
        frontend::SelectEntryByKey(child, Key(0x7ab5521au), 1);
    }
}


void NFS_THISCALL ClearFive_574840(void* self) {
    auto* const obj = static_cast<::nfs::frontend::Class_008A1450*>(self);
    frontend::ClearSubtree(obj->field_2c);
    frontend::ClearSubtree(obj->field_30);
    frontend::ClearSubtree(obj->field_4c);
    frontend::ClearSubtree(obj->field_50);
    void* const child = obj->field_24;
    if (child != nullptr) {
        frontend::ClearSubtree(child);
    }
    frontend::ClearSubtree(obj->field_5c);
}

void NFS_THISCALL MarkFive_574890(void* self) {
    auto* const obj = static_cast<::nfs::frontend::Class_008A1450*>(self);
    frontend::MarkSubtree(obj->field_2c);
    frontend::MarkSubtree(obj->field_30);
    frontend::MarkSubtree(obj->field_4c);
    frontend::MarkSubtree(obj->field_50);
    void* const child = obj->field_24;
    if (child != nullptr) {
        frontend::MarkSubtree(child);
    }
    frontend::MarkSubtree(obj->field_5c);
}

// 0x005748E0 and 0x00574920. The four-way selection at 0x00574550 followed by
// the same hash on the record at +0x5C.
void NFS_THISCALL Activate_5748e0(void* self, void* record) {
    auto* const obj = static_cast<::nfs::frontend::Class_008A1450*>(self);
    ::nfs::CodeAt<Notify>(0x00515e90u)(record,
                                   At<void*>(obj->field_2c, 0x10));
    static_cast<::nfs::frontend::FEToggleWidget*>(self)->SetScript(0x249db7b7u);
    frontend::SelectEntryByKey(obj->field_5c, Key(0x249db7b7u), 1);
}

void NFS_THISCALL Deactivate_574920(void* self) {
    auto* const obj = static_cast<::nfs::frontend::Class_008A1450*>(self);
    static_cast<::nfs::frontend::FEToggleWidget*>(self)->SetScript(0x7ab5521au);
    frontend::SelectEntryByKey(obj->field_5c, Key(0x7ab5521au), 1);
}

// 0x00574C80, 0x00574CD0, 0x00574DE0, 0x00574F30, 0x00574F80, 0x00575090.
// The pair at +0x2C and +0x30 plus the optional child at +0x24, all three under
// one hash. Two of the six also stamp a flag byte at +0x28 before the first
// selection goes out; the pairs 0x00574C80/0x00574F30 and
// 0x00574CD0/0x00574F80 and 0x00574DE0/0x00575090 are byte-identical.
template <unsigned Name>
void NFS_THISCALL SelectPair(void* self) {
    frontend::SelectEntryByKey(At<void*>(self, 0x2c), Key(Name), 1);
    frontend::SelectEntryByKey(At<void*>(self, 0x30), Key(Name), 1);
    void* const child = At<void*>(self, 0x24);
    if (child != nullptr) {
        frontend::SelectEntryByKey(child, Key(Name), 1);
    }
}

template <unsigned Name, unsigned char Flag>
void NFS_THISCALL SelectPairFlagged(void* self) {
    At<unsigned char>(self, 0x28) = Flag;
    frontend::SelectEntryByKey(At<void*>(self, 0x2c), Key(Name), 1);
    frontend::SelectEntryByKey(At<void*>(self, 0x30), Key(Name), 1);
    void* const child = At<void*>(self, 0x24);
    if (child != nullptr) {
        frontend::SelectEntryByKey(child, Key(Name), 1);
    }
}

// 0x00574D80 and 0x00575030, byte-identical: the notify in front of the same
// three selections.
void NFS_THISCALL NotifyThenSelectPair_574d80(void* self, void* record) {
    ::nfs::CodeAt<Notify>(0x00515e90u)(record,
                                   At<void*>(At<void*>(self, 0x2c), 0x10));
    frontend::SelectEntryByKey(At<void*>(self, 0x2c), Key(0x249db7b7u), 1);
    frontend::SelectEntryByKey(At<void*>(self, 0x30), Key(0x249db7b7u), 1);
    void* const child = At<void*>(self, 0x24);
    if (child != nullptr) {
        frontend::SelectEntryByKey(child, Key(0x249db7b7u), 1);
    }
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using StateIsOneOfSixFn = decltype(::nfs::shape21::StateIsOneOfSix);

// 0x00574ED0. Print the three words at +0x4C into the text object at +0x30.
// Which of the two formats is used -- "%02d/%02d/%02d" or "%d/%d/%d" -- is
// decided by the word at 0x008F41C0, and only when that is zero is
// 0x0064A020 asked. Both strings are the game's own, by address.
void NFS_THISCALL FormatDate_574ed0(void* self) {
    auto* const obj = static_cast<::nfs::frontend::OL_CU_EnterBirthday*>(self);
    const char* format;
    if (::nfs::text::GameLanguage::Current() != 0 || ::nfs::Named<StateIsOneOfSixFn>(&::nfs::shape21::StateIsOneOfSix)()) {
        format = reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A0BBC));
    } else {
        format = reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A0BCC));
    }
    ::nfs::frontend::FEString::Format(obj->field_30, format,
                                    obj->field_4c,
                                    obj->field_50,
                                    obj->field_54);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00572fd0, nfs::frontend::Row_572fd0);
NFS_DIAGNOSTIC_CODE(0x00572fd0, nfs::frontend::Row_572fd0);
NFS_BIND_CODE(0x00573060, nfs::frontend::MaskWithStars_573060);
NFS_DIAGNOSTIC_CODE(0x00573060, nfs::frontend::MaskWithStars_573060);
NFS_BIND_CODE(0x005730a0, nfs::frontend::MaskWithStars_5730a0);
NFS_DIAGNOSTIC_CODE(0x005730a0, nfs::frontend::MaskWithStars_5730a0);
NFS_BIND_CODE(0x005730e0, nfs::frontend::Broadcast_5730e0);
NFS_DIAGNOSTIC_CODE(0x005730e0, nfs::frontend::Broadcast_5730e0);
NFS_BIND_CODE(0x00573120, nfs::frontend::SyncWith_573120);
NFS_DIAGNOSTIC_CODE(0x00573120, nfs::frontend::SyncWith_573120);
NFS_BIND_CODE(0x00573170, nfs::frontend::Measure_573170);
NFS_DIAGNOSTIC_CODE(0x00573170, nfs::frontend::Measure_573170);
NFS_BIND_CODE(0x00573980, nfs::frontend::Construct_573980);
NFS_DIAGNOSTIC_CODE(0x00573980, nfs::frontend::Construct_573980);
NFS_BIND_CODE(0x00573ae0, nfs::frontend::Set_573ae0);
NFS_DIAGNOSTIC_CODE(0x00573ae0, nfs::frontend::Set_573ae0);
NFS_BIND_CODE(0x00573ba0, nfs::frontend::Announce_573ba0);
NFS_DIAGNOSTIC_CODE(0x00573ba0, nfs::frontend::Announce_573ba0);
NFS_BIND_CODE(0x00573e90, nfs::frontend::ClampDate_573e90);
NFS_DIAGNOSTIC_CODE(0x00573e90, nfs::frontend::ClampDate_573e90);
NFS_BIND_CODE(0x00573f80, nfs::frontend::Step_573f80);
NFS_DIAGNOSTIC_CODE(0x00573f80, nfs::frontend::Step_573f80);
NFS_BIND_CODE(0x005742d0, nfs::frontend::Place_5742d0);
NFS_DIAGNOSTIC_CODE(0x005742d0, nfs::frontend::Place_5742d0);
NFS_BIND_CODE(0x005743a0, nfs::frontend::Activate_5743a0);
NFS_DIAGNOSTIC_CODE(0x005743a0, nfs::frontend::Activate_5743a0);
NFS_BIND_CODE(0x005743f0, nfs::frontend::Deactivate_5743f0);
NFS_DIAGNOSTIC_CODE(0x005743f0, nfs::frontend::Deactivate_5743f0);
NFS_BIND_CODE(0x00574840, nfs::frontend::ClearFive_574840);
NFS_DIAGNOSTIC_CODE(0x00574840, nfs::frontend::ClearFive_574840);
NFS_BIND_CODE(0x00574890, nfs::frontend::MarkFive_574890);
NFS_DIAGNOSTIC_CODE(0x00574890, nfs::frontend::MarkFive_574890);
NFS_BIND_CODE(0x005748e0, nfs::frontend::Activate_5748e0);
NFS_DIAGNOSTIC_CODE(0x005748e0, nfs::frontend::Activate_5748e0);
NFS_BIND_CODE(0x00574920, nfs::frontend::Deactivate_574920);
NFS_DIAGNOSTIC_CODE(0x00574920, nfs::frontend::Deactivate_574920);
NFS_BIND_CODE(0x00574c80, nfs::frontend::SelectPairFlagged<0x7ab5521au, 1>);
NFS_DIAGNOSTIC_CODE(0x00574c80, nfs::frontend::SelectPairFlagged<0x7ab5521au, 1>);
NFS_BIND_CODE(0x00574cd0, nfs::frontend::SelectPairFlagged<0x36819d93u, 0>);
NFS_DIAGNOSTIC_CODE(0x00574cd0, nfs::frontend::SelectPairFlagged<0x36819d93u, 0>);
NFS_BIND_CODE(0x00574d80, nfs::frontend::NotifyThenSelectPair_574d80);
NFS_DIAGNOSTIC_CODE(0x00574d80, nfs::frontend::NotifyThenSelectPair_574d80);
NFS_BIND_CODE(0x00574de0, nfs::frontend::SelectPair<0x7ab5521au>);
NFS_DIAGNOSTIC_CODE(0x00574de0, nfs::frontend::SelectPair<0x7ab5521au>);
NFS_BIND_CODE(0x00574ed0, nfs::frontend::FormatDate_574ed0);
NFS_DIAGNOSTIC_CODE(0x00574ed0, nfs::frontend::FormatDate_574ed0);
NFS_BIND_CODE(0x00574f30, nfs::frontend::SelectPairFlagged<0x7ab5521au, 1>);
NFS_DIAGNOSTIC_CODE(0x00574f30, nfs::frontend::SelectPairFlagged<0x7ab5521au, 1>);
NFS_BIND_CODE(0x00574f80, nfs::frontend::SelectPairFlagged<0x36819d93u, 0>);
NFS_DIAGNOSTIC_CODE(0x00574f80, nfs::frontend::SelectPairFlagged<0x36819d93u, 0>);
NFS_BIND_CODE(0x00575030, nfs::frontend::NotifyThenSelectPair_574d80);
NFS_DIAGNOSTIC_CODE(0x00575030, nfs::frontend::NotifyThenSelectPair_574d80);
NFS_BIND_CODE(0x00575090, nfs::frontend::SelectPair<0x7ab5521au>);
NFS_DIAGNOSTIC_CODE(0x00575090, nfs::frontend::SelectPair<0x7ab5521au>);
NFS_BIND_CODE(0x005105d0, nfs::frontend::RestoreWidgetHashRecord);
NFS_DIAGNOSTIC_CODE(0x005105d0, nfs::frontend::RestoreWidgetHashRecord);
NFS_BIND_CODE(0x005105e0, nfs::frontend::DeleteWidgetHashRecord);
NFS_DIAGNOSTIC_CODE(0x005105e0, nfs::frontend::DeleteWidgetHashRecord);
