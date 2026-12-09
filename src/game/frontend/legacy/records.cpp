#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/language/language_services.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/frontend/widgets/icon_panel_item.h"
#include "game/frontend/widgets/widget_construction_prefix.h"
#include "game/frontend/widgets/festring.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/uieatraxscreen.h"
#include "game/frontend/types/fe_color_channels.h"
#include "game/frontend/widgets/feobject.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/class_0089c2d4.h"
#include "game/frontend/legacy/class_0089c360.h"
#include "game/frontend/map/map_item.h"
#include "game/frontend/settings/online_profile_settings_row.h"
#include "game/frontend/legacy/class_0089d768.h"
#include "game/frontend/legacy/ol_cu_enterbirthday.h"
#include "game/frontend/map/worldmap.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/location.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void ElementFarCorner_515140(void* element, float* across, float* down);
void NFS_THISCALL DispatchEdgeCode_5a8cb0(void* self);
void NFS_THISCALL Notify_574bf0(void* , void* data, unsigned message);
}  // namespace nfs::frontend
namespace nfs::sweep08 {
}  // namespace nfs::sweep08



// game/frontend/legacy/getsingleton.cpp. GCC carries the namespace in the mangled
// name, so the declaration has to stand where the definition does.
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13


// One run of the front-end code between 0x0051D330 and 0x00522760: screen
// records being built, torn down, told about a message, and told to keep the
// player's name in the global profile. What holds them together is not a
// subsystem but a shape -- every one of them is a straight line of stores
// around one or two calls, with no loop worth the name and no stack frame of
// its own beyond a scratch buffer.
//
// Everything reached from here that we have already replaced is called by
// name: 0x00460CA0, 0x00460DD0, 0x004655F0, 0x00514C70, 0x00514CC0,
// 0x005155E0, 0x00515E20, 0x0056BC10, 0x0056E300, 0x00574340, 0x00574370,
// 0x005881C0, 0x00588100, 0x00586FA0, 0x005890F0, 0x005B2D50, 0x0065F860.
// Going through OriginalAt for any of them would land on our own jump and
// come straight back here, which `make abi` reports.
//
// The allocator is the one exception in the other direction. The originals
// reach it through the five-byte relay at 0x00652AD0, which is ours; calling
// the relay by name would put our jump in front of our own code, so the far
// end at 0x007C66D0 is used one hop early, the way the rest of the tree does.

namespace nfs::str {
char* CopyN(char* dst, const char* src, unsigned count);
int CompareNoCase(const char* left, const char* right);
int FormatIgnoringSize(char* destination, int size, const char* format, ...);
}  // namespace nfs::str

namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory

namespace nfs::file {
}  // namespace nfs::file

namespace nfs::frontend {
void ClearSubtree(void* node);
void MarkSubtree(void* node);
void NFS_THISCALL Construct_5881c0(void* self, void* first, void* second);
void* NFS_THISCALL Construct_588100(void* self, unsigned argument);
unsigned FindOrFallback(unsigned key);
void NFS_THISCALL Push_56e300(void* self, void* value);
void SetPair38_5155e0(void* self, unsigned first, unsigned second);
}  // namespace nfs::frontend

// 0x00574340 and 0x00574370 are the two instantiations of one template that
// shapes19.cpp already replaces. The declaration below is that template's,
// word for word, so a signature drifting apart is a build error and not a
// wrong call.
namespace nfs::shape25 {
template <void (*Walk)(void*)>
void NFS_THISCALL WalkTwoFields(void* self);
}  // namespace nfs::shape25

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

// 0x00652AD0 is a bare jump onto this; see the note at the top of the file.
void* Allocate(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}

// 0x00598C00. Ten arguments on the stack, none of them given back.
using AnnounceFn = void(void* owner, const char* screen, unsigned one,
                        unsigned kind, unsigned first, unsigned second,
                        unsigned third, unsigned fourth, unsigned flag,
                        unsigned last);

// 0x00589600 and 0x005896F0, two spellings of the same constructor: the
// number goes to +0x184, the text is copied into +0x4C and the byte is the
// flag the smaller one takes on its own.
using InitNamedFn = void* NFS_THISCALL(void* self, unsigned id,
                                       const char* name, unsigned extra,
                                       unsigned flag);
using InitFlagFn = void* NFS_THISCALL(void* self, unsigned char flag);

// 0x00574BF0, the next handler in the chain: sender and message code, and it
// takes them off the stack itself.
using ForwardFn = void NFS_THISCALL(void* self, void* sender, unsigned code);

}  // namespace

// -------------------------------------------------------- message posts ----

// Four entries of vtable_0089B890, one shape. The message is looked at and
// anything but 0x0C407210 is dropped; the one that is taken opens
// 'InGameDialog.fng' through 0x00598C00 with ten arguments, three of which
// are what tells the four of them apart, and leaves a fourth number in the
// word at 0x0091CA2C on the way in. The store stands before the call in the
// original too -- the callee reads that word.
//
// Five arguments come off the stack and only the first two are read; the
// operand of `ret` is what says how many there are.
template <unsigned Fifth, unsigned Last, unsigned Marker>
void NFS_THISCALL RequestInGameDialog(void* /*self*/, void* owner,
                                      unsigned code, unsigned /*third*/,
                                      unsigned /*fourth*/,
                                      unsigned /*fifth*/) {
    if (code != 0x0c407210u) {
        return;
    }
    NFS_OBJ(bss_0091CA2C) = Marker;
    ::nfs::CodeAt<AnnounceFn>(0x00598c00u)(
        owner, reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089736C)), 1u, 0x417b2601u,
        0x1a294dadu, Fifth, 0xb4623f67u, 0xb4623f67u, 1u, Last);
}

// 0x005204D0, vtable_0089C4C4[1]. Until the byte at +0x18C is set the record
// has nothing of its own to say and the message goes straight on to the next
// handler; the original reaches it by a tail jump, which is the same call and
// the same `ret 0x8` written shorter. Afterwards it is the one message again,
// this time out through the global at 0x0091CADC.
void NFS_THISCALL HandleOrForward_5204d0(void* self, void* sender,
                                         unsigned code) {
    if (At<unsigned char>(self, 0x18c) == 0u) {
        ::nfs::Named<ForwardFn>(&::nfs::frontend::Notify_574bf0)(self, sender, code);
        return;
    }
    if (code != 0x0c407210u) {
        return;
    }
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0x406415e3u,
        static_cast<const char*>(static_cast<const void*>(sender)), -1, 0xff);
}


// 0x00522210. Two bytes raised on the record that came second, then, if the
// first one carries anything at +0xC, a hashed name and three words written
// into it and a third byte raised. The queue behind 0x0091CF90 is pushed
// either way.
void MarkThenPush_522210(void* source, void* record) {
    At<unsigned char>(record, 0x1ac) = 1u;
    At<unsigned char>(record, 0x195) = 1u;
    if (At<void*>(source, 0xc) != nullptr) {
        const unsigned name = ::nfs::frontend::FindOrFallback(
            0xef94affdu);
        At<unsigned>(record, 0x1b4) = 0x417b2601u;
        At<unsigned>(record, 0x1b8) = 0xffffffffu;
        At<unsigned>(record, 0x1bc) = 0xffffffffu;
        At<unsigned>(record, 0x1c0) = name;
        At<unsigned char>(record, 0x1b0) = 1u;
    }
    ::nfs::frontend::Push_56e300(
        static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134,
        reinterpret_cast<void*>(2));
}

// --------------------------------------------------------- constructors ----

namespace {
struct ScrollerDatumNode {
    unsigned table;
};

enum class ScrollerDatumKind { FormattedText, Value };

// The two layouts share the same dispatch prefix and use different tables.
template <ScrollerDatumKind Kind>
__attribute__((naked, noipa))
void NFS_THISCALL RestoreScrollerDatumDispatch(ScrollerDatumNode*) {
    if constexpr (Kind == ScrollerDatumKind::FormattedText) {
        asm volatile("movl $%c[table],(%%ecx)\n\tret"
                     : : [table] "i"(NFS_AT(rdata_0089C294, 0x10)) : "memory");
    } else {
        asm volatile("movl $%c[table],(%%ecx)\n\tret"
                     : : [table] "i"(NFS_AT(rdata_0089C2BC)) : "memory");
    }
}
}  // namespace

// 0x0051DC90. The text goes through the formatter into the 0x80 bytes at
// +0x0C. The bound is what the instruction stream carries and is never read
// by the formatter; it is passed because dropping it would change how much
// the caller leaves on the stack.
void* NFS_THISCALL ConstructFormatted_51dc90(void* self, const char* format,
                                             unsigned extra) {
    At<unsigned>(self, 0x00) = NFS_AT(rdata_0089C294, 0x10);
    ::nfs::str::FormatIgnoringSize(
        reinterpret_cast<char*>(static_cast<unsigned char*>(self) + 0xc), 0x80,
        format);
    At<unsigned>(self, 0x8c) = extra;
    return self;
}

// 0x0051E290, 0x0051E400, 0x0051E600: the same base constructor at
// 0x00588100 with one of the arguments handed on, and then a row of words
// straight from the stack. They differ in which argument goes to the base and
// in how many words follow, so they are written out rather than folded.

void* NFS_THISCALL Construct_51e290(void* self, unsigned first, unsigned second,
                                    unsigned third, unsigned fourth) {
    ::nfs::frontend::Construct_588100(self, first);
    At<unsigned>(self, 0x1c) = fourth;
    At<unsigned>(self, 0x00) = NFS_AT(rdata_0089C2BC, 0xc);
    At<unsigned>(self, 0x14) = second;
    At<unsigned>(self, 0x18) = third;
    return self;
}

// The fifth argument is the one the base takes, and it is kept at +0x24 as
// well.
void* NFS_THISCALL Construct_51e400(void* self, unsigned first, unsigned second,
                                    unsigned third, unsigned fourth,
                                    unsigned fifth, unsigned sixth,
                                    unsigned seventh) {
    ::nfs::frontend::Construct_588100(self, fifth);
    At<unsigned>(self, 0x14) = first;
    At<unsigned>(self, 0x18) = second;
    At<unsigned>(self, 0x1c) = third;
    At<unsigned>(self, 0x24) = fifth;
    At<unsigned>(self, 0x20) = fourth;
    At<unsigned>(self, 0x00) = NFS_AT(rdata_0089C2D4, 0x8);
    At<unsigned>(self, 0x28) = sixth;
    At<unsigned>(self, 0x2c) = seventh;
    return self;
}

void* NFS_THISCALL Construct_51e600(void* self, unsigned first, unsigned second,
                                    unsigned third) {
    ::nfs::frontend::Construct_588100(self, first);
    At<unsigned>(self, 0x14) = first;
    At<unsigned>(self, 0x18) = second;
    At<unsigned>(self, 0x00) = NFS_AT(rdata_0089C2D4, 0x18);
    At<unsigned>(self, 0x1c) = third;
    return self;
}

// 0x0051EBC0 and 0x0051EC30, one shape over two tables. The original writes
// the table pointer in a different place in the row for each of the two --
// last but two in the first, last but three in the second -- and nothing
// between the stores can tell the difference.
template <auto Vtable>
void* NFS_THISCALL ConstructFour(void* self, unsigned first, unsigned second,
                                 unsigned third, unsigned fourth) {
    ::nfs::frontend::Construct_588100(self, first);
    At<unsigned>(self, 0x14) = first;
    At<unsigned>(self, 0x18) = second;
    At<unsigned>(self, 0x00) = Vtable.Address();
    At<unsigned>(self, 0x1c) = third;
    At<unsigned>(self, 0x20) = fourth;
    return self;
}

// 0x0051E370, 0x0051EB40, 0x0051FCB0, 0x0051F2A0: the other base constructor,
// the one at 0x005881C0. Three of them hand it two noughts and keep every
// argument for themselves; the fourth hands it the first two.

void* NFS_THISCALL Construct_51e370(void* self, unsigned first, unsigned second,
                                    unsigned third, unsigned fourth,
                                    unsigned fifth, unsigned sixth,
                                    unsigned seventh) {
    auto* const object = static_cast<::nfs::frontend::Class_0089C2D4*>(self);
    ::nfs::frontend::Construct_5881c0(self, nullptr, nullptr);
    object->field_18 = first;
    object->field_24 = fourth;
    object->field_1c = second;
    object->field_20 = third;
    object->field_30 = seventh;
    object->field_0 = NFS_AT(rdata_0089C2D4);
    object->field_28 = fifth;
    object->field_2c = sixth;
    return self;
}

void* NFS_THISCALL Construct_51eb40(void* self, unsigned first, unsigned second,
                                    unsigned third, unsigned fourth) {
    ::nfs::frontend::Construct_5881c0(self, nullptr, nullptr);
    At<unsigned>(self, 0x18) = first;
    At<unsigned>(self, 0x24) = fourth;
    At<unsigned>(self, 0x00) = NFS_AT(rdata_0089C308);
    At<unsigned>(self, 0x1c) = second;
    At<unsigned>(self, 0x20) = third;
    return self;
}

void* NFS_THISCALL Construct_51fcb0(void* self, unsigned first) {
    ::nfs::frontend::Construct_5881c0(self, nullptr, nullptr);
    At<unsigned>(self, 0x18) = first;
    At<unsigned>(self, 0x00) = NFS_AT(rdata_0089C40C);
    return self;
}

void* NFS_THISCALL Construct_51f2a0(void* self, void* first, void* second,
                                    unsigned third) {
    ::nfs::frontend::Construct_5881c0(self, first, second);
    At<unsigned>(self, 0x18) = 0u;
    At<unsigned>(self, 0x00) = NFS_AT(rdata_0089C3A4, 0xc);
    At<unsigned>(self, 0x1c) = third;
    return self;
}

// 0x0051F080. The smaller of the two base constructors, the one that takes
// only the flag byte, and it is given a literal one here.
void* NFS_THISCALL Construct_51f080(void* self, unsigned first, unsigned second,
                                    unsigned third) {
    auto* const object = static_cast<::nfs::frontend::Class_0089C360*>(self);
    static_cast<::nfs::frontend::WidgetConstructionPrefix*>(self)->Initialize(1u);
    object->field_38 = second;
    At<unsigned>(self, 0x40) = 0u;
    object->field_49 = 0u;
    At<unsigned>(self, 0x00) = NFS_AT(rdata_0089C334, 0x2c);
    object->field_3c = first;
    object->field_48 = static_cast<unsigned char>(third);
    return self;
}

// 0x00520310 and 0x005215D0. The named constructor at 0x00589600, once with
// the caller's own text and once with a literal empty one; the first keeps
// the text pointer at +0x18C as well.
void* NFS_THISCALL Construct_520310(void* self, const char* name,
                                    unsigned extra, unsigned flag) {
    auto* const object = static_cast<::nfs::frontend::OnlineProfileOwnedTextRow*>(self);
    ::nfs::CodeAt<InitNamedFn>(0x00589600u)(self, 0x32u, name, extra, flag);
    object->text = name;
    At<unsigned>(self, 0x00) = NFS_AT(rdata_0089C480);
    return self;
}

void* NFS_THISCALL Construct_5215d0(void* self, unsigned flag) {
    ::nfs::CodeAt<InitNamedFn>(0x00589600u)(
        self, 2u, reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089C858, 0x78)), 0u, flag);
    At<unsigned>(self, 0x00) = NFS_AT(rdata_0089C858, 0x40);
    return self;
}

// 0x00522540. The same constructor again, this time picking four of the eight
// arguments out of order: the eighth becomes the number, the fifth the text.
void* NFS_THISCALL Construct_522540(void* self, unsigned /*first*/,
                                    unsigned /*second*/, unsigned /*third*/,
                                    unsigned /*fourth*/, const char* fifth,
                                    unsigned sixth, unsigned seventh,
                                    unsigned eighth) {
    ::nfs::CodeAt<InitNamedFn>(0x00589600u)(self, eighth, fifth, sixth, seventh);
    At<unsigned>(self, 0x00) = NFS_AT(rdata_0089CA38);
    return self;
}

// 0x005214C0. The base constructor is the two-instruction one at 0x005896F0.
// The three words that follow come from the record behind 0x0091CA68 unless
// the first of them is nought, and then they are the defaults written here.
void* NFS_THISCALL Construct_5214c0(void* self, unsigned flag) {
    auto* const ol_cu_enterbirthday = static_cast<::nfs::frontend::OL_CU_EnterBirthday*>(self);
    ::nfs::CodeAt<InitFlagFn>(0x005896f0u)(self,
                                       static_cast<unsigned char>(flag));
    At<unsigned>(self, 0x00) = NFS_AT(rdata_0089C858);

    void* const profile = NFS_OBJ(bss_0091CA68);
    const unsigned first = At<unsigned>(profile, 0x140);
    if (first == 0u) {
        ol_cu_enterbirthday->field_4c = 1u;
        ol_cu_enterbirthday->field_50 = 1u;
        ol_cu_enterbirthday->field_54 = 0x7bcu;
        return self;
    }
    ol_cu_enterbirthday->field_50 = At<unsigned>(profile, 0x144);
    ol_cu_enterbirthday->field_4c = first;
    ol_cu_enterbirthday->field_54 = At<unsigned>(profile, 0x148);
    return self;
}

// ------------------------------------------------------------- teardown ----

// 0x005200F0. The block at +0x00 goes back to the general heap and the slot
// is cleared. Nothing here belongs to the pool or to the current allocator.
void NFS_THISCALL FreeBlock_5200f0(void* self) {
    void* const block = At<void*>(self, 0);
    if (block != nullptr) {
        ::nfs::memory::HeapFree(block);
        At<void*>(self, 0) = nullptr;
    }
}

// 0x0051F010, 0x0051F1F0, 0x0051F9D0, 0x0051F9F0: the two tree walks over the
// fields of a record. The pair at 0x00574340 and 0x00574370 is one template
// of ours already, over the same two walks, so it is reached by name.

void NFS_THISCALL ClearOne_51f010(void* self) {
    auto* const object = static_cast<::nfs::frontend::MapItem*>(self);
    ::nfs::frontend::ClearSubtree(object->field_c);
}

void NFS_THISCALL ClearTwo_51f1f0(void* self) {
    ::nfs::frontend::ClearSubtree(At<void*>(self, 0x38));
    ::nfs::frontend::ClearSubtree(At<void*>(self, 0x3c));
}

template <void (*Walk)(void*)>
void NFS_THISCALL WalkThreeFields(void* self) {
    auto* const object = static_cast<::nfs::frontend::Class_0089C360*>(self);
    ::nfs::shape25::WalkTwoFields<Walk>(self);
    Walk(object->field_40);
}

// ------------------------------------------------------------ two pairs ----

// 0x0051F030 and 0x0051EFE0. The pair of words at +0x18 and +0x1C is handed
// to the record at +0x0C, once as it stands and once with both halves scaled
// by the argument. The second one goes through the x87 and the two products
// are rounded to single before they are passed, because the original stores
// them into four-byte slots on the stack.
void NFS_THISCALL PassPair_51f030(void* self) {
    auto* const object = static_cast<::nfs::frontend::MapItem*>(self);
    ::nfs::frontend::SetPair38_5155e0(object->field_c,
                                      At<unsigned>(self, 0x18),
                                      At<unsigned>(self, 0x1c));
}

void NFS_THISCALL ScalePair_51efe0(void* self, float scale) {
    auto* const object = static_cast<::nfs::frontend::MapItem*>(self);
    const float second = scale * At<float>(self, 0x1c);
    const float first = scale * At<float>(self, 0x18);
    ::nfs::frontend::SetPair38_5155e0(object->field_c,
                                      __builtin_bit_cast(unsigned, first),
                                      __builtin_bit_cast(unsigned, second));
}

// --------------------------------------------------------------- colour ----

// 0x0051F6C0, vtable_0089D768[3]. A step counter at +0x38 picks one of three
// colours -- red at two and below, dark red at five and six, grey everywhere
// else -- the colour is split into its four bytes on the stack and given to
// the sink at +0x0C, and the counter walks on and wraps past eight back to
// one. The byte at +0x34 stops the whole thing.
void NFS_THISCALL CycleColour_51f6c0(void* self) {
    auto* const object = static_cast<::nfs::frontend::Class_0089D768*>(self);
    if (object->field_34 != 0u) {
        return;
    }
    const int step = object->field_38;
    unsigned colour = 0xffccccccu;
    if (step <= 2) {
        colour = 0xff0000ffu;
    } else if (step > 4 && step <= 6) {
        colour = 0xffa00000u;
    }

    void* const sink = object->field_c;
    if (sink != nullptr) {
        unsigned split[4];
        reinterpret_cast<FEColorChannels*>(split)->AssignPacked(colour);
        static_cast<FEObject*>(sink)->SetColor(
            reinterpret_cast<const int*>(split), 0);
    }

    const int next = object->field_38 + 1;
    object->field_38 = next;
    if (next > 8) {
        object->field_38 = 1;
    }
}

// 0x0051F940. The same sink and the same split, with the colour and the name
// coming in as arguments unless the counter at +0x38 stands at one, four or
// thirty-two, and then both are the literals below. The record keeps the name
// it was last given and raises two bits when it changes.
void NFS_THISCALL Recolour_51f940(void* self, void* sink, unsigned name,
                                  unsigned colour) {
    At<void*>(self, 0x40) = sink;

    const int step = At<int>(self, 0x38);
    if (step == 1) {
        colour = 0xffabda4du;
        name = 0xada85247u;
    } else if (step == 4) {
        colour = 0xffffffffu;
        name = 0xdac364e9u;
    } else if (step == 0x20) {
        colour = 0xffffed00u;
        name = 0x123f07e2u;
    }

    if (sink != nullptr) {
        unsigned split[4];
        reinterpret_cast<FEColorChannels*>(split)->AssignPacked(colour);
        static_cast<FEObject*>(sink)->SetColor(
            reinterpret_cast<const int*>(split), 0);
    }

    void* const record = At<void*>(self, 0x40);
    if (record != nullptr && At<unsigned>(record, 0x24) != name) {
        const unsigned bits = At<unsigned>(record, 0x1c) | 0x02400000u;
        At<unsigned>(record, 0x24) = name;
        At<unsigned>(record, 0x1c) = bits;
    }
}

// ------------------------------------------------------------- geometry ----

// 0x0051FAC0. A point is pushed back inside the box the record describes.
// 0x00515140 answers with the far corner in two floats of ours; the near
// corner is the pair at +0x144 and +0x148. Each of the four edges is tried in
// turn and the first one that the point is outside of moves it and ends the
// function; a point inside every edge is left alone and answered no.
//
// The margins are read out of the image: 8.0 on both ends of the first axis,
// 26.0 on the near end of the second and 32.0 on its far end. They are not
// the same number twice by accident -- the original reads 0x00899E70 for both
// ends of the first axis and two different words for the second.
//
// The two floats 0x00515140 fills are deliberately left uninitialised: the
// original hands it two words of its own frame and whatever they held before.
bool NFS_THISCALL ClampToBox_51fac0(void* self, float* first, float* second) {
    auto* const worldmap = static_cast<::nfs::frontend::WorldMap*>(self);
    float farFirst;
    float farSecond;
    ::nfs::Named<void(void*, float*, float*)>(&::nfs::frontend::ElementFarCorner_515140)(
        worldmap->field_140, &farFirst, &farSecond);

    const float nearMargin = Global<const float>(NFS_AT(rdata_00899E70));
    const float secondNear = Global<const float>(NFS_AT(rdata_00899E68));
    const float secondFar = Global<const float>(NFS_AT(rdata_0089C408));

    if (worldmap->field_144 + nearMargin > *first) {
        *first = worldmap->field_144 + nearMargin;
        return true;
    }
    if (farFirst - nearMargin < *first) {
        *first = farFirst - nearMargin;
        return true;
    }
    if (worldmap->field_148 + secondNear > *second) {
        *second = worldmap->field_148 + secondNear;
        return true;
    }
    if (farSecond - secondFar < *second) {
        *second = farSecond - secondFar;
        return true;
    }
    return false;
}

// ----------------------------------------------------- lists and lookups ----

// 0x0051DDF0 and 0x005202A0 build a node and link it onto the tail of a
// circular list whose sentinel is a pair of words inside the record. Both are
// written with the links carried as an integer rather than a pointer.
//
// The reason is the allocator saying no. The original runs the same four
// stores on both paths -- the `je` lands on them, not past them -- so with no
// block the links word is nought and the last two stores land on the absolute
// addresses 0x00000000 and 0x00000004. Written with a pointer that is a
// compiler's null, that path is a dereference the compiler may replace with a
// trap or reason backwards from; written with an integer it stays the store
// to a fixed address that the original makes. Neither is reachable while the
// heap answers.

// 0x0051DDF0. Sixteen bytes, one word of them the caller's, and the links
// start four bytes into the block.
void* NFS_THISCALL AppendNode_51ddf0(void* self, void* value) {
    void* const block = Allocate(0x10);
    unsigned links = 0u;
    if (block != nullptr) {
        At<void*>(block, 0xc) = value;
        At<unsigned>(block, 0x00) = NFS_AT(rdata_0089C2BC);
        links = reinterpret_cast<unsigned>(block) + 4u;
    }

    unsigned* const tail = At<unsigned*>(self, 0x10);
    const unsigned head = reinterpret_cast<unsigned>(self) + 0xcu;
    *tail = links;
    At<unsigned>(self, 0x10) = links;
    *reinterpret_cast<unsigned*>(links + 4u) = reinterpret_cast<unsigned>(tail);
    *reinterpret_cast<unsigned*>(links) = head;
    return reinterpret_cast<void*>(links);
}

// 0x00520260. The list at +0x150 walked to the first node whose text at +0x08
// matches, case ignored. The sentinel is the pair of words itself, so the walk
// ends where it started.
void* NFS_THISCALL FindByName_520260(void* self, const char* name) {
    unsigned char* const head = static_cast<unsigned char*>(self) + 0x150;
    unsigned char* node = At<unsigned char*>(self, 0x150);
    while (node != head) {
        if (::nfs::str::CompareNoCase(At<const char*>(node, 8), name) == 0) {
            return node;
        }
        node = At<unsigned char*>(node, 0);
    }
    return nullptr;
}

// 0x005202A0. The same list: a name already on it is answered with its node
// and nothing is built. Twenty bytes otherwise, and here the links are the
// block itself rather than four bytes into it.
void* NFS_THISCALL FindOrAppend_5202a0(void* self, const char* name,
                                       void* second, void* third) {
    void* const found = FindByName_520260(self, name);
    if (found != nullptr) {
        return found;
    }

    void* const block = Allocate(0x14);
    unsigned links = 0u;
    if (block != nullptr) {
        At<const char*>(block, 0x8) = name;
        At<void*>(block, 0xc) = second;
        At<void*>(block, 0x10) = third;
        links = reinterpret_cast<unsigned>(block);
    }

    unsigned* const tail = At<unsigned*>(self, 0x154);
    const unsigned head = reinterpret_cast<unsigned>(self) + 0x150u;
    *tail = links;
    At<unsigned>(self, 0x154) = links;
    *reinterpret_cast<unsigned*>(links + 4u) = reinterpret_cast<unsigned>(tail);
    *reinterpret_cast<unsigned*>(links) = head;
    return reinterpret_cast<void*>(links);
}


// ------------------------------------------------------------ text files ----

// 0x00520510. Two records printed through 0x00515D70, the first under a
// format of thirty-two spaces and the second under the text the record keeps
// at +0x4C. Neither answer is read.
void NFS_THISCALL PrintPair_520510(void* self) {
    ::nfs::frontend::FEString::Format(
        At<void*>(self, 0x2c), reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089C4FC)));
    ::nfs::frontend::FEString::Format(
        At<void*>(self, 0x30),
        reinterpret_cast<const char*>(static_cast<unsigned char*>(self) + 0x4c));
}

// -------------------------------------------------------------- profile ----

// 0x00520A10, 0x00521070, 0x00521380 and 0x00521170, 0x00521270. Five entries
// over two vtables, one shape: on the one message the text at +0x4C is copied
// into the profile behind 0x0091CA68 at a fixed offset, and the message goes
// on to the next handler either way. The three that copy sixty-four bytes do
// it after forwarding, the two that copy thirty-two do it before; the order
// is kept because the handler in between is the game's and may read what was
// written.
template <unsigned Offset, unsigned Count>
void NFS_THISCALL ForwardThenSaveName(void* self, void* sender, unsigned code) {
    ::nfs::Named<ForwardFn>(&::nfs::frontend::Notify_574bf0)(self, sender, code);
    if (code != 0xda5b8712u) {
        return;
    }
    ::nfs::str::CopyN(
        reinterpret_cast<char*>(
            static_cast<unsigned char*>(NFS_OBJ(bss_0091CA68)) + Offset),
        reinterpret_cast<const char*>(static_cast<unsigned char*>(self) + 0x4c),
        Count);
}

template <unsigned Offset, unsigned Count>
void NFS_THISCALL SaveNameThenForward(void* self, void* sender, unsigned code) {
    if (code == 0xda5b8712u) {
        ::nfs::str::CopyN(
            reinterpret_cast<char*>(
                static_cast<unsigned char*>(NFS_OBJ(bss_0091CA68)) + Offset),
            reinterpret_cast<const char*>(static_cast<unsigned char*>(self) +
                                          0x4c),
            Count);
    }
    ::nfs::Named<ForwardFn>(&::nfs::frontend::Notify_574bf0)(self, sender, code);
}

// 0x00521BE0. The word at +0x13C of the record behind 0x0091CF90 is raised,
// the singleton at 0x0079BAC0 is asked for and told to start; a negative
// answer raises one byte and stops there, anything else raises two more and
// pushes a three onto the queue. The original reaches that push by a tail
// jump after writing the three over its own argument slot, which is the same
// call written shorter -- the callee takes the four bytes off either way.
void NFS_THISCALL Start_521be0(void* self, void* context) {
    At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x13c) = 1u;

    void* const holder = nfs::sweep13::GetSingleton_79bac0();
    const int answer =
        ::nfs::CodeAt<int NFS_THISCALL(void*, void*, const char*, void*, void*)>(0x0079ee50u)(holder, static_cast<unsigned char*>(context) + 0x28,
                        reinterpret_cast<const char*>(NFS_AT_INT(sharedZeroSentinel)),
                        CodeAddress<void*>(0x00519bd0), self);
    if (answer < 0) {
        At<unsigned char>(self, 0x2c) = 1u;
        return;
    }
    At<unsigned char>(self, 0x2d) = 1u;
    At<unsigned char>(self, 0x35) = 1u;
    ::nfs::frontend::Push_56e300(
        static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134,
        reinterpret_cast<void*>(3));
}

// 0x0051DFB0. One of two sibling panels inside the record at +0x2C is asked
// to redraw, picked by the message. The panel is worth redrawing only when
// the pointer it currently shows is not the one the field would give: the
// field holds an address four bytes past the object, and an empty field means
// nothing rather than minus four.
void NFS_THISCALL UIEATraxScreen_ScrollTracks(void* self, unsigned code) {
    static_cast<::nfs::frontend::UIEATraxScreen*>(self)->ScrollTracks(code);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0051d7c0,
            nfs::frontend::RequestInGameDialog<0xe1a57d51u, 0x4d3399a8u,
                                               0xfbdf2ee3u>);
NFS_DIAGNOSTIC_CODE(0x0051d7c0,
            nfs::frontend::RequestInGameDialog<0xe1a57d51u, 0x4d3399a8u,
                                               0xfbdf2ee3u>);
NFS_BIND_CODE(0x0051d8b0,
            nfs::frontend::RequestInGameDialog<0xc9bfd1c3u, 0xa2e9b449u,
                                               0xe5c9c609u>);
NFS_DIAGNOSTIC_CODE(0x0051d8b0,
            nfs::frontend::RequestInGameDialog<0xc9bfd1c3u, 0xa2e9b449u,
                                               0xe5c9c609u>);
NFS_BIND_CODE(0x0051d930,
            nfs::frontend::RequestInGameDialog<0x30f32a49u, 0x1db1cde5u,
                                               0xe5c9c609u>);
NFS_DIAGNOSTIC_CODE(0x0051d930,
            nfs::frontend::RequestInGameDialog<0x30f32a49u, 0x1db1cde5u,
                                               0xe5c9c609u>);
NFS_BIND_CODE(0x0051d9b0,
            nfs::frontend::RequestInGameDialog<0x451e768eu, 0x9887eb98u,
                                               0xcdd2635au>);
NFS_DIAGNOSTIC_CODE(0x0051d9b0,
            nfs::frontend::RequestInGameDialog<0x451e768eu, 0x9887eb98u,
                                               0xcdd2635au>);
NFS_BIND_CODE(0x0051dc90, nfs::frontend::ConstructFormatted_51dc90);
NFS_DIAGNOSTIC_CODE(0x0051dc90, nfs::frontend::ConstructFormatted_51dc90);
NFS_BIND_CODE(0x0051ddf0, nfs::frontend::AppendNode_51ddf0);
NFS_DIAGNOSTIC_CODE(0x0051ddf0, nfs::frontend::AppendNode_51ddf0);
NFS_BIND_CODE(0x0051dfb0, nfs::frontend::UIEATraxScreen_ScrollTracks);
NFS_DIAGNOSTIC_CODE(0x0051dfb0, nfs::frontend::UIEATraxScreen_ScrollTracks);
NFS_BIND_CODE(0x0051e290, nfs::frontend::Construct_51e290);
NFS_DIAGNOSTIC_CODE(0x0051e290, nfs::frontend::Construct_51e290);
NFS_BIND_CODE(0x0051e370, nfs::frontend::Construct_51e370);
NFS_DIAGNOSTIC_CODE(0x0051e370, nfs::frontend::Construct_51e370);
NFS_BIND_CODE(0x0051e400, nfs::frontend::Construct_51e400);
NFS_DIAGNOSTIC_CODE(0x0051e400, nfs::frontend::Construct_51e400);
NFS_BIND_CODE(0x0051e600, nfs::frontend::Construct_51e600);
NFS_DIAGNOSTIC_CODE(0x0051e600, nfs::frontend::Construct_51e600);
NFS_BIND_CODE(0x0051eb40, nfs::frontend::Construct_51eb40);
NFS_DIAGNOSTIC_CODE(0x0051eb40, nfs::frontend::Construct_51eb40);
NFS_BIND_CODE(0x0051ebc0, nfs::frontend::ConstructFour<NFS_COPY_LOCATION(rdata_0089C308, 0x8)>);
NFS_DIAGNOSTIC_CODE(0x0051ebc0, nfs::frontend::ConstructFour<NFS_COPY_LOCATION(rdata_0089C308, 0x8)>);
NFS_BIND_CODE(0x0051ec30, nfs::frontend::ConstructFour<NFS_COPY_LOCATION(rdata_0089C308, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x0051ec30, nfs::frontend::ConstructFour<NFS_COPY_LOCATION(rdata_0089C308, 0x10)>);
NFS_BIND_CODE(0x0051efe0, nfs::frontend::ScalePair_51efe0);
NFS_DIAGNOSTIC_CODE(0x0051efe0, nfs::frontend::ScalePair_51efe0);
NFS_BIND_CODE(0x0051f010, nfs::frontend::ClearOne_51f010);
NFS_DIAGNOSTIC_CODE(0x0051f010, nfs::frontend::ClearOne_51f010);
NFS_BIND_CODE(0x0051f030, nfs::frontend::PassPair_51f030);
NFS_DIAGNOSTIC_CODE(0x0051f030, nfs::frontend::PassPair_51f030);
NFS_BIND_CODE(0x0051f080, nfs::frontend::Construct_51f080);
NFS_DIAGNOSTIC_CODE(0x0051f080, nfs::frontend::Construct_51f080);
NFS_BIND_CODE(0x0051f1f0, nfs::frontend::ClearTwo_51f1f0);
NFS_DIAGNOSTIC_CODE(0x0051f1f0, nfs::frontend::ClearTwo_51f1f0);
NFS_BIND_CODE(0x0051f2a0, nfs::frontend::Construct_51f2a0);
NFS_DIAGNOSTIC_CODE(0x0051f2a0, nfs::frontend::Construct_51f2a0);
NFS_BIND_CODE(0x0051f6c0, nfs::frontend::CycleColour_51f6c0);
NFS_DIAGNOSTIC_CODE(0x0051f6c0, nfs::frontend::CycleColour_51f6c0);
NFS_BIND_CODE(0x0051f940, nfs::frontend::Recolour_51f940);
NFS_DIAGNOSTIC_CODE(0x0051f940, nfs::frontend::Recolour_51f940);
NFS_BIND_CODE(0x0051f9d0,
            nfs::frontend::WalkThreeFields<&::nfs::frontend::ClearSubtree>);
NFS_DIAGNOSTIC_CODE(0x0051f9d0,
            nfs::frontend::WalkThreeFields<&::nfs::frontend::ClearSubtree>);
NFS_BIND_CODE(0x0051f9f0,
            nfs::frontend::WalkThreeFields<&::nfs::frontend::MarkSubtree>);
NFS_DIAGNOSTIC_CODE(0x0051f9f0,
            nfs::frontend::WalkThreeFields<&::nfs::frontend::MarkSubtree>);
NFS_BIND_CODE(0x0051fac0, nfs::frontend::ClampToBox_51fac0);
NFS_DIAGNOSTIC_CODE(0x0051fac0, nfs::frontend::ClampToBox_51fac0);
NFS_BIND_CODE(0x0051fcb0, nfs::frontend::Construct_51fcb0);
NFS_DIAGNOSTIC_CODE(0x0051fcb0, nfs::frontend::Construct_51fcb0);
NFS_BIND_CODE(0x005200f0, nfs::frontend::FreeBlock_5200f0);
NFS_DIAGNOSTIC_CODE(0x005200f0, nfs::frontend::FreeBlock_5200f0);
NFS_BIND_CODE(0x00520260, nfs::frontend::FindByName_520260);
NFS_DIAGNOSTIC_CODE(0x00520260, nfs::frontend::FindByName_520260);
NFS_BIND_CODE(0x005202a0, nfs::frontend::FindOrAppend_5202a0);
NFS_DIAGNOSTIC_CODE(0x005202a0, nfs::frontend::FindOrAppend_5202a0);
NFS_BIND_CODE(0x00520310, nfs::frontend::Construct_520310);
NFS_DIAGNOSTIC_CODE(0x00520310, nfs::frontend::Construct_520310);
NFS_BIND_CODE(0x005204d0, nfs::frontend::HandleOrForward_5204d0);
NFS_DIAGNOSTIC_CODE(0x005204d0, nfs::frontend::HandleOrForward_5204d0);
NFS_BIND_CODE(0x00520510, nfs::frontend::PrintPair_520510);
NFS_DIAGNOSTIC_CODE(0x00520510, nfs::frontend::PrintPair_520510);
NFS_BIND_CODE(0x00520a10, nfs::frontend::ForwardThenSaveName<0xfcu, 0x40u>);
NFS_DIAGNOSTIC_CODE(0x00520a10, nfs::frontend::ForwardThenSaveName<0xfcu, 0x40u>);
NFS_BIND_CODE(0x00521070, nfs::frontend::ForwardThenSaveName<0x3cu, 0x40u>);
NFS_DIAGNOSTIC_CODE(0x00521070, nfs::frontend::ForwardThenSaveName<0x3cu, 0x40u>);
NFS_BIND_CODE(0x00521170, nfs::frontend::SaveNameThenForward<0x7cu, 0x20u>);
NFS_DIAGNOSTIC_CODE(0x00521170, nfs::frontend::SaveNameThenForward<0x7cu, 0x20u>);
NFS_BIND_CODE(0x00521270, nfs::frontend::SaveNameThenForward<0x9cu, 0x20u>);
NFS_DIAGNOSTIC_CODE(0x00521270, nfs::frontend::SaveNameThenForward<0x9cu, 0x20u>);
NFS_BIND_CODE(0x00521380, nfs::frontend::ForwardThenSaveName<0xbcu, 0x40u>);
NFS_DIAGNOSTIC_CODE(0x00521380, nfs::frontend::ForwardThenSaveName<0xbcu, 0x40u>);
NFS_BIND_CODE(0x005214c0, nfs::frontend::Construct_5214c0);
NFS_DIAGNOSTIC_CODE(0x005214c0, nfs::frontend::Construct_5214c0);
NFS_BIND_CODE(0x005215d0, nfs::frontend::Construct_5215d0);
NFS_DIAGNOSTIC_CODE(0x005215d0, nfs::frontend::Construct_5215d0);
NFS_BIND_CODE(0x00521be0, nfs::frontend::Start_521be0);
NFS_DIAGNOSTIC_CODE(0x00521be0, nfs::frontend::Start_521be0);
NFS_BIND_CODE(0x00522210, nfs::frontend::MarkThenPush_522210);
NFS_DIAGNOSTIC_CODE(0x00522210, nfs::frontend::MarkThenPush_522210);
NFS_BIND_CODE(0x00522540, nfs::frontend::Construct_522540);
NFS_DIAGNOSTIC_CODE(0x00522540, nfs::frontend::Construct_522540);

NFS_BIND_CODE(0x0051dce0, nfs::frontend::RestoreScrollerDatumDispatch<nfs::frontend::ScrollerDatumKind::FormattedText>);
NFS_DIAGNOSTIC_CODE(0x0051dce0, nfs::frontend::RestoreScrollerDatumDispatch<nfs::frontend::ScrollerDatumKind::FormattedText>);
NFS_BIND_CODE(0x0051dcc0,
    nfs::memory::DeleteOwnedStorage<0x0051dcc0, &nfs::frontend::RestoreScrollerDatumDispatch<nfs::frontend::ScrollerDatumKind::FormattedText>>);
NFS_DIAGNOSTIC_CODE(0x0051dcc0,
    nfs::memory::DeleteOwnedStorage<0x0051dcc0, &nfs::frontend::RestoreScrollerDatumDispatch<nfs::frontend::ScrollerDatumKind::FormattedText>>);
NFS_BIND_CODE(0x0051dde0, nfs::frontend::RestoreScrollerDatumDispatch<nfs::frontend::ScrollerDatumKind::Value>);
NFS_DIAGNOSTIC_CODE(0x0051dde0, nfs::frontend::RestoreScrollerDatumDispatch<nfs::frontend::ScrollerDatumKind::Value>);
NFS_BIND_CODE(0x0051ddc0,
    nfs::memory::DeleteOwnedStorage<0x0051ddc0, &nfs::frontend::RestoreScrollerDatumDispatch<nfs::frontend::ScrollerDatumKind::Value>>);
NFS_DIAGNOSTIC_CODE(0x0051ddc0,
    nfs::memory::DeleteOwnedStorage<0x0051ddc0, &nfs::frontend::RestoreScrollerDatumDispatch<nfs::frontend::ScrollerDatumKind::Value>>);
