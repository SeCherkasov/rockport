#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/festring.h"
#include "game/memory/runtime_memory.h"
#include "game/render/scene/model_renderer.h"
#include "core/hook.h"
#include "game/frontend/legacy/rideinfo.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/garage/feshoppingcartitem.h"
#include "game/frontend/settings/online_match_settings_rows.h"
#include "game/frontend/legacy/class_008b788c.h"
#include "game/frontend/legacy/trackdirection.h"
#include "game/frontend/legacy/class_008b8054.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned char NFS_THISCALL RowMatches_7a4df0(void* self, void* row);
void PublishField_515c00(void* field, unsigned value);
}  // namespace nfs::frontend



namespace nfs::frontend {

                         // 0x00586fa0
void* NFS_THISCALL FindByKey_7aeb90(void* self, const void* key);
         // 0x007aeb90
void* NFS_THISCALL RecordAt_56f100(void* self, unsigned char index);
      // 0x0056f100
void* NFS_THISCALL RecordAt_56dbe0(void* self, int index);
                    // 0x0056ecc0
void SelectEntryByKey(void* self, const void* key, char alsoClear);
  // 0x0078a310
void ClearSubtree(void* node);
                                            // 0x00514cc0

}  // namespace nfs::frontend

namespace nfs::frontend {

void* NFS_THISCALL ElementForIndex_56f250(void* self, unsigned,
                                          unsigned index);
                // 0x0056f250

}  // namespace nfs::frontend

namespace nfs::sweep51 {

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

// ---------------------------------------------------------------- the game

// 0x007C66D0 / 0x007C7250 -- the pair the five-byte relays at 0x00652AD0 and
// 0x00652B00 jump to. Every allocation in this band goes through them.
inline void* Allocate(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}


// The settings object. Its flag word at +0x12C and its first byte are read
// all over this band.
inline void* Settings() { return Global<void*>(NFS_AT(bss_0091CF90)); }

// `(flags >> 3) & 1` or `(flags >> 6) & 1`, both taken from one read.
inline bool Deferred() {
    const unsigned flags = At<unsigned>(Settings(), 0x12c);
    return ((flags >> 3) & 1u) != 0u || ((flags >> 6) & 1u) != 0u;
}

}  // namespace

// ------------------------------------------------------------- the lookups

// 0x007A3C00. One word behind the argument decides the answer; `ret 4` with
// no read of ecx before a write, so stdcall.
unsigned NFS_STDCALL UIQRCarSelect_GetBonusUnlockText(const unsigned* source) {
    const unsigned value = *source;
    if (value > 0x2cf370f0u) {
        if (value == 0x2cf385b2u) {
            return 0xbd8bac92u;
        }
        if (value == 0xcb6aaf2fu) {
            return 0xbd8bac91u;
        }
        return 0u;
    }
    if (value == 0x2cf370f0u) {
        return 0xbd8bac94u;
    }
    if (value > 0x00136253u) {
        return (value == 0x03a94520u) ? 0xbd8bac93u : 0u;
    }
    if (value >= 0x0013624eu) {
        return 0x4ef2a115u;
    }
    if (value < 0x0000965fu || value > 0x00009666u) {
        return 0u;
    }
    return 0x4ef2a115u;
}

// 0x007A3C70. Two jump tables, both a straight run: the eight entries at
// 0x007A3D1C answer 2..9 and the five at 0x007A3D3C answer 0x0B..0x0F.
unsigned NFS_STDCALL Index_7a3c70(const unsigned* source) {
    const unsigned value = *source;
    if (value > 0x0013624eu) {
        const unsigned index = value - 0x0013624fu;
        return (index <= 4u) ? (0x0bu + index) : 0xffffffffu;
    }
    if (value == 0x0013624eu) {
        return 0x0au;
    }
    const unsigned index = value - 0x0000965fu;
    return (index <= 7u) ? (2u + index) : 0xffffffffu;
}

// 0x007A5F40. A byte index table of 110 entries at 0x007A6034 picks one of
// the eighteen words at 0x007A5FEC; index 17 is the default arm and answers
// zero. Both tables are reproduced here as they stand in the image.
unsigned NFS_STDCALL KeyForIndex_7a5f40(unsigned value) {
    static const unsigned char kIndex[110] = {
        0, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
        17, 17, 17, 1, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
        17, 17, 17, 2, 3, 17, 17, 4, 17, 17, 17, 17, 17, 17, 17, 17, 17, 5, 6,
        7, 17, 17, 17, 17, 8, 17, 17, 17, 17, 17, 17, 17, 9, 17, 17, 17, 17,
        17, 17, 17, 10, 10, 10, 10, 10, 10, 17, 17, 11, 11, 11, 11, 11, 11, 12,
        17, 13, 17, 17, 17, 17, 17, 17, 17, 14, 17, 17, 17, 17, 17, 17, 17, 15,
        16,
    };
    static const unsigned kValues[18] = {
        0x6134c218u, 0x94e73021u, 0x61e8f83cu, 0x04d4a88du, 0xf868eb0bu,
        0x055da70cu, 0xbfa52c55u, 0xe126ff53u, 0x301dedd3u, 0x48e6ca49u,
        0x34367c86u, 0xddf80259u, 0x6857e5acu, 0x8a7697d6u, 0xb1f9b0c9u,
        0xd32729a6u, 0x78980a6bu, 0x00000000u,
    };
    const unsigned index = value - 0x19u;
    if (index > 0x6du) {
        return 0u;
    }
    return kValues[kIndex[index]];
}

// 0x007A6490. A chain of comparisons over ten words; anything else is 1.
unsigned NFS_THISCALL NFS_THISCALL Slot_7a6490(void* /*self*/, unsigned token) {
    if (token > 0x02b77febu) {
        if (token > 0x48e25793u) {
            return (token == 0xdd544a02u) ? 8u : 1u;
        }
        if (token == 0x48e25793u) {
            return 7u;
        }
        if (token == 0x0324ac97u) {
            return 6u;
        }
        return (token == 0x352d08d1u) ? 2u : 1u;
    }
    if (token == 0x02b77febu) {
        return 5u;
    }
    if (token > 0x00009536u) {
        if (token == 0x001c386bu) {
            return 0x0bu;
        }
        return (token == 0x001e6a3bu) ? 0x0au : 1u;
    }
    if (token == 0x00009536u) {
        return 4u;
    }
    if (token == 0x00000648u) {
        return 9u;
    }
    return (token == 0x00009136u) ? 3u : 1u;
}

// 0x007A6540. The eight entries at 0x007A6598 are a straight run.
unsigned NFS_THISCALL NFS_THISCALL Slot_7a6540(void* /*self*/, unsigned token) {
    return (token <= 7u) ? (2u + token) : 1u;
}

namespace {

// ---------------------------------------------------------- message handlers
//
// All five end in `ret 0x10`: four stack arguments and `this` in ecx. None of
// them is declared to answer anything -- every path either tail-calls a
// procedure or falls off the end, and what the original leaves in eax on such
// a path is the leftovers of its own work; no caller reads it.

using PostFn = void NFS_THISCALL(void*, unsigned, unsigned, unsigned, unsigned);

inline void Post(unsigned token, unsigned first = 0u, unsigned second = 0u,
                 unsigned third = 0u) {
    ::nfs::frontend::ScreenPackageStack::SwitchAs<PostFn>(Global<void*>(NFS_AT(publishedFrontendController)), token,
                                           first, second, third);
}

inline void Base(void* self, unsigned message, unsigned first, unsigned second,
                 unsigned third) {
    ::nfs::CodeAt<PostFn>(0x00587d30u)(self, message, first, second, third);
}

}  // namespace



// ----------------------------------------------- builders and their helpers
//
// The SEH frame these open is not reproduced: the module is built with
// -fno-exceptions, and the pushes of -1, the handler and fs:0, plus the writes
// of the trylevel into the frame, are unwind bookkeeping that no path of the
// body reads.

// 0x007BF180. A free function: the owner arrives on the stack, and the block
// is 0x8C bytes.
void* Create_7bf180(void* owner) {
    void* const block = Allocate(0x8cu);
    if (block == nullptr) {
        return nullptr;
    }
    return ::nfs::CodeAt<void* NFS_THISCALL(void*, void*, unsigned,
                                                unsigned, unsigned)>(0x007beed0u)(block, owner, 1u, NFS_AT(bss_009BA088), 0u);
}

// 0x007ABF20. The jump table at 0x007ABF8C was read out of the image; its last
// entry, not its first, is the arm that answers 0x7105FB23.
void NFS_THISCALL Label_7abf20(void* self) {
    static const unsigned kLabels[7] = {
        0xd1a127c5u, 0x05c62011u, 0x05c62016u, 0x05c62032u,
        0x05c62037u, 0x05c62095u, 0x7105fb23u,
    };
    const unsigned index = At<unsigned>(Settings(), 0x160);
    const unsigned label = (index <= 6u) ? kLabels[index] : 0u;
    auto* const widget = static_cast<::nfs::frontend::OL_DisconnectPercentage*>(self);
    using SetFn = void(void*, unsigned);
    ::nfs::Named<SetFn>(&::nfs::frontend::PublishField_515c00)(widget->widget.secondaryElement, label);
    ::nfs::Named<SetFn>(&::nfs::frontend::PublishField_515c00)(widget->widget.primaryElement, 0xa1e78997u);
}

// 0x007AC580.
void NFS_THISCALL TrackDirection_Draw(void* self) {
    auto* const trackDirection = static_cast<::nfs::frontend::TrackDirection*>(self);
    void* const settings = Settings();
    unsigned char flag;
    if (Deferred()) {
        flag = At<unsigned char>(settings, 0x191);
    } else {
        flag = At<unsigned char>(
            ::nfs::frontend::RecordAt_56dbe0(settings, 0x0b), 0x05);
    }
    using SetFn = void(void*, unsigned);
    ::nfs::Named<SetFn>(&::nfs::frontend::PublishField_515c00)(
        trackDirection->field_30, (flag != 0u) ? 0xa1cd823eu : 0xde6eff34u);
    ::nfs::Named<SetFn>(&::nfs::frontend::PublishField_515c00)(trackDirection->field_2c, 0xa88ffeb4u);
}

// 0x007AC450. The same guard, but the answer is a count rather than a flag,
// and it goes out through the three-argument setter.
void NFS_THISCALL NumLaps_Draw(void* self) {
    auto* const widget = static_cast<::nfs::frontend::Class_008B788C*>(self);
    void* const settings = Settings();
    unsigned char count;
    if (Deferred()) {
        count = At<unsigned char>(settings, 0x190);
    } else {
        count = At<unsigned char>(
            ::nfs::frontend::RecordAt_56dbe0(settings, 0x0b), 0x04);
    }
    ::nfs::frontend::FEString::Format(
        widget->field_30, ::nfs::OpaqueAt<const char>(NFS_AT(rdata_0089D748, 0x1c)), count);
    ::nfs::Named<void(void*, unsigned)>(&::nfs::frontend::PublishField_515c00)(widget->field_2c,
                                                          0x48494e83u);
}

// 0x007A1EF0. Three bits of the third argument choose three masks; a slot is
// taken only when the first two agree and the third does not veto it. The
// count at +0xC is read again on every step, as the original does.
void NFS_THISCALL Emit_7a1ef0(void* self, void* target, void* payload,
                              unsigned select) {
    if (At<int>(self, 0x0c) <= 0) {
        return;
    }
    const bool wantPresent = (select & 4u) != 0u;
    const bool wantClear = (select & 1u) != 0u;
    const bool wantSkip = (select & 2u) != 0u;
    unsigned offset = 0u;
    int index = 0;
    do {
        const unsigned bit = 1u << (static_cast<unsigned>(index) & 31u);
        bool take = true;
        if (wantPresent && (At<unsigned>(self, 0x00) & bit) == 0u) {
            take = false;
        }
        if (wantClear && (At<unsigned>(self, 0x08) & bit) != 0u) {
            take = false;
        }
        const bool veto = wantSkip && (At<unsigned>(self, 0x04) & bit) != 0u;
        if (!veto && take) {
            ::nfs::render::ModelRenderer::PrepareVisibleElements(
                target,
                reinterpret_cast<::nfs::render::SceneModel*>(At<unsigned char*>(self, 0x10) + offset),
                payload,
                nullptr,
                4u,
                nullptr);
        }
        ++index;
        offset += 0x18u;
    } while (index < At<int>(self, 0x0c));
}

}  // namespace nfs::sweep51

NFS_BIND_CODE(0x007a3c00, nfs::sweep51::UIQRCarSelect_GetBonusUnlockText);
NFS_DIAGNOSTIC_CODE(0x007a3c00, nfs::sweep51::UIQRCarSelect_GetBonusUnlockText);
NFS_BIND_CODE(0x007a3c70, nfs::sweep51::Index_7a3c70);
NFS_DIAGNOSTIC_CODE(0x007a3c70, nfs::sweep51::Index_7a3c70);
NFS_BIND_CODE(0x007a5f40, nfs::sweep51::KeyForIndex_7a5f40);
NFS_DIAGNOSTIC_CODE(0x007a5f40, nfs::sweep51::KeyForIndex_7a5f40);
NFS_BIND_CODE(0x007a6490, nfs::sweep51::Slot_7a6490);
NFS_DIAGNOSTIC_CODE(0x007a6490, nfs::sweep51::Slot_7a6490);
NFS_BIND_CODE(0x007a6540, nfs::sweep51::Slot_7a6540);
NFS_DIAGNOSTIC_CODE(0x007a6540, nfs::sweep51::Slot_7a6540);
NFS_BIND_CODE(0x007abf20, nfs::sweep51::Label_7abf20);
NFS_DIAGNOSTIC_CODE(0x007abf20, nfs::sweep51::Label_7abf20);
NFS_BIND_CODE(0x007ac450, nfs::sweep51::NumLaps_Draw);
NFS_DIAGNOSTIC_CODE(0x007ac450, nfs::sweep51::NumLaps_Draw);
NFS_BIND_CODE(0x007ac580, nfs::sweep51::TrackDirection_Draw);
NFS_DIAGNOSTIC_CODE(0x007ac580, nfs::sweep51::TrackDirection_Draw);
NFS_BIND_CODE(0x007bf180, nfs::sweep51::Create_7bf180);
NFS_DIAGNOSTIC_CODE(0x007bf180, nfs::sweep51::Create_7bf180);
NFS_BIND_CODE(0x007a1ef0, nfs::sweep51::Emit_7a1ef0);
NFS_DIAGNOSTIC_CODE(0x007a1ef0, nfs::sweep51::Emit_7a1ef0);
