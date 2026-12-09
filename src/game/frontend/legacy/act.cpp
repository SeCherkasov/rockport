#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/screens/screen_event_post.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/ai/racing/catchup.h"
#include "game/frontend/legacy/class_008b7724.h"
#include "game/frontend/settings/online_match_settings_rows.h"
#include "game/frontend/legacy/class_008b7850.h"
#include "game/frontend/legacy/class_008b788c.h"
#include "game/frontend/legacy/numopponents.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void PublishField_515c00(void* field, unsigned value);
}  // namespace nfs::frontend



// Bodies of EA library unit 04 that have no file of their own yet.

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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

namespace {// 0x007AADE0 -- thiscall, bare `ret`.
using Plain7ab370Fn = void NFS_THISCALL(void* self);
// Vtable slot +0x38 of 0x008B7670 -- thiscall, one stack word.
using Act7abb60Fn = void NFS_THISCALL(void* self, unsigned message);
}  // namespace

// 0x007ABB60, 124 bytes. Steps the player count byte [0x0091CF90]+0x138
// by -1 on 0x9120409E, +1 on 0xB5971BF1; above +0x5C it becomes +0x60,
// below +0x60 it becomes +0x5C (signed). Queues 0x92B703B5 with the first
// word and 0xFF, sets +0x2A and calls its own slots +0x38 (message) and
// +0xC. thiscall, `ret 0x8`.
void NFS_THISCALL Act_7abb60(void* self, unsigned first, unsigned message) {
    auto* const numPlayers = static_cast<::nfs::frontend::OL_NumPlayers*>(self);
    void* const settings = NFS_OBJ(bss_0091CF90, .field_00);
    int delta = 0;
    if (message == 0x9120409eu) {
        delta = -1;
    } else if (message == 0xb5971bf1u) {
        delta = 1;
    }
    int count = At<unsigned char>(settings, 0x138) + delta;
    const int low = numPlayers->field_5c;
    if (count > low) {
        count = numPlayers->field_60;
    }
    if (count < numPlayers->field_60) {
        count = low;
    }
    At<unsigned char>(settings, 0x138) = static_cast<unsigned char>(count);
    PostScreenEvent(
        NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0x92b703b5u),
        reinterpret_cast<const char*>(first), 0xff);
    numPlayers->widget.accepted = 1;
    Slot<Act7abb60Fn>(self, 0x38)(self, message);
    Slot<Plain7ab370Fn>(self, 0xc)(self);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x007AB9B0, 59 bytes. Draw of an options entry: labels the text object
// at +0x30 with 0x70E01038 when the byte +0x173 of the settings at
// 0x0091CF90 is set and 0x417B25E4 otherwise (neg/sbb/and/add at
// 0x007AB9C1), and the one at +0x2C with 0x95684A90, both through
// FEngSetLanguageHash (0x00515C00, cdecl, two words). thiscall, ret.
using SetLabel7ab9b0Fn = void(void* object, unsigned hash);

// 0x007ABE20, 59 bytes. Same shape for the byte +0x142 of the settings at
// 0x0091CF90: 0x417B2604 when set, 0x70DFE5C2 otherwise, and 0xC62E at
// +0x2C (0x00515C00, cdecl, two words). thiscall, ret.
void NFS_THISCALL Draw_7abe20(void* self) {
    auto* const widget = static_cast<::nfs::frontend::Class_008B7724*>(self);
    const bool set =
        At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x142) != 0u;
    ::nfs::Named<SetLabel7ab9b0Fn>(&::nfs::frontend::PublishField_515c00)(widget->field_30,
                                          set ? 0x417b2604u : 0x70dfe5c2u);
    ::nfs::Named<SetLabel7ab9b0Fn>(&::nfs::frontend::PublishField_515c00)(widget->field_2c, 0xc62eu);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x007ABEA0, 116 bytes. Steps the word [0x0091CF90]+0x160: down below
// +0x5C wraps to 6, up above 6 wraps to +0x5C (signed). Queues 0x92B703B5
// with the first word and 0xFF, sets +0x2A, calls its slots +0x38 and +0xC.
// thiscall, `ret 0x8`.
void NFS_THISCALL Act_7abea0(void* self, unsigned first, unsigned message) {
    auto* const widget = static_cast<::nfs::frontend::OL_DisconnectPercentage*>(self);
    void* const settings = NFS_OBJ(bss_0091CF90, .field_00);
    int value = At<int>(settings, 0x160);
    if (message == 0x9120409eu) {
        --value;
        if (value < widget->field_5c) {
            value = 6;
        }
    } else if (message == 0xb5971bf1u) {
        ++value;
        if (value > 6) {
            value = widget->field_5c;
        }
    }
    At<int>(settings, 0x160) = value;
    PostScreenEvent(
        NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0x92b703b5u),
        reinterpret_cast<const char*>(first), 0xff);
    widget->widget.accepted = 1;
    Slot<Act7abb60Fn>(self, 0x38)(self, message);
    Slot<Plain7ab370Fn>(self, 0xc)(self);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
// 0x0056DBE0 -- thiscall, `ret 0x4`: record of the settings by index.
using Record7abfd0Fn = unsigned char* NFS_THISCALL(void* self, int index);
}  // namespace

// 0x007ABFD0, 168 bytes. Steps the opponent count +0x7 of settings record
// 0xB between 1 and 4 - [0x0091CF90]+0x0 (byte), wrapping both ways; in
// mode 3 (+0x18) copies it to +0x4 and queues 0x92B703B5 with the first
// word and 0xFF. Then sets +0x2A and calls the own slots +0x38 and +0xC.
// thiscall, `ret 0x8`.
void NFS_THISCALL Act_7abfd0(void* self, unsigned first, unsigned message) {
    auto* const numOpponents = static_cast<::nfs::frontend::NumOpponents*>(self);
    const int players = At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x0);
    int value = ::nfs::CodeAt<Record7abfd0Fn>(0x0056dbe0u)(
        NFS_OBJ(bss_0091CF90, .field_00), 0xb)[0x7];
    if (message == 0x9120409eu) {
        --value;
        if (value < 1) {
            value = 4 - players;
        }
    } else if (message == 0xb5971bf1u) {
        ++value;
        if (value > 4 - players) {
            value = 1;
        }
    }
    ::nfs::CodeAt<Record7abfd0Fn>(0x0056dbe0u)(NFS_OBJ(bss_0091CF90, .field_00),
                                               0xb)[0x7] =
        static_cast<unsigned char>(value);
    if (At<int>(NFS_OBJ(bss_0091CF90, .field_00), 0x18) == 3) {
        ::nfs::CodeAt<Record7abfd0Fn>(0x0056dbe0u)(
            NFS_OBJ(bss_0091CF90, .field_00), 0xb)[0x4] =
            static_cast<unsigned char>(value);
        PostScreenEvent(
            NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0x92b703b5u),
            reinterpret_cast<const char*>(first), 0xff);
    }
    numOpponents->field_2a = 1;
    Slot<Act7abb60Fn>(self, 0x38)(self, message);
    Slot<Plain7ab370Fn>(self, 0xc)(self);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x007AC080, 57 bytes. Draw of the opponent-count entry: labels +0x2C
// with 0x3384A679 (0x00515C00, cdecl, two words) and prints into +0x30
// the byte +0x7 of record 0xB of the settings at 0x0091CF90 (0x0056DBE0,
// thiscall, ret 0x4) with the format 0x0089D764 (FEPrintf 0x00515D70,
// cdecl, variadic). The +0x30 word is read after the first call.
// thiscall, ret.
using SetLabel7ac080Fn = void(void* object, unsigned hash);
using Record7ac080Fn = unsigned char* NFS_THISCALL(void* self, int index);
using Print7ac080Fn = int (void* object, const char* format, ...);

void NFS_THISCALL Draw_7ac080(void* self) {
    auto* const numOpponents = static_cast<::nfs::frontend::NumOpponents*>(self);
    ::nfs::Named<SetLabel7ac080Fn>(&::nfs::frontend::PublishField_515c00)(numOpponents->field_2c,
                                          0x3384a679u);
    void* const text = numOpponents->field_30;
    const unsigned char* const record = ::nfs::CodeAt<Record7ac080Fn>(0x0056dbe0u)(
        NFS_OBJ(bss_0091CF90, .field_00), 0xb);
    ::nfs::frontend::FEString::Format(
        text, reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)),
        static_cast<int>(record[7]));
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
// Wrapping option byte `offset` of settings record 0xB: 0x9120409E steps
// down (below zero wraps to `top`), 0xB5971BF1 steps up (above `top` wraps
// to zero); then marks +0x2A and calls the own slots +0x38 and +0xC.
template <unsigned offset, int top>
void StepOption7ac0e0(void* self, unsigned message) {
    int value = ::nfs::CodeAt<Record7abfd0Fn>(0x0056dbe0u)(
        NFS_OBJ(bss_0091CF90, .field_00), 0xb)[offset];
    if (message == 0x9120409eu) {
        --value;
        if (value < 0) {
            value = top;
        }
    } else if (message == 0xb5971bf1u) {
        ++value;
        if (value > top) {
            value = 0;
        }
    }
    ::nfs::CodeAt<Record7abfd0Fn>(0x0056dbe0u)(NFS_OBJ(bss_0091CF90, .field_00),
                                               0xb)[offset] =
        static_cast<unsigned char>(value);
    At<unsigned char>(self, 0x2a) = 1;
    Slot<Act7abb60Fn>(self, 0x38)(self, message);
    Slot<Plain7ab370Fn>(self, 0xc)(self);
}
}  // namespace

// 0x007AC0E0, 101 bytes. Steps the AI skill +0x8 of settings record 0xB
// through 0..2, wrapping. The first stack word is unused. thiscall,
// `ret 0x8`.
void NFS_THISCALL Act_7ac0e0(void* self, unsigned /*first*/,
                             unsigned message) {
    StepOption7ac0e0<0x8, 2>(self, message);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x007AC1D0, 87 bytes. Message handler: for 0x9120409E and 0xB5971BF1
// flips the flag byte +0xB of record 0xB of the object at 0x0091CF90
// (0x0056DBE0, thiscall, ret 0x4; sete at 0x007AC203), then sets +0x2A and
// calls slot +0x38 with the message (0x00574670, ret 0x4) and slot +0xC
// (0x00589390, ret). The first argument is not read. thiscall, ret 0x8.
using Record7ac1d0Fn = unsigned char* NFS_THISCALL(void* self, int index);
using Handle7ac1d0Fn = void NFS_THISCALL(void* self, unsigned message);
using Refresh7ac1d0Fn = void NFS_THISCALL(void* self);

void NFS_THISCALL Act_7ac1d0(void* self, int, unsigned message) {
    if (message == 0x9120409eu || message == 0xb5971bf1u) {
        const bool clear =
            ::nfs::CodeAt<Record7ac1d0Fn>(0x0056dbe0u)(
                NFS_OBJ(bss_0091CF90, .field_00), 0xb)[0xb] == 0u;
        ::nfs::CodeAt<Record7ac1d0Fn>(0x0056dbe0u)(NFS_OBJ(bss_0091CF90, .field_00),
                                             0xb)[0xb] = clear ? 1u : 0u;
    }
    static_cast<::nfs::ai::CatchUp*>(self)->field_2a = 1u;
    Slot<Handle7ac1d0Fn>(self, 0x38)(self, message);
    Slot<Refresh7ac1d0Fn>(self, 0xc)(self);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x007AC2A0, 101 bytes. Steps the traffic level +0xA of settings record
// 0xB through 0..3, wrapping. The first stack word is unused. thiscall,
// `ret 0x8`.
void NFS_THISCALL Act_7ac2a0(void* self, unsigned /*first*/,
                             unsigned message) {
    StepOption7ac0e0<0xa, 3>(self, message);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x007AC310, 92 bytes, slot 123 of 0x008B7670. Labels a row from the
// byte +0xA of the entry 0xB of [0x0091CF90] (0x0056DBE0, thiscall,
// `ret 0x4`): the jump table 0x007AC36C maps 0..3 to 0x8CDC3937,
// 0x73C615A3, 0xA2CCA838, 0x61D1C5A5 and anything else to 0. The node at
// +0x30 gets that text hash, the node at +0x2C gets 0xEB9DFC09
// (0x00515C00, cdecl, two words). Thiscall, `ret`.
using Label7ac310EntryFn = void* NFS_THISCALL(void* self, int index);
using Label7ac310HashFn = void(void* node, unsigned hash);

void NFS_THISCALL Label_7ac310(void* self) {
    auto* const widget = static_cast<::nfs::frontend::Class_008B7850*>(self);
    void* const entry = ::nfs::CodeAt<Label7ac310EntryFn>(0x0056dbe0u)(
        NFS_OBJ(bss_0091CF90, .field_00), 0xb);
    unsigned hash = 0;
    switch (At<unsigned char>(entry, 0xa)) {
    case 0:
        hash = 0x8cdc3937u;
        break;
    case 1:
        hash = 0x73c615a3u;
        break;
    case 2:
        hash = 0xa2cca838u;
        break;
    case 3:
        hash = 0x61d1c5a5u;
        break;
    default:
        break;
    }
    ::nfs::Named<Label7ac310HashFn>(&::nfs::frontend::PublishField_515c00)(widget->field_30, hash);
    ::nfs::Named<Label7ac310HashFn>(&::nfs::frontend::PublishField_515c00)(widget->field_2c,
                                                 0xeb9dfc09u);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
// Flag bits 3 and 6 of [0x0091CF90]+0x12C: the race comes from the event
// (fields +0x190.. of the settings) rather than from settings record 0xB.
bool FromEvent7ac3a0(void* settings) {
    const unsigned flags = At<unsigned>(settings, 0x12c);
    return ((flags >> 3) & 1) != 0 || ((flags >> 6) & 1) != 0;
}
}  // namespace

// 0x007AC3A0, 174 bytes. Steps the lap count through 1..8, wrapping both
// ways: the byte +0x190 of [0x0091CF90] under flag bits 3/6 of +0x12C, else
// +0x4 of settings record 0xB. Then sets +0x2A and calls the own slots
// +0x38 (message) and +0xC. The first stack word is unused. thiscall,
// `ret 0x8`.
void NFS_THISCALL Act_7ac3a0(void* self, unsigned /*first*/,
                             unsigned message) {
    int value;
    if (!FromEvent7ac3a0(NFS_OBJ(bss_0091CF90, .field_00))) {
        value = ::nfs::CodeAt<Record7abfd0Fn>(0x0056dbe0u)(
            NFS_OBJ(bss_0091CF90, .field_00), 0xb)[0x4];
    } else {
        value = At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x190);
    }
    if (message == 0x9120409eu) {
        --value;
        if (value < 1) {
            value = 8;
        }
    } else if (message == 0xb5971bf1u) {
        ++value;
        if (value > 8) {
            value = 1;
        }
    }
    void* const settings = NFS_OBJ(bss_0091CF90, .field_00);
    if (!FromEvent7ac3a0(settings)) {
        ::nfs::CodeAt<Record7abfd0Fn>(0x0056dbe0u)(settings, 0xb)[0x4] =
            static_cast<unsigned char>(value);
    } else {
        At<unsigned char>(settings, 0x190) = static_cast<unsigned char>(value);
    }
    static_cast<::nfs::frontend::Class_008B788C*>(self)->field_2a = 1;
    Slot<Act7abb60Fn>(self, 0x38)(self, message);
    Slot<Plain7ab370Fn>(self, 0xc)(self);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007abb60, nfs::frontend::Act_7abb60);
NFS_DIAGNOSTIC_CODE(0x007abb60, nfs::frontend::Act_7abb60);
NFS_BIND_CODE(0x007abe20, nfs::frontend::Draw_7abe20);
NFS_DIAGNOSTIC_CODE(0x007abe20, nfs::frontend::Draw_7abe20);
NFS_BIND_CODE(0x007abea0, nfs::frontend::Act_7abea0);
NFS_DIAGNOSTIC_CODE(0x007abea0, nfs::frontend::Act_7abea0);
NFS_BIND_CODE(0x007abfd0, nfs::frontend::Act_7abfd0);
NFS_DIAGNOSTIC_CODE(0x007abfd0, nfs::frontend::Act_7abfd0);
NFS_BIND_CODE(0x007ac080, nfs::frontend::Draw_7ac080);
NFS_DIAGNOSTIC_CODE(0x007ac080, nfs::frontend::Draw_7ac080);
NFS_BIND_CODE(0x007ac0e0, nfs::frontend::Act_7ac0e0);
NFS_DIAGNOSTIC_CODE(0x007ac0e0, nfs::frontend::Act_7ac0e0);
NFS_BIND_CODE(0x007ac1d0, nfs::frontend::Act_7ac1d0);
NFS_DIAGNOSTIC_CODE(0x007ac1d0, nfs::frontend::Act_7ac1d0);
NFS_BIND_CODE(0x007ac2a0, nfs::frontend::Act_7ac2a0);
NFS_DIAGNOSTIC_CODE(0x007ac2a0, nfs::frontend::Act_7ac2a0);
NFS_BIND_CODE(0x007ac310, nfs::frontend::Label_7ac310);
NFS_DIAGNOSTIC_CODE(0x007ac310, nfs::frontend::Label_7ac310);
NFS_BIND_CODE(0x007ac3a0, nfs::frontend::Act_7ac3a0);
NFS_DIAGNOSTIC_CODE(0x007ac3a0, nfs::frontend::Act_7ac3a0);
