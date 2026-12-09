#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/race/pursuit_data.h"
#include "game/frontend/language/package_text.h"
#include "game/race/infractions/infraction_tracker.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/festring.h"
#include "game/world/streaming/track_streamer_loading.h"
#include "game/file/archives/streamed_texture_bindings.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/messages/genericmessage.h"
#include "game/frontend/legacy/infractions.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool CurrentChildHasKey_524a10(const char* screen, const void* key, const void* childKey);
void SelectChildByKey_524920(const char* screen, const void* key, const void* childKey, char alsoClear);
void SetField24_515b90(void* object, unsigned value);
}  // namespace nfs::frontend
namespace nfs::str {
char* CopyBounded(char* dst, const char* src, int size);
}  // namespace nfs::str


namespace nfs::leaf {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::leaf

namespace nfs::frontend {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00568030, 328 bytes: slot 7 of the table at 0x008A2070. thiscall,
// `ret 0x18`: text, a byte that asks for a script check, the script of the
// text object, a texture hash, the script of the icon object and the
// priority. Answers 1, or 0 when the priority is below the one held (+0x14).
//
// The package at -0x20 gets script 0x001744B3 on 0xE0BA07EC unless it has
// it. The priority, the text script (+0x5C), the flag (+0x60) are kept and
// +0x18 cleared. A text is copied into +0x1C (64 bytes), its object at +0x8
// takes the script -- only when it does not have it yet if the flag is set --
// and the package prints it into 0x32A7A521. With both an icon script and a
// texture, the icon at +0x10 takes the script the same way and the texture;
// otherwise it gets script 0x0016A259 unless it has it.
unsigned char NFS_THISCALL Show_568030(void* self, const char* text,
                                       unsigned char check, unsigned script,
                                       unsigned texture, unsigned icon,
                                       int priority) {
    auto* const genericmessage = static_cast<::nfs::frontend::GenericMessage*>(self);
    using HasChildFn = bool(const char* screen, const void* key,
                            const void* child);
    using SetChildFn = void(const char* screen, const void* key,
                            const void* child, char clear);
    using MatchesFn = bool(const void* object, const void* expected);
    using PrintFn = int (const char* screen, unsigned field,
                         const char* format, ...);
    using TextureFn = void(void* object, unsigned value);
    using CopyFn = char*(char* dst, const char* src, int size);
    if (priority < genericmessage->field_14)
        return 0;
    unsigned char* const at = static_cast<unsigned char*>(self);
    // `self` is the part at +0x30 of the GenericMessage.
    auto* const message = reinterpret_cast<GenericMessage*>(at - 0x30);
    const char* const screen = At<const char*>(at - 0x20, 0x0);
    const void* const key = reinterpret_cast<const void*>(0xe0ba07ecu);
    const void* const child = reinterpret_cast<const void*>(0x001744b3u);
    if (!::nfs::Named<HasChildFn>(&::nfs::frontend::CurrentChildHasKey_524a10)(screen, key, child))
        ::nfs::Named<SetChildFn>(&::nfs::frontend::SelectChildByKey_524920)(
            At<const char*>(at - 0x20, 0x0), key, child, 1);
    genericmessage->field_14 = priority;
    genericmessage->field_5c = script;
    message->field_48 = 0u;
    message->field_90 = check;
    if (text != nullptr) {
        char* const kept = reinterpret_cast<char*>(at + 0x1c);
        ::nfs::Named<CopyFn>(&::nfs::str::CopyBounded)(kept, text, 0x40);
        if (script != 0u) {
            const void* const wanted = reinterpret_cast<const void*>(script);
            if (message->field_90 == 0 ||
                !::nfs::CodeAt<MatchesFn>(0x00514da0u)(message->field_38,
                                                       wanted))
                ::nfs::frontend::FEObject::SelectScriptByHash(
                    reinterpret_cast<::nfs::frontend::FEObject*>(message->field_38), reinterpret_cast<unsigned>(wanted), 1);
        }
        ::nfs::frontend::FormatPackageText(
            At<const char*>(at - 0x20, 0x0), 0x32a7a521u,
            reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), kept);
    }
    if (icon != 0u && texture != 0u) {
        const void* const wanted = reinterpret_cast<const void*>(icon);
        if (message->field_90 == 0 ||
            !::nfs::CodeAt<MatchesFn>(0x00514da0u)(message->field_40,
                                                   wanted))
            ::nfs::frontend::FEObject::SelectScriptByHash(
                reinterpret_cast<::nfs::frontend::FEObject*>(message->field_40), reinterpret_cast<unsigned>(wanted), 1);
        ::nfs::Named<TextureFn>(&::nfs::frontend::SetField24_515b90)(message->field_40, texture);
        return 1;
    }
    const void* const idle = reinterpret_cast<const void*>(0x0016a259u);
    if (!::nfs::CodeAt<MatchesFn>(0x00514da0u)(message->field_40, idle))
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(message->field_40), reinterpret_cast<unsigned>(idle), 1);
    return 1;
}
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00569ac0, 145 bytes. Finds the first of four screen objects at +0xc
// whose script 0x16a259 is set, switches it to script 0x5079c8f8 and
// formats the argument into it (format 0x8941f8, owner at this-0x20); then
// switches +0x8 likewise and prints the infraction count into +0x1c.
// Thiscall, ret 0x4.
void NFS_THISCALL Update_569ac0(void* self, int value) {
    // `self` is the part at +0x30: this body stands only in the table
    // 0x008A2684, which the constructor at 0x005A1380 plants at +0x30.
    auto* const infractions = reinterpret_cast<::nfs::frontend::Infractions*>(
        static_cast<unsigned char*>(self) - 0x30);
    using IsScriptSetFn = unsigned char(void*, unsigned);
    using FormatIntoFn = int (void*, void*, const char*, ...);
    using CountFn = int NFS_THISCALL(void*);
    using PrintFn = void(void*, const char*, ...);
    for (unsigned i = 0; i < 4; ++i) {
        void* const item = At<void*>(self, 0xc + i * 4);
        if (::nfs::CodeAt<IsScriptSetFn>(0x00514da0u)(item, 0x16a259u) == 0) {
            continue;
        }
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(item), 0x5079c8f8u, 1);
        void* const owner =
            *reinterpret_cast<void**>(static_cast<char*>(self) - 0x20);
        FormatObjectText(
            owner, At<void*>(self, 0xc + i * 4),
            reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), value);
        break;
    }
    ::nfs::frontend::FEObject::SelectScriptByHash(
        reinterpret_cast<::nfs::frontend::FEObject*>(infractions->field_38), 0x5079c8f8u, 1);
    const int count =
        race::InfractionTracker::Current()->CountKinds();
    ::nfs::frontend::FEString::Format(
        infractions->field_4c, reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)),
        count);
}
namespace {

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x0056a440, 179 bytes. Snapshots a racer: byte +0 is set when the racer
// exists and slot +0x2c answers zero; the float and five words from slots
// +0x18, +0x94, +0x98, +0xb8, +0xa4, +0xe0 follow when it exists; +0x1c and
// +0x20 take slots +0x40/+0x44 of the second object when positive; +0x24
// takes the third argument when not negative. Thiscall, ret 0xc.
void NFS_THISCALL Snapshot_56a440(void* self, void* racer, void* stats,
                                  int place) {
    auto& data = *static_cast<PursuitData*>(self);
    using AnswerFn = unsigned char NFS_THISCALL(void*);
    using FloatFn = float NFS_THISCALL(void*);
    using WordFn = unsigned NFS_THISCALL(void*);
    using IntFn = int NFS_THISCALL(void*);
    data.inPursuit =
        (racer != nullptr && Slot<AnswerFn>(racer, 0x2c)(racer) == 0) ? 1
                                                                        : 0;
    if (racer != nullptr) {
        data.duration = Slot<FloatFn>(racer, 0x18)(racer);
        data.damagedPoliceVehicles = Slot<WordFn>(racer, 0x94)(racer);
        data.immobilizedPoliceVehicles = Slot<WordFn>(racer, 0x98)(racer);
        data.spikeStripsDodged = Slot<WordFn>(racer, 0xb8)(racer);
        data.roadblocksDodged = Slot<WordFn>(racer, 0xa4)(racer);
        data.costToState = Slot<WordFn>(racer, 0xe0)(racer);
    }
    if (stats != nullptr) {
        if (Slot<IntFn>(stats, 0x40)(stats) > 0) {
            data.field_1c = Slot<IntFn>(stats, 0x40)(stats);
        }
        if (Slot<IntFn>(stats, 0x44)(stats) > 0) {
            data.field_20 = Slot<IntFn>(stats, 0x44)(stats);
        }
    }
    if (place >= 0) {
        data.pendingSafeHouseNotice = place;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00568030, nfs::frontend::Show_568030);
NFS_DIAGNOSTIC_CODE(0x00568030, nfs::frontend::Show_568030);
NFS_BIND_CODE(0x00569ac0, nfs::frontend::Update_569ac0);
NFS_DIAGNOSTIC_CODE(0x00569ac0, nfs::frontend::Update_569ac0);
NFS_BIND_CODE(0x0056a440, nfs::frontend::Snapshot_56a440);
NFS_DIAGNOSTIC_CODE(0x0056a440, nfs::frontend::Snapshot_56a440);
