#include "game/frontend/widgets/feobject.h"
#include "game/frontend/messages/femessageresponse.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/packages/fepackage.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool NFS_THISCALL PushText(void* self, const char* text);
void NFS_THISCALL ClearSlots_5b0d40(void* self);
void NFS_THISCALL Remember_5b0c90(void* self, void* key, void* value);
void* NFS_THISCALL Recall_5b0cf0(void* self, void* key);
}  // namespace nfs::frontend



// 0x005BBC00, 952 bytes, thiscall, `ret 0x10` -- `this` in ecx (`mov ebx,ecx`
// at 0x005BBC0C) and four words on the stack: the command block, its owner,
// the widget the commands act on, and one extra word that the posting cases
// pass through untouched.
//
// The block is a counted table: the count at +0x10 and the entries at +0x14,
// twelve bytes each, walked as `lea esi,[edx+eax*4]` over `eax = index*3` at
// 0x005BBC29. Each entry is a code and two words, and the whole body is one
// `switch` over the code, run once per entry.
//
// The original spells the dispatch as a comparison tree with two jump tables
// inside it. Read out of the image they are
//
//   0x005BBFB8, codes 0x102..0x107 -> 0x005BBD79, 0x005BBDA3, 0x005BBDF0,
//                                     0x005BBE0F, 0x005BBE20, 0x005BBE31
//   0x005BBFD0, codes 0x200..0x204 -> 0x005BBE75, 0x005BBE8B, 0x005BBEA1,
//                                     0x005BBEE1, 0x005BBECD
//
// where 0x104's target is the loop's own tail, that is: no work at all.
//
// Two of the cases are worth reading twice. 0x300 walks on when the widget's
// key MATCHES the entry's and acts when it differs (`je` at 0x005BBF6D);
// 0x301 is the mirror, acting only on a match (`jne` at 0x005BBF9F), and 0x500
// shares 0x301's tail without the comparison at all -- the `cmp eax,0x500` at
// 0x005BBF8B is what the `jne` below it reads. Both write their answer back
// over the loop counter, so a command can move the walk.
//
// Nothing is answered: the loop's exits leave in eax whatever the last call
// left, and the three callers read none of it.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}


// 0x005B1360: the entry of a screen carrying the key. thiscall, `ret 0x4`.
// Replaced by nfs::frontend::FindEntryByKey, hence CodeAt.
using EntryFn = void* NFS_THISCALL(void* self, const void* key);

// 0x005B7DC0: give the owner its description entry. thiscall, `ret 0x4`.
// Replaced by nfs::frontend::SetDescription_5b7dc0, hence CodeAt.
using DescribeFn = void NFS_THISCALL(void* self, void* description);

// 0x005B0C90 and 0x005B0CF0: the renderer's small key/value memory.
// thiscall, `ret 0x8` and `ret 0x4`. Replaced by
// nfs::frontend::Remember_5b0c90 and Recall_5b0cf0, hence CodeAt.
using RememberFn = void NFS_THISCALL(void* self, void* key, void* value);
using RecallFn = void* NFS_THISCALL(void* self, void* key);

// 0x005B7BB0: push the held text out. thiscall, `ret 0x4`. Replaced by
// nfs::frontend::PushText, hence CodeAt.
using PushFn = bool NFS_THISCALL(void* self, const char* text);

// 0x005B0D40: clear all sixteen slots. thiscall, bare `ret`. Replaced by
// nfs::frontend::ClearSlots_5b0d40, hence CodeAt.
using ClearFn = void NFS_THISCALL(void* self);


}  // namespace

void NFS_THISCALL ApplyTextCommands_5bbc00(void* self, void* block, void* owner,
                                           void* widget, int extra) {
    const unsigned count = At<unsigned>(block, 0x10);
    unsigned index = 0u;
    // 0x005BBC1A: `jbe`, so an empty block does nothing at all.
    if (count == 0u) {
        return;
    }

    do {
        unsigned* const entry =
            reinterpret_cast<unsigned*>(At<unsigned char*>(block, 0x14) +
                                        index * 12u);
        const unsigned code = entry[0];

        switch (code) {
            case 0x0u: {
                // 0x005BBC9B: hand the owner the entry carrying the key.
                if (owner == nullptr) {
                    break;
                }
                void* const found = static_cast<::nfs::frontend::FEObject*>(owner)->FindScript(reinterpret_cast<const void*>(entry[1]));
                if (found == nullptr) {
                    break;
                }
                static_cast<::nfs::frontend::FEObject*>(owner)->SetCurrentScript(found);
                At<unsigned>(found, 0x10) = 0u;
                break;
            }
            case 0x1u: {
                // 0x005BBC6A: the third word is a widget key unless it is one
                // of the two reserved values, which go through as they are.
                int target = static_cast<int>(entry[2]);
                if (target != -4 && target != -1) {
                    target = static_cast<int>(reinterpret_cast<unsigned>(
                        FEPackage::FindObjectByGuid(
                            static_cast<FEPackage*>(widget), static_cast<unsigned>(target))));
                }
                static_cast<FEngine*>(self)->QueueMessage(
                    reinterpret_cast<void*>(entry[1]), owner, widget,
                    reinterpret_cast<void*>(static_cast<unsigned>(target)),
                    reinterpret_cast<void*>(static_cast<unsigned>(extra)));
                break;
            }
            case 0x2u:
                // 0x005BBCD2
                static_cast<FEngine*>(self)->QueueMessage(
                    reinterpret_cast<void*>(entry[1]), owner, widget,
                    reinterpret_cast<void*>(0xffffffffu),
                    reinterpret_cast<void*>(static_cast<unsigned>(extra)));
                break;
            case 0x3u:
                // 0x005BBD34
                static_cast<FEngine*>(self)->QueueMessage(
                    reinterpret_cast<void*>(entry[1]), owner, widget,
                    reinterpret_cast<void*>(0xfffffffbu),
                    reinterpret_cast<void*>(static_cast<unsigned>(extra)));
                break;
            case 0x100u: {
                // 0x005BBCFF: attach the widget the key names. A key of zero
                // detaches; a key that names nothing leaves everything alone.
                const unsigned key = entry[1];
                void* found = nullptr;
                if (key != 0u) {
                    found = FEPackage::FindObjectByGuid(
                        static_cast<FEPackage*>(widget), key);
                }
                if (found == nullptr && key != 0u) {
                    break;  // 0x005BBD17
                }
                FEPackage::SetAttachedObject(static_cast<FEPackage*>(widget),
                    static_cast<FEObject*>(found), static_cast<unsigned char>(found != nullptr));
                break;
            }
            case 0x101u:
                // 0x005BBD51
                if (widget == nullptr) {
                    break;
                }
                At<unsigned char>(widget, 0x28) =
                    static_cast<unsigned char>(entry[1] == 1u);
                break;
            case 0x102u: {
                // 0x005BBD79: remember the widget under its own key, with the
                // value taken from its +0x8C record when it has one.
                void* const record = At<void*>(widget, 0x8c);
                void* const value =
                    record != nullptr ? At<void*>(record, 0xc) : nullptr;
                ::nfs::Named<RememberFn>(&::nfs::frontend::Remember_5b0c90)(
                    self, At<void*>(widget, 0x10), value);
                break;
            }
            case 0x103u: {
                // 0x005BBDA3: attach whatever the memory names, falling back
                // to the entry's own key.
                void* attach = nullptr;
                void* const remembered = ::nfs::Named<RecallFn>(&::nfs::frontend::Recall_5b0cf0)(
                    self, At<void*>(widget, 0x10));
                if (remembered != nullptr) {
                    attach = FEPackage::FindObjectByGuid(
                        static_cast<FEPackage*>(widget), reinterpret_cast<unsigned>(remembered));
                }
                if (attach == nullptr) {
                    if (entry[1] != 0u) {
                        attach = FEPackage::FindObjectByGuid(
                            static_cast<FEPackage*>(widget), entry[1]);
                    }
                    if (attach == nullptr && entry[1] != 0u) {
                        break;  // 0x005BBDDC
                    }
                }
                FEPackage::SetAttachedObject(static_cast<FEPackage*>(widget),
                    static_cast<FEObject*>(attach), static_cast<unsigned char>(attach != nullptr));
                break;
            }
            case 0x104u:
                // 0x005BBDF0 through the table: no work.
                break;
            case 0x105u:
                static_cast<FEngine*>(self)->QueuePackageBits(
                    static_cast<FEPackage*>(widget), 1, extra);
                break;
            case 0x106u:
                static_cast<FEngine*>(self)->QueuePackageBits(
                    static_cast<FEPackage*>(widget), 1, 0xff);
                break;
            case 0x107u:
                static_cast<FEngine*>(self)->QueuePackageBits(
                    static_cast<FEPackage*>(widget), 0, extra);
                break;
            case 0x108u:
                static_cast<FEngine*>(self)->QueuePackageBits(
                    static_cast<FEPackage*>(widget), 0, 0xff);
                break;
            case 0x200u:
                static_cast<FEngine*>(self)->QueuePackageCommand(
                    3, At<unsigned>(widget, 0x20), entry[1]);
                break;
            case 0x201u:
                static_cast<FEngine*>(self)->QueuePackageCommand(
                    2, At<unsigned>(widget, 0x20), entry[1]);
                break;
            case 0x202u:
                // 0x005BBEA1: one styling change per bit of the extra word.
                for (unsigned bit = 0u; bit < 8u; ++bit) {
                    const unsigned mask = 1u << bit;
                    if ((static_cast<unsigned>(extra) & mask) != 0u) {
                        static_cast<FEngine*>(self)->QueuePackageCommand(
                            2, mask, entry[1]);
                    }
                }
                break;
            case 0x203u:
                static_cast<FEngine*>(self)->QueuePackageCommand(
                    1, 0u, 0u);
                break;
            case 0x204u:
                static_cast<FEngine*>(self)->QueuePackageCommand(
                    2, 0u, entry[1]);
                break;
            case 0x2c0u:
                ::nfs::Named<PushFn>(&::nfs::frontend::PushText)(self,
                                                   At<const char*>(widget, 0xc));
                break;
            case 0x2c1u: {
                // 0x005BBF26: pop one slot of the run at +0x4148 and style
                // with what it holds.
                const unsigned held = At<unsigned>(self, 0x4144);
                if (held == 0u) {
                    break;
                }
                const unsigned left = held - 1u;
                At<unsigned>(self, 0x4144) = left;
                const unsigned slot =
                    reinterpret_cast<unsigned>(self) + (left << 8) + 0x4148u;
                if (slot == 0u) {
                    break;
                }
                static_cast<FEngine*>(self)->QueuePackageCommand(
                    3, At<unsigned>(widget, 0x20), slot);
                break;
            }
            case 0x2c2u:
                ::nfs::Named<ClearFn>(&::nfs::frontend::ClearSlots_5b0d40)(self);
                break;
            case 0x300u:
                // 0x005BBF60: act only when the owner's current key differs.
                if (At<unsigned>(At<void*>(owner, 0x54), 0x30) == entry[1]) {
                    break;
                }
                index = static_cast<const FEMessageResponse*>(block)->FindClosingResponse(index);
                break;
            case 0x301u:
                // 0x005BBF92: the mirror of 0x300.
                if (At<unsigned>(At<void*>(owner, 0x54), 0x30) != entry[1]) {
                    break;
                }
                index = static_cast<const FEMessageResponse*>(block)->FindClosingResponse(index);
                break;
            case 0x500u:
                // 0x005BBF8B: the same tail with no comparison of its own.
                index = static_cast<const FEMessageResponse*>(block)->FindClosingResponse(index);
                break;
            default:
                break;
        }

        ++index;
    } while (index < count);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bbc00, nfs::frontend::ApplyTextCommands_5bbc00);
NFS_DIAGNOSTIC_CODE(0x005bbc00, nfs::frontend::ApplyTextCommands_5bbc00);
