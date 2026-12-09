#include "core/original_data/shared/online_mixed_operands.h"
#include "game/net/sessions/runtime_storage.h"
#include "game/video/playback/movie_playback_state.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/packages/package_manager.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/online/game_room_screen.h"
#include "game/save/storage_interface.h"
#include "game/frontend/screens/pc_controller_screen.h"
#include "core/hook.h"
#include "game/frontend/text/fewidestring.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/ol_cu_enterbirthday.h"
#include "game/frontend/legacy/class_0089ca38.h"
#include "game/frontend/widgets/option_scroll_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned NFS_THISCALL NameHash_591160(void* self);

void NFS_THISCALL StepForward_5a8d10(void* self, unsigned count);
void NFS_THISCALL UpdateScrollArrows_589870(void* self, int position, int span, int steps, int index);
}  // namespace nfs::frontend
namespace nfs::net {
}  // namespace nfs::net

namespace nfs::str {

unsigned Length(const char* text);
                                        // 0x00460c50
char* Copy(char* dst, const char* src);
                                   // 0x00460c70
char* CopyN(char* dst, const char* src, unsigned count);
                  // 0x00460ca0
int Compare(const char* left, const char* right);
             // 0x00460d60
int CompareNoCase(const char* left, const char* right);
                   // 0x00460dd0
char* ToUpper(char* text);
                            // 0x004611c0
int FormatIgnoringSize(char* destination, int size, const char* format, ...);
  // 0x00515e20
unsigned HashFormatted(const char* format, ...);
                          // 0x00573140
unsigned HashUpperUnsigned(const char* text);

}  // namespace nfs::str

namespace nfs::stl {
void* NFS_THISCALL RingNodeAt_45d380(void* head, unsigned count);
}  // namespace nfs::stl

namespace nfs::frontend {

         // 0x0045d380
void MarkSubtree(void* node);
                                             // 0x00514c70
void ClearSubtree(void* node);
                                            // 0x00514cc0
void* NFS_THISCALL LookupName(void* self, const char* name);
              // 0x00516af0
unsigned FindOrFallback(unsigned key);
                                    // 0x0056bc10, 0x0056bc60
void NFS_THISCALL Push_56e300(void* self, void* value);
                          // 0x0056e320
void* NFS_THISCALL FindRecord_56ecc0(void*, unsigned);
                                     // 0x00572ff0
unsigned NFS_THISCALL IndexOf_586ca0(void* self, const void* wanted);
     // 0x00586ca0
                       // 0x00586d90
void* NFS_THISCALL Counterpart_592410(void* self, const void* key);
       // 0x00592410
           // 0x005b1360
  // 0x005b8400
void* NFS_THISCALL FindByMatcher(void* self, const void* key);
                               // 0x00642d70
             // 0x00739a70
void* NFS_THISCALL SlotAt1c_78bcc0(void* self);

}  // namespace nfs::frontend

namespace nfs::frontend {

void NFS_THISCALL StoreQuad_513140(void* self, unsigned first, unsigned second,
                                   unsigned third, unsigned fourth);
  // 0x005143a0
void PublishTurn_514e20(void* self, float angle);
                         // 0x00514e20
char* NFS_THISCALL CopyRecord_5160a0(void* self, void* source);
           // 0x005160a0
void* NFS_THISCALL Construct_517520(void* self, void* owner);
             // 0x00517520
int NFS_THISCALL LookupMovieValue_5178b0(void* self);
                          // 0x00518600
                        // 0x00518df0
void WidenBounded_519fc0(unsigned short* out, const char* text, unsigned room);
                            // 0x0051a040
void* NFS_THISCALL AppendNode_51ddf0(void* self, void* value);
                // 0x00521be0
bool HasString_56bc00(unsigned key);
                                      // 0x0056bc00
int NFS_THISCALL Attribute_581bf0(void* self);
                            // 0x00581bf0
void NFS_THISCALL ReadTwoPairs_5b3670(void* self, unsigned index,
                                      unsigned* first, unsigned* second);
  // 0x005b3670
                 // 0x005b8190

}  // namespace nfs::frontend

namespace nfs::math {

                                     // 0x0045da30
void NFS_THISCALL StoreFourInBoundedTable(void* self, unsigned index, float a,
                                          float b, float c, float d);

}  // namespace nfs::math



namespace nfs::sweep13 {

void* GetSingleton_796d30();
                                              // 0x00796d30
void* GetSingleton_79bac0();

}  // namespace nfs::sweep13

namespace nfs::sweep22 {

          // 0x00585980
  // 0x00586950
void NFS_THISCALL Relayout_5926b0(void* self, unsigned char full);

}  // namespace nfs::sweep22

namespace nfs::net {

                              // 0x0078be30
void* NFS_THISCALL LockedElementAt_7908d0(void* self, int index);
                         // 0x00790a60
void* OnceObject_793910();

}  // namespace nfs::net

namespace nfs::sweep52 {

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// A read of a fixed address of the game, kept opaque so that -O3 cannot fold
// a walk over neighbouring words into addresses the original never names.
template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

// Two of our own definitions take float parameters where MSVC moved plain
// words: 0x00514E20 and 0x005B3630. GCC would put a float argument through
// `fld`/`fstp`, which is a different four bytes for a signalling NaN, so the
// call goes through a signature of words instead. The address hop is what
// keeps -Wcast-function-type quiet; the call it emits is the same direct one.
template <class Fn, class T>
inline Fn* AsWords(T* function) {
    return reinterpret_cast<Fn*>(reinterpret_cast<void*>(function));
}

// A string of the game named by its address. The original pushes the same
// imm32; nothing is folded, so this needs no barrier.
inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// The list nodes of this band are reached through their +0x04 link and used
// four bytes lower: `test eax,eax; je; add eax,0xfffffffc`. A null stays null.
inline void* Back4(void* node) {
    return node != nullptr ? static_cast<unsigned char*>(node) - 4 : nullptr;
}

// ---------------------------------------------------------------- the game

// The two objects every screen body in this band speaks to. 0x0091CADC is the
// message hub; 0x0091CF90 is the settings block whose flag word at +0x12C the
// handlers raise and clear.
inline void* Hub() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline void* Settings() { return Global<void*>(NFS_AT(bss_0091CF90)); }

// 0x00652AD0 and 0x00652B00 are five-byte relays we have replaced. `CodeAt`
// says "the code that lives here"; `OriginalAt` on them would come back to us.
inline void* Allocate(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}

// The four posters. Their operands were read off the bytes: ret 0x10 over four
// stack arguments for three of them, a bare ret for the pair that takes its
// arguments cdecl.
inline void Post(unsigned key, void* target, int third, int fourth) {
    ::nfs::frontend::ScreenEventQueue::QueueForName(
        reinterpret_cast<const ::nfs::frontend::ScreenPackageStack*>(Hub()), key,
        static_cast<const char*>(static_cast<const void*>(target)), third, fourth);
}

using ShowFn = void NFS_THISCALL(void*, const void*, int, int, int);
inline void Show(const void* screen, int a, int b, int c) {
    ::nfs::frontend::ScreenPackageStack::SwitchAs<ShowFn>(Hub(), screen, a, b, c);
}

using ShowWithFn = void NFS_THISCALL(void*, const void*, void*, int, int);
inline void ShowWith(const void* screen, void* owner, int a, int b) {
    ::nfs::frontend::ScreenPackageStack::PushAs<ShowWithFn>(Hub(), screen, owner, a, b);
}

// 0x00525220 and 0x005252D0: the two publishers, both cdecl and both left in
// the band. 0x005252D0 is variadic in the original -- three of its call sites
// here push three arguments and one pushes four -- so it is reached through
// two aliases rather than one.
inline void PublishKey(void* screen, unsigned field, unsigned value) {
    ::nfs::frontend::language::SetObjectTextKey(screen, field, value);
}

using PublishTextFn = int (void*, unsigned, const char*);
inline void PublishText(void* screen, unsigned field, const char* text) {
    ::nfs::frontend::FormatPackageText(screen, field, text);
}

using PublishText2Fn = int (void*, unsigned, const char*, unsigned);
inline void PublishText2(void* screen, unsigned field, const char* format,
                         unsigned value) {
    ::nfs::frontend::FormatPackageText(screen, field, format, value);
}

// The name lookup written out. Twenty bodies of this batch carry it inlined;
// 0x00524850 is the same three lines and is ours, but not one of these
// hundred and three calls it.
inline void* SelectByName(const char* name, const void* key) {
    if (name == nullptr) {
        return nullptr;
    }
    void* const owner = ::nfs::frontend::LookupName(Hub(), name);
    if (owner == nullptr) {
        return nullptr;
    }
    return ::nfs::frontend::FindByMatcher(owner, key);
}


}  // namespace


// 0x00520430. `ret 0x10` with `this` in ecx: thiscall over four stack words.
// The first is read as a byte (`mov dl,[esp+0x1c]`) and lands at +0x18C. When
// the name is null the fallback string of 0x9700A5AD takes its place, and
// either way 0x9B bytes are copied to +0x4C.
void* NFS_THISCALL Construct_520430(void* self, char first, void* second,
                                    const char* name, unsigned fourth) {
    using InitFn = void NFS_THISCALL(void*, unsigned, const char*, unsigned, void*);
    ::nfs::CodeAt<InitFn>(0x00589600u)(self, 0xcu, name, fourth, second);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_0089C4C4);
    At<char>(self, 0x18c) = first;
    At<unsigned>(self, 0x1c) = 0xc2fa0000u;
    const char* const source =
        name != nullptr
            ? name
            : reinterpret_cast<const char*>(
                  ::nfs::frontend::FindOrFallback(0x9700a5adu));
    ::nfs::str::CopyN(static_cast<char*>(self) + 0x4c, source, 0x9bu);
    return self;
}

// 0x005219B0. `ret 4`. 0x15 bytes of the name are kept at +0x18C.
void* NFS_THISCALL Construct_5219b0(void* self, const char* name) {
    using InitFn = void NFS_THISCALL(void*, unsigned, const char*, unsigned, void*);
    ::nfs::CodeAt<InitFn>(0x00589600u)(self, 0x14u, name, 1u,
                                           reinterpret_cast<void*>(1u));
    At<unsigned>(self, 0x0) = NFS_AT(rdata_0089C9A4);
    ::nfs::str::CopyN(static_cast<char*>(self) + 0x18c, name, 0x15u);
    return self;
}

// 0x0052F600. `ret 0x14`; 0x0052F500 takes six stack words and cleans them.
void* NFS_THISCALL Construct_52f600(void* self, void* first, void* second,
                                    void* third, void* fourth, void* fifth) {
    using BaseFn = void NFS_THISCALL(void*, void*, void*, void*, void*, void*, int);
    ::nfs::CodeAt<BaseFn>(0x0052f500u)(self, fifth, first, second, third,
                                           fourth, 0);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_0089D768);
    At<int>(self, 0x38) = -1;
    return self;
}

// 0x0052F660. The same base with a literal 8 in the first slot, then the two
// scales of the record at +0x0C. The last argument is a float in the original
// -- it is taken and passed as the word it is, because 0x00514E20 is ours and
// an x87 round trip through a float parameter is not the same four bytes.
void* NFS_THISCALL HeliItem_HeliItem(void* self, void* first, void* second,
                                    unsigned* third, void* fourth,
                                    unsigned fifth) {
    using BaseFn = void NFS_THISCALL(void*, int, void*, void*, void*, unsigned, int);
    ::nfs::CodeAt<BaseFn>(0x0052f500u)(self, 8, second, third, fourth, fifth,
                                           0);
    At<int>(self, 0x38) = -1;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_0089D768, 0x1c);
    At<void*>(self, 0x3c) = first;
    At<float>(self, 0x18) =
        ::nfs::frontend::FEObject::SurfaceWidthRatio(
            static_cast<::nfs::frontend::FEObject*>(At<void*>(self, 0xc)));
    At<float>(self, 0x1c) =
        ::nfs::frontend::FEObject::SurfaceHeightRatio(
            static_cast<::nfs::frontend::FEObject*>(At<void*>(self, 0xc)));
    ::nfs::CodeAt<void(void*, unsigned, unsigned)>(0x00525050u)(
        At<void*>(self, 0x3c), third[0], third[1]);
    using TurnRawFn = void(void*, unsigned);
    AsWords<TurnRawFn>(&::nfs::frontend::PublishTurn_514e20)(
        At<void*>(self, 0x3c), fifth);
    return self;
}

// 0x00525DF0. Get-or-create: the slot is read, and only when it is empty is
// a block taken and constructed.
void* GetSingleton_525df0() {
    void* instance = Global<::nfs::video::MoviePlayer*>(NFS_ADDR(::nfs::video::MoviePlayback().player));
    if (instance == nullptr) {
        void* const raw = Allocate(0x148u);
        instance = raw != nullptr
                       ? ::nfs::frontend::Construct_517520(raw, nullptr)
                       : nullptr;
        Global<::nfs::video::MoviePlayer*>(NFS_ADDR(::nfs::video::MoviePlayback().player)) =
            static_cast<::nfs::video::MoviePlayer*>(instance);
    }
    return instance;
}

// --------------------------------------------------------------------------
// The screen bodies. All of them end in one of the four posters; the two
// eight- and ten-argument ones at 0x00598970 and 0x00598BB0 are cdecl, and
// their operand lists were counted off the `add esp` that follows.

using Emit7Fn = void*(void*, const char*, int, unsigned, int, int, unsigned);

// 0x00520540. cdecl over two: the record first, the screen second.
void Close_520540(void* record, void* screen) {
    ::nfs::frontend::OwnedDialogSession::Dismiss(At<void*>(screen, 0x124));
    At<unsigned>(screen, 0x124) = 0;
    if (At<unsigned>(record, 0xc) != 0) {
        ::nfs::CodeAt<Emit7Fn>(0x00598970u)(
            At<void*>(screen, 0x10), Text(NFS_AT(sharedZeroSentinel)), 1, 0x417b2601u, -1, -1,
            ::nfs::frontend::FindOrFallback(0x6a4ec4abu));
    }
    Post(0xaf0bbd92u, At<void*>(screen, 0x10), -1, 0xff);
}

// 0x00522680. cdecl over one. The store of 1 into 0x0091CA85 that the
// original makes before it has looked at the byte at +0x524C is written here
// as the choice it amounts to: the second store follows it with nothing in
// between that could read the first.
void Sync_522680(void* record) {
    if (At<unsigned>(record, 0xc) != 0) {
        return;
    }
    void* const first = ::nfs::net::LockedElementAt_7908d0(
        ::nfs::sweep13::GetSingleton_79bac0(), 0);
    void* const second =
        ::nfs::frontend::SlotAt1c_78bcc0(::nfs::sweep13::GetSingleton_79bac0());
    if (first != nullptr && second != nullptr &&
        At<unsigned>(first, 0) == At<unsigned>(second, 0)) {
        return;
    }
    void* const hub = Hub();
    Global<unsigned char>(NFS_AT(data_008F32FC)) = 0;
    void* const owner = At<void*>(hub, 0);
    Global<unsigned char>(NFS_AT(bss_0091CA85)) =
        (owner != nullptr && At<unsigned char>(owner, 0x524c) != 0) ? 1 : 0;
    ::nfs::CodeAt<void NFS_THISCALL(void*, void*)>(0x00791540u)(
        ::nfs::net::OnceObject_793910(),
        const_cast<char*>(Text(NFS_AT(sharedZeroSentinel))));
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using RingNodeAt_45d380Fn = decltype(::nfs::stl::RingNodeAt_45d380);

// --------------------------------------------------------------------------
// The name lookup, written out twenty times by MSVC and once here.

// 0x00524610 and 0x005246B0. The second is the tail of the first: the guard
// in front of it asks the same question two ways, and which one it asks is
// decided by the counter at 0x0091D218. The first argument is not read.
void NFS_THISCALL Cancel_524610(void* self, void*, void* second) {
    void* answer = nullptr;
    if (static_cast<int>(NFS_OBJ(bss_0091D218)) > 0) {
        answer = ::nfs::frontend::FEPackageManager::Current()->FindPackage(
            Text(NFS_AT(rdata_0089CBF0)));
    } else {
        answer = ::nfs::CodeAt<void* NFS_THISCALL(void*, void*)>(0x005b5b70u)(
            static_cast<unsigned char*>(At<void*>(NFS_OBJ(publishedFrontendController), 0)) +
                0xd8,
            const_cast<char*>(Text(NFS_AT(rdata_0089CBF0))));
    }
    if (answer != nullptr) {
        return;
    }
    if (At<void*>(self, 0x2c) != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(At<void*>(self, 0x2c));
        At<void*>(self, 0x2c) = nullptr;
    }
    if (second == nullptr) {
        Global<unsigned>(NFS_AT(challengeInvitationPending)) = 0;
        Post(0x4fbee42au, At<void*>(self, 0x10), -1, 0xff);
        return;
    }
    if (At<unsigned char>(self, 0x14d) == 0) {
        ::nfs::CodeAt<void(void*, void*)>(0x00513b50u)(At<void*>(self, 0x10),
                                                           second);
    }
}

void NFS_THISCALL Cancel_5246b0(void* self, void*, void* second) {
    if (At<void*>(self, 0x2c) != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(At<void*>(self, 0x2c));
        At<void*>(self, 0x2c) = nullptr;
    }
    if (second != nullptr && At<unsigned char>(self, 0x14d) == 0) {
        ::nfs::CodeAt<void(void*, void*)>(0x00513b50u)(At<void*>(self, 0x10),
                                                           second);
    }
}

// 0x005248C0. cdecl over two. The eight bytes on the stack are the matcher
// 0x005B1560 walks with: a vtable word and the flag byte, which is taken from
// the second argument as a byte.
void Apply_5248c0(const char* name, unsigned flag) {
    void* const owner = ::nfs::frontend::LookupName(Hub(), name);
    if (owner == nullptr) {
        return;
    }
    struct Matcher {
        unsigned vtable;
        unsigned char flag;
    };
    Matcher matcher;
    matcher.vtable = NFS_AT(objectVisibilitySetterTable);
    matcher.flag = static_cast<unsigned char>(flag);
    ::nfs::CodeAt<void NFS_THISCALL(void*, Matcher*)>(0x005b1560u)(owner,
                                                                       &matcher);
}

// 0x00524980. The hash of the third argument is taken whether or not there is
// anything to look it up in: the original computes it after the selection has
// already failed to a null.
void* FindTagged_524980(const char* name, const void* key, const char* tag) {
    void* const selection = SelectByName(name, key);
    const unsigned hash = ::nfs::str::HashUpperUnsigned(tag);
    if (selection == nullptr) {
        return nullptr;
    }
    return static_cast<::nfs::frontend::FEObject*>(selection)->FindScript(
                                           reinterpret_cast<const void*>(hash));
}

// 0x005249D0.
void* FindTagged_5249d0(const char* name, const void* key, const void* tag) {
    void* const selection = SelectByName(name, key);
    if (selection == nullptr) {
        return nullptr;
    }
    return static_cast<::nfs::frontend::FEObject*>(selection)->FindScript(tag);
}

// 0x00524A50. `al` and nothing else on the failing path: a bool.
bool IsFilled_524a50(const char* name, const void* key, const void* tag) {
    void* const selection = SelectByName(name, key);
    if (selection == nullptr) {
        return false;
    }
    void* const entry = static_cast<::nfs::frontend::FEObject*>(selection)->FindScript(tag);
    if (entry == nullptr) {
        return false;
    }
    return At<int>(entry, 0x10) >= At<int>(entry, 0xc);
}

// 0x00524AF0. Two selections of the same name, and the larger of their two
// counts written into the other.
void Level_524af0(const char* name, const void* first, const void* second) {
    void* const left = SelectByName(name, first);
    void* const right = SelectByName(name, second);
    if (left == nullptr || right == nullptr) {
        return;
    }
    void* const leftBody = At<void*>(left, 0x54);
    if (leftBody == nullptr) {
        return;
    }
    void* const rightBody = At<void*>(right, 0x54);
    if (rightBody == nullptr) {
        return;
    }
    if (At<unsigned>(leftBody, 0x30) != At<unsigned>(rightBody, 0x30)) {
        return;
    }
    const int leftCount = At<int>(leftBody, 0x10);
    const int rightCount = At<int>(rightBody, 0x10);
    if (leftCount > rightCount) {
        At<int>(rightBody, 0x10) = leftCount;
    } else {
        At<int>(leftBody, 0x10) = rightCount;
    }
}

// 0x00524B80 and 0x00524C00. One shape: the pair already in the table is read
// back and written out again beside the pair the caller brings, and which of
// the two halves the caller replaces is the whole difference between them.
// The four words move as words here, not as floats -- see AsWords above.
template <bool ReplaceFirst>
void StorePair(void* self, const unsigned* pair, unsigned index) {
    if (self == nullptr) {
        return;
    }
    // Four zeroed words: the original clears all four slots before the read,
    // and 0x005B3670 writes none of them when the index is out of range.
    unsigned kept[2] = {0, 0};
    unsigned other[2] = {0, 0};
    using StoreRawFn = void NFS_THISCALL(void*, unsigned, unsigned, unsigned,
                                         unsigned, unsigned);
    if constexpr (ReplaceFirst) {
        ::nfs::frontend::ReadTwoPairs_5b3670(self, index, other, kept);
        AsWords<StoreRawFn>(&::nfs::math::StoreFourInBoundedTable)(
            self, index, pair[0], pair[1], kept[0], kept[1]);
    } else {
        ::nfs::frontend::ReadTwoPairs_5b3670(self, index, kept, other);
        AsWords<StoreRawFn>(&::nfs::math::StoreFourInBoundedTable)(
            self, index, kept[0], kept[1], pair[0], pair[1]);
    }
    At<unsigned>(self, 0x1c) |= 0x400000u;
}

// 0x00524C80.
void PublishVector_524c80(const char* name, const void* key,
                          const float* value) {
    if (name == nullptr) {
        return;
    }
    void* const owner = ::nfs::frontend::LookupName(Hub(), name);
    if (owner == nullptr) {
        return;
    }
    void* const entry = ::nfs::frontend::FindByMatcher(owner, key);
    if (entry == nullptr) {
        return;
    }
    static_cast<::nfs::frontend::FEObject*>(entry)->PublishVector3<0x1c, 2>(value, 0);
}

// 0x00525470. Bit 26 of the word at +0x1C, inverted.
bool IsClear_525470(const char* name, const void* key) {
    void* const entry = SelectByName(name, key);
    if (entry == nullptr) {
        return false;
    }
    return ((~(At<unsigned>(entry, 0x1c) >> 26)) & 1u) != 0;
}

// 0x00525A70. Recursive. The name is looked up in `this`, not in the hub, and
// every node of the list at +0xE0 of the object at +0x00 that points back at
// it is walked into.
void NFS_THISCALL Purge_525a70(void* self, const char* name) {
    void* const target = ::nfs::frontend::LookupName(self, name);
    void* node = At<void*>(At<void*>(self, 0x0), 0xe0);
    while (node != nullptr) {
        void* const next = At<void*>(node, 0x4);
        if (At<void*>(node, 0x3c) == target &&
            ::nfs::str::Compare(At<const char*>(node, 0xc),
                                At<const char*>(target, 0xc)) != 0 &&
            At<int>(node, 0x1c) < 0x64) {
            Purge_525a70(self, At<const char*>(node, 0xc));
            ::nfs::frontend::ScreenPackageStack::PopAs<void NFS_THISCALL(void*, int)>(Hub(),
                                                                          1);
        }
        node = next;
    }
}

// 0x00525D50. The flag at 0x0091CB0C says whether the second name was given.
void SetPrompt_525d50(const char* first, const char* second) {
    Global<char>(NFS_AT(bss_0091CB0C)) = 0;
    ::nfs::str::CopyN(&NFS_OBJ(data_008F3790, .text[0]), first, 0x3fu);
    NFS_OBJ(data_008F3790, .text[0x3f]) = '\0';
    if (second != nullptr) {
        Global<char>(NFS_AT(bss_0091CB0C)) = 1;
        ::nfs::str::CopyN(&NFS_OBJ(data_008F37D0, .text[0]), second, 0x3fu);
        NFS_OBJ(data_008F37D0, .text[0x3f]) = '\0';
    }
    ShowWith(NFS_OBJ(data_008F3810), nullptr, 0, 0);
}

// 0x00525EF0. `ret 4`; eax is zero on the way out and nothing reads it.
void NFS_THISCALL Init_525ef0(void* self, void* source) {
    ::nfs::frontend::CopyRecord_5160a0(self, source);
    At<int>(self, 0x0) = ::nfs::frontend::LookupMovieValue_5178b0(self);
    At<unsigned>(self, 0x124) = 0;
    At<unsigned char>(self, 0x128) = 1;
    At<unsigned char>(self, 0x129) = 0;
    At<unsigned>(self, 0x12c) = 0;
    At<unsigned>(self, 0x130) = 0;
    At<unsigned>(self, 0x134) = 0;
    At<unsigned>(self, 0x138) = 0;
    At<unsigned>(self, 0x13c) = 0;
}

// 0x00527370. `ret 8` and neither argument read. Both arms end in the same
// virtual with the same offset; when the ring is empty the pointer it is
// given is the bare 0x0C the null walks into, which is why it is spelt out.
void NFS_THISCALL Notify_527370(void* self, void*, void*) {
    void* const sink = At<void*>(Global<void*>(NFS_AT(bss_0091CB20)), 0xcc);
    void* const raw = ::nfs::Named<RingNodeAt_45d380Fn>(&::nfs::stl::RingNodeAt_45d380)(
        static_cast<unsigned char*>(self) + 0xc, 0);
    void* const node = Back4(raw);
    void* const target =
        reinterpret_cast<void*>(reinterpret_cast<unsigned>(node) + 0xcu);
    using SlotFn = void NFS_THISCALL(void*, void*);
    (*At<SlotFn*>(At<void*>(sink, 0x0), 0x18))(sink, target);
}

// 0x00527EA0. The hash is taken before the name is even looked at.
void* FindActive_527ea0(const char* name, const char* tag) {
    const unsigned hash = ::nfs::str::HashUpperUnsigned(tag);
    if (name == nullptr) {
        return nullptr;
    }
    void* const owner = ::nfs::frontend::LookupName(Hub(), name);
    if (owner == nullptr) {
        return nullptr;
    }
    void* const entry = ::nfs::frontend::FindByMatcher(
        owner, reinterpret_cast<const void*>(hash));
    if (entry == nullptr) {
        return nullptr;
    }
    return At<int>(entry, 0x18) == 1 ? entry : nullptr;
}

// 0x00527F30. 0x100 bytes into the buffer the entry points at.
void SetText_527f30(const char* name, const void* key, const char* text) {
    if (name == nullptr) {
        return;
    }
    void* const owner = ::nfs::frontend::LookupName(Hub(), name);
    if (owner == nullptr) {
        return;
    }
    void* const entry = ::nfs::frontend::FindByMatcher(owner, key);
    if (entry == nullptr) {
        return;
    }
    ::nfs::str::CopyN(static_cast<char*>(At<void*>(entry, 0x24)), text, 0x100u);
    At<unsigned>(entry, 0x1c) |= 0x400000u;
}

// 0x00522360. `ret 8` and a byte in al: `xor al,al` on both ways out that do
// not match, `mov al,0x1` on the one that does. `depth` steps along the +0x04
// links of the cell ring; the walk gives up when it reaches the node the row
// keeps at +0x10, and that way out is the one that does NOT restore the
// selection, so it is written as its own `return`.
bool NFS_THISCALL FindRowByName_522360(void* self, int depth, const char* name) {
    void* row = Back4(At<void*>(self, 0x3c));
    const unsigned saved = ::nfs::frontend::IndexOf_586ca0(
        static_cast<unsigned char*>(self) + 0x2c, At<void*>(self, 0x50));
    unsigned index = 1;
    if (At<unsigned>(self, 0x48) > 1u) {
        do {
            void* cell = Back4(At<void*>(row, 0xc));
            if (depth > 1) {
                void* const fence = Back4(At<void*>(row, 0x10));
                int step = 1;
                do {
                    if (cell == fence) {
                        return false;
                    }
                    cell = Back4(At<void*>(cell, 0x4));
                    ++step;
                } while (step < depth);
            }
            int answer = 0;
            if (At<char>(cell, 0xc) != 0) {
                answer = ::nfs::str::CompareNoCase(
                    name, static_cast<char*>(cell) + 0xc);
            } else {
                answer = ::nfs::str::CompareNoCase(
                    name, reinterpret_cast<const char*>(
                              ::nfs::frontend::FindOrFallback(
                                  At<unsigned>(cell, 0x8c))));
            }
            if (answer == 0) {
                ::nfs::Named<void NFS_THISCALL(void*, unsigned)>(&::nfs::frontend::StepForward_5a8d10)(
                    static_cast<unsigned char*>(self) + 0x2c, index);
                return true;
            }
            row = Back4(At<void*>(row, 0x4));
            ++index;
        } while (index < At<unsigned>(self, 0x48));
    }
    ::nfs::Named<void NFS_THISCALL(void*, unsigned)>(&::nfs::frontend::StepForward_5a8d10)(
        static_cast<unsigned char*>(self) + 0x2c, saved);
    return false;
}


unsigned NFS_THISCALL SyncDeviceModeNative_52af20(void* self) {
    return static_cast<::nfs::frontend::PCControllerScreen*>(self)->SyncDeviceMode();
}
void NFS_THISCALL Sync_52af20(void* self) {
    static_cast<::nfs::frontend::PCControllerScreen*>(self)->SyncDeviceMode();
}

// 0x0052C520. `ret 0xc`. The key is the sum of the second and third
// arguments, and the node found -- or null when any step fails -- is appended
// to the object the first argument names.
void NFS_THISCALL AppendFound_52c520(void* self, void* list, unsigned first,
                                     unsigned second) {
    void* found = nullptr;
    void* const name = At<void*>(self, 0x10);
    if (name != nullptr) {
        void* const owner =
            ::nfs::frontend::LookupName(Hub(), static_cast<char*>(name));
        if (owner != nullptr) {
            found = ::nfs::frontend::FindByMatcher(
                owner, reinterpret_cast<const void*>(first + second));
        }
    }
    ::nfs::frontend::AppendNode_51ddf0(list, found);
}

// 0x0052EE10. The subtree of the entry is cleared, and a failed lookup clears
// nothing at all -- the original still makes the call, with null.
void NFS_THISCALL Clear_52ee10(void* self) {
    void* found = nullptr;
    void* const name = At<void*>(self, 0x10);
    if (name != nullptr) {
        void* const owner =
            ::nfs::frontend::LookupName(Hub(), static_cast<char*>(name));
        if (owner != nullptr) {
            found = ::nfs::frontend::FindByMatcher(
                owner, reinterpret_cast<const void*>(0x7fe4020fu));
        }
    }
    ::nfs::frontend::ClearSubtree(found);
}

// 0x00534210. `ret 4`; the `push eax` sits above the branch and serves both
// calls. An empty string marks the subtree, a non-empty one clears it.
void NFS_THISCALL Apply_534210(void* self, const char* flag) {
    void* const name = At<void*>(self, 0x10);
    if (name == nullptr) {
        return;
    }
    void* const owner =
        ::nfs::frontend::LookupName(Hub(), static_cast<char*>(name));
    if (owner == nullptr) {
        return;
    }
    void* const entry = ::nfs::frontend::FindByMatcher(
        owner, reinterpret_cast<const void*>(0x43578deau));
    if (entry == nullptr) {
        return;
    }
    if (*flag == 0) {
        ::nfs::frontend::MarkSubtree(entry);
    } else {
        ::nfs::frontend::ClearSubtree(entry);
    }
}

// 0x005353F0. `ret 8` and a store into `[ecx+0x58]`, so the object arrives in
// ecx. The second key copies three words into the block 0x3C past the holder.
void NFS_THISCALL Handle_5353f0(void* self, void* target, unsigned key) {
    auto* const row = static_cast<::nfs::frontend::OL_CU_EnterBirthday*>(self);
    if (key == 0xc407210u) {
        row->field_58 = target;
        ShowWith(Text(NFS_AT(rdata_0089DC44)), self, 0, 0);
        return;
    }
    if (key != 0xda5b8712u) {
        return;
    }
    unsigned char* const block =
        static_cast<unsigned char*>(Global<void*>(NFS_AT(bss_0091CA68))) + 0x3c;
    At<unsigned>(block, 0x104) = row->field_4c;
    At<unsigned>(block, 0x108) = row->field_50;
    At<unsigned>(block, 0x10c) = row->field_54;
}

// 0x005360A0. `mov eax,1` on the way that acts and `xor eax,eax` on the way
// that does not, so the answer is a flag even though no caller in the image
// reads it.
bool Sync_5360a0() {
    void* const settings = Settings();
    if (At<unsigned>(settings, 0x19c) != 2u) {
        return false;
    }
    At<unsigned>(settings, 0x13c) = 0;
    At<unsigned>(Settings(), 0x12c) |= 0x400u;
    Show(Text(NFS_AT(rdata_0089D1F0)), 0, 0, 0);
    return true;
}

// 0x0053D7D0. The screen is read again between the two publishes, so both go
// to the field as it stands at the moment of the call.
void NFS_THISCALL PublishName_53d7d0(void* self) {
    PublishKey(At<void*>(self, 0x10), 0x7326e44cu, 0xb90429eau);
    void* const screen = At<void*>(self, 0x10);
    void* const member = ::nfs::frontend::SelectedIdentityStorage(
        static_cast<unsigned char*>(Settings()) + 0x134);
    PublishText(screen, 0x92d8775bu, static_cast<const char*>(member));
}

// 0x0053ED60. A five-way jump table at 0x0053EDC0, read out of speed.exe: the
// entries in order are 0x0053ED7A, 0x0053ED73, 0x0053ED88, 0x0053ED81 and
// 0x0053ED8F, which is the mapping below. The `add esp,4` after the hashing
// call leaves the shared text pointer in place, making this the four-argument
// publish.


// ---------------------------------------------------------------------------
// 0x00521A20. `ret 8`. The relay at 0x00574BF0 takes its own two words off the
// stack -- it ends on `ret 8` and never reads ecx -- which is why the
// `add esp,0x10` at the end of this body covers only the three words of
// bStrNCpy and the one of bToUpper. The copy is 0x15 bytes and is not
// terminated here; bToUpper walks to the end of what is already there.
void NFS_THISCALL Handle_521a20(void* self, void* target, unsigned key) {
    ::nfs::CodeAt<void NFS_STDCALL(void*, unsigned)>(0x00574bf0u)(target,
                                                                     key);
    if (key == 0xda5b8712u) {
        char* const upper = static_cast<char*>(self) + 0x18c;
        ::nfs::str::CopyN(upper, static_cast<char*>(self) + 0x4c, 0x15u);
        ::nfs::str::ToUpper(upper);
    }
}


}  // namespace nfs::sweep52

NFS_BIND_CODE(0x00520430, nfs::sweep52::Construct_520430);
NFS_DIAGNOSTIC_CODE(0x00520430, nfs::sweep52::Construct_520430);
NFS_BIND_CODE(0x00520540, nfs::sweep52::Close_520540);
NFS_DIAGNOSTIC_CODE(0x00520540, nfs::sweep52::Close_520540);
NFS_BIND_CODE(0x005219b0, nfs::sweep52::Construct_5219b0);
NFS_DIAGNOSTIC_CODE(0x005219b0, nfs::sweep52::Construct_5219b0);
NFS_BIND_CODE(0x00521a20, nfs::sweep52::Handle_521a20);
NFS_DIAGNOSTIC_CODE(0x00521a20, nfs::sweep52::Handle_521a20);
NFS_BIND_CODE(0x00522360, nfs::sweep52::FindRowByName_522360);
NFS_DIAGNOSTIC_CODE(0x00522360, nfs::sweep52::FindRowByName_522360);
NFS_BIND_CODE(0x00522680, nfs::sweep52::Sync_522680);
NFS_DIAGNOSTIC_CODE(0x00522680, nfs::sweep52::Sync_522680);
NFS_BIND_CODE(0x00524610, nfs::sweep52::Cancel_524610);
NFS_DIAGNOSTIC_CODE(0x00524610, nfs::sweep52::Cancel_524610);
NFS_BIND_CODE(0x005246b0, nfs::sweep52::Cancel_5246b0);
NFS_DIAGNOSTIC_CODE(0x005246b0, nfs::sweep52::Cancel_5246b0);
NFS_BIND_CODE(0x005248c0, nfs::sweep52::Apply_5248c0);
NFS_DIAGNOSTIC_CODE(0x005248c0, nfs::sweep52::Apply_5248c0);
NFS_BIND_CODE(0x00524980, nfs::sweep52::FindTagged_524980);
NFS_DIAGNOSTIC_CODE(0x00524980, nfs::sweep52::FindTagged_524980);
NFS_BIND_CODE(0x005249d0, nfs::sweep52::FindTagged_5249d0);
NFS_DIAGNOSTIC_CODE(0x005249d0, nfs::sweep52::FindTagged_5249d0);
NFS_BIND_CODE(0x00524a50, nfs::sweep52::IsFilled_524a50);
NFS_DIAGNOSTIC_CODE(0x00524a50, nfs::sweep52::IsFilled_524a50);
NFS_BIND_CODE(0x00524af0, nfs::sweep52::Level_524af0);
NFS_DIAGNOSTIC_CODE(0x00524af0, nfs::sweep52::Level_524af0);
NFS_BIND_CODE(0x00524c00, nfs::sweep52::StorePair<false>);
NFS_DIAGNOSTIC_CODE(0x00524c00, nfs::sweep52::StorePair<false>);
NFS_BIND_CODE(0x00524c80, nfs::sweep52::PublishVector_524c80);
NFS_DIAGNOSTIC_CODE(0x00524c80, nfs::sweep52::PublishVector_524c80);
NFS_BIND_CODE(0x00525470, nfs::sweep52::IsClear_525470);
NFS_DIAGNOSTIC_CODE(0x00525470, nfs::sweep52::IsClear_525470);
NFS_BIND_CODE(0x00525a70, nfs::sweep52::Purge_525a70);
NFS_DIAGNOSTIC_CODE(0x00525a70, nfs::sweep52::Purge_525a70);
NFS_BIND_CODE(0x00525d50, nfs::sweep52::SetPrompt_525d50);
NFS_DIAGNOSTIC_CODE(0x00525d50, nfs::sweep52::SetPrompt_525d50);
NFS_BIND_CODE(0x00525df0, nfs::sweep52::GetSingleton_525df0);
NFS_DIAGNOSTIC_CODE(0x00525df0, nfs::sweep52::GetSingleton_525df0);
NFS_BIND_CODE(0x00525ef0, nfs::sweep52::Init_525ef0);
NFS_DIAGNOSTIC_CODE(0x00525ef0, nfs::sweep52::Init_525ef0);
NFS_BIND_CODE(0x00527370, nfs::sweep52::Notify_527370);
NFS_DIAGNOSTIC_CODE(0x00527370, nfs::sweep52::Notify_527370);
NFS_BIND_CODE(0x00527ea0, nfs::sweep52::FindActive_527ea0);
NFS_DIAGNOSTIC_CODE(0x00527ea0, nfs::sweep52::FindActive_527ea0);
NFS_BIND_CODE(0x00527f30, nfs::sweep52::SetText_527f30);
NFS_DIAGNOSTIC_CODE(0x00527f30, nfs::sweep52::SetText_527f30);
NFS_BIND_CODE(0x0052af20, nfs::sweep52::SyncDeviceModeNative_52af20);
NFS_DIAGNOSTIC_CODE(0x0052af20, nfs::sweep52::SyncDeviceModeNative_52af20);
NFS_BIND_CODE(0x0052c520, nfs::sweep52::AppendFound_52c520);
NFS_DIAGNOSTIC_CODE(0x0052c520, nfs::sweep52::AppendFound_52c520);
NFS_BIND_CODE(0x0052ee10, nfs::sweep52::Clear_52ee10);
NFS_DIAGNOSTIC_CODE(0x0052ee10, nfs::sweep52::Clear_52ee10);
NFS_BIND_CODE(0x0052f600, nfs::sweep52::Construct_52f600);
NFS_DIAGNOSTIC_CODE(0x0052f600, nfs::sweep52::Construct_52f600);
NFS_BIND_CODE(0x0052f660, nfs::sweep52::HeliItem_HeliItem);
NFS_DIAGNOSTIC_CODE(0x0052f660, nfs::sweep52::HeliItem_HeliItem);
NFS_BIND_CODE(0x00534210, nfs::sweep52::Apply_534210);
NFS_DIAGNOSTIC_CODE(0x00534210, nfs::sweep52::Apply_534210);
NFS_BIND_CODE(0x005353f0, nfs::sweep52::Handle_5353f0);
NFS_DIAGNOSTIC_CODE(0x005353f0, nfs::sweep52::Handle_5353f0);
NFS_BIND_CODE(0x005360a0, nfs::sweep52::Sync_5360a0);
NFS_DIAGNOSTIC_CODE(0x005360a0, nfs::sweep52::Sync_5360a0);
NFS_BIND_CODE(0x0053d7d0, nfs::sweep52::PublishName_53d7d0);
NFS_DIAGNOSTIC_CODE(0x0053d7d0, nfs::sweep52::PublishName_53d7d0);
