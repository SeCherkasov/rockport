#include "game/frontend/widgets/fe_group.h"
#include "game/string/string.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/feobject.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/frontend/text/fekeyboard.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* NFS_THISCALL feDialogConfig_feDialogConfig(void* self);;
using feDialogConfig_feDialogConfigFn = void* NFS_THISCALL(void* self);;

using DialogInterface_ShowDialogFn = void*(void* descriptor);;
}  // namespace nfs::frontend

namespace nfs::sweep13 {
}  // namespace nfs::sweep13

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
char* CopyN(char* dst, const char* src, unsigned count);
}  // namespace nfs::str
namespace nfs::sweep13 {
}  // namespace nfs::sweep13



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
using FillPairFn = bool(void*, void*, unsigned*);
using ReportInitFn = void* NFS_THISCALL (void*);
using FormatFn = int(char*, const char*, void*);
using SubmitReportFn = void* (void*);
using LabelFn = unsigned(unsigned);
using TextFn = unsigned(unsigned);
using PostThreeFn = int (void*, unsigned, unsigned);
using PostFiveFn = int (void*, unsigned, unsigned, void*, void*);
using CopyTextFn = char*(char*, const char*);
using NameFn = const char*();
using ReaderFn = void*(void*, void*);
using SnapshotFn = const void* NFS_THISCALL(void*, void*, void*);
using PickTrackFn = void* NFS_THISCALL(void*, void*);
using JoinFn = unsigned(unsigned, void*);
using FormatTwoFn = int(void*, unsigned);
using FormatThreeFn = int(void*, unsigned, unsigned);
using ShutWorldFn = void NFS_THISCALL(void*);
using RootFn = void*();
using CopyCappedFn = char*(char*, const char*, unsigned);

}  // namespace

// ---------------------------------------------------------------------------
// 0x005B1BE0, 252 bytes, thiscall with one stack word and `ret 0x4`.
//
// Appends a node to the log at this+0xAC, whose length lives at this+0xB0 and
// whose records are sixteen bytes wide. Before the record is written the chain
// off this+0x4C is walked for an entry that agrees with the node's +0x10, and
// the matching entry contributes a pair of words into the same record at +0x04
// and +0x08.
//
// The chain has two kinds of entry and the walk treats them differently. Kind
// five asks 0x005AE890 first, and only if that answers nothing does it fall
// back to comparing +0x10 directly; every other kind compares +0x10 and
// nothing else. Both then hand the entry to 0x005B1B60, which fills the pair;
// the original clears the pair before the call, so a helper that writes only
// one of the two still leaves a known value in the other.
//
// The two kinds also differ in what a hit means. A hit on kind five stops the
// walk outright -- the original jumps straight to the tail -- while a hit on
// any other kind leaves the loop through a separate block. A miss on either
// follows +0x04 to the next entry.
void NFS_THISCALL AppendTracedNode_5b1be0(void* self, void* node) {
    if (node == nullptr) {
        return;
    }

    void* entry = At<void*>(self, 0x4c);
    void* const key = At<void*>(node, 0x10);

    while (entry != nullptr) {
        unsigned pair[2] = {0u, 0u};

        if (At<int>(entry, 0x18) == 5) {
            const bool named =
                static_cast<FEGroup*>(entry)->FindDescendant(
                    reinterpret_cast<unsigned>(key)) != nullptr;
            if (named || key == At<void*>(entry, 0x10)) {
                if (::nfs::CodeAt<FillPairFn>(0x005b1b60u)(key, entry, pair)) {
                    unsigned char* const record =
                        &At<unsigned char>(At<void*>(self, 0xac),
                                           At<unsigned>(self, 0xb0) * 0x10);
                    At<unsigned>(record, 0x4) = pair[0];
                    At<unsigned>(record, 0x8) = pair[1];
                    break;
                }
            }
        } else if (key == At<void*>(entry, 0x10)) {
            if (::nfs::CodeAt<FillPairFn>(0x005b1b60u)(key, entry, pair)) {
                unsigned char* const record =
                    &At<unsigned char>(At<void*>(self, 0xac),
                                       At<unsigned>(self, 0xb0) * 0x10);
                At<unsigned>(record, 0x4) = pair[0];
                At<unsigned>(record, 0x8) = pair[1];
                break;
            }
        }

        entry = At<void*>(entry, 0x4);
    }

    At<void*>(At<void*>(self, 0xac), At<unsigned>(self, 0xb0) * 0x10) = node;
    At<unsigned>(self, 0xb0) = At<unsigned>(self, 0xb0) + 1u;
}

// ---------------------------------------------------------------------------
// 0x00598E60 and 0x00598760, 230 and 184 bytes, cdecl with a bare `ret`.
//
// Both build the same 0x240-byte report on their own stack, format its text
// into the front of it with bVSPrintf and hand the whole thing to 0x005983C0.
// The layout past the text is the same in both, which is what says they are
// one structure and not two:
//
//   +0x200 tag        +0x214 .. +0x220  four more words and a fifth at +0x21C
//   +0x224, +0x228    the caller's first two words
//   +0x22C kind       +0x230 a byte flag, one in both
//
// The wide one takes every field as an argument; the narrow one fills the same
// slots with five constants -- 0x417B2601, 0x34DC1BEC, 0x1A294DAD, 0x1FAB5998
// and 0xB4EDEB6D -- and writes kind two where the wide one writes three. The
// report is built by 0x0056C5E0 before anything is written into it, so the
// slots the narrow form leaves alone are whatever that left there.
//
// The original never cleans up after bVSPrintf: it leaves the three words on
// the stack and takes them off at the end together with the frame, in one
// `add esp,0x250`. That is a shape of its own and nothing we can write in C++;
// the arguments and the writes are what matter, and both are the same.
void BuildWideReport_598e60(unsigned first, unsigned second, unsigned tag,
                            unsigned third, unsigned fourth, unsigned fifth,
                            unsigned sixth, unsigned seventh, unsigned eighth,
                            unsigned ninth, unsigned tenth, const char* format,
                            void* arguments) {
    unsigned char report[0x240];
    ::nfs::Named<::nfs::frontend::feDialogConfig_feDialogConfigFn>(&::nfs::frontend::feDialogConfig_feDialogConfig)(report);
    ::nfs::Named<FormatFn>(&::nfs::str::VSPrintf)(reinterpret_cast<char*>(report), format,
                                  arguments);

    At<unsigned>(report, 0x200) = tag;
    At<unsigned>(report, 0x204) = third;
    At<unsigned>(report, 0x208) = sixth;
    At<unsigned>(report, 0x20c) = fourth;
    At<unsigned>(report, 0x210) = seventh;
    At<unsigned>(report, 0x214) = fifth;
    At<unsigned>(report, 0x218) = eighth;
    At<unsigned>(report, 0x21c) = ninth;
    At<unsigned>(report, 0x220) = tenth;
    At<unsigned>(report, 0x224) = first;
    At<unsigned>(report, 0x228) = second;
    At<unsigned>(report, 0x22c) = 3u;
    At<unsigned char>(report, 0x230) = 1u;

    ::nfs::frontend::OwnedDialogSession::ShowAs<::nfs::frontend::DialogInterface_ShowDialogFn>(report);
}

void BuildTaggedReport_598760(unsigned first, unsigned second, unsigned tag,
                              const char* format, void* arguments) {
    unsigned char report[0x240];
    ::nfs::Named<::nfs::frontend::feDialogConfig_feDialogConfigFn>(&::nfs::frontend::feDialogConfig_feDialogConfig)(report);
    ::nfs::Named<FormatFn>(&::nfs::str::VSPrintf)(reinterpret_cast<char*>(report), format,
                                  arguments);

    At<unsigned>(report, 0x200) = tag;
    At<unsigned>(report, 0x220) = 1u;
    At<unsigned char>(report, 0x230) = 1u;

    At<unsigned>(report, 0x204) = 0x417b2601u;
    At<unsigned>(report, 0x208) = 0x34dc1becu;
    At<unsigned>(report, 0x20c) = 0x1a294dadu;
    At<unsigned>(report, 0x210) = 0x1fab5998u;
    At<unsigned>(report, 0x21c) = 0xb4edeb6du;
    At<unsigned>(report, 0x224) = first;
    At<unsigned>(report, 0x228) = second;
    At<unsigned>(report, 0x22c) = 2u;

    ::nfs::frontend::OwnedDialogSession::ShowAs<::nfs::frontend::DialogInterface_ShowDialogFn>(report);
}

// 0x00598C90, 255 bytes, cdecl with ten words and a bare `ret`: the third
// report of the family, whose text is not formatted but looked up. The last
// word is a string hash (0x0056BB80, the key in edx; 0x9BB9CCC3 stands in when
// it is missing), copied into a scratch buffer and from there into the front
// of the report, 0x200 bytes each time. The tag is five and the kind two, as
// in the narrow form; the other seven words go where the wide form puts its
// arguments, and +0x23C takes the ninth. The second copy's three words stay on
// the stack to the end, as bVSPrintf's do in the other two.
using FindTextFn = const char* NFS_REGPARM3(unsigned unused_eax,
                                            unsigned key);

void BuildLookedUpReport_598c90(unsigned first, unsigned second,
                                unsigned third, unsigned fourth,
                                unsigned fifth, unsigned sixth,
                                unsigned seventh, unsigned eighth,
                                unsigned ninth, unsigned key) {
    unsigned char report[0x240];
    char scratch[0x200];
    const char* text = ::nfs::CodeAt<FindTextFn>(0x0056bb80u)(0, key);
    if (text == nullptr) {
        text = ::nfs::CodeAt<FindTextFn>(0x0056bb80u)(0, 0x9bb9ccc3u);
    }
    ::nfs::Named<CopyCappedFn>(&::nfs::str::CopyN)(scratch, text, 0x200u);
    ::nfs::Named<::nfs::frontend::feDialogConfig_feDialogConfigFn>(&::nfs::frontend::feDialogConfig_feDialogConfig)(report);
    ::nfs::Named<CopyCappedFn>(&::nfs::str::CopyN)(reinterpret_cast<char*>(report),
                                      scratch, 0x200u);

    At<unsigned>(report, 0x204) = third;
    At<unsigned>(report, 0x208) = fifth;
    At<unsigned>(report, 0x20c) = fourth;
    At<unsigned>(report, 0x210) = sixth;
    At<unsigned>(report, 0x224) = first;
    At<unsigned>(report, 0x21c) = seventh;
    At<unsigned>(report, 0x220) = eighth;
    At<unsigned>(report, 0x200) = 5u;
    At<unsigned>(report, 0x22c) = 2u;
    At<unsigned>(report, 0x228) = second;
    At<unsigned char>(report, 0x230) = 1u;
    At<unsigned>(report, 0x23c) = ninth;

    ::nfs::frontend::OwnedDialogSession::ShowAs<::nfs::frontend::DialogInterface_ShowDialogFn>(report);
}

// ---------------------------------------------------------------------------
// 0x0053F1A0, 472 bytes, thiscall with `ret 0x27C` -- one argument of 636 bytes,
// passed whole on the stack. Everything the body reads out of it is read
// through its own address, so it is carried here as an opaque block.
//
// It posts a two-part message through 0x005252D0: a left half naming what was
// picked and a right half naming why, both formatted into its own frame and
// joined by "%s %s". Field +0x2C decides whether there is anything to say at
// all; with it clear the body posts a single localised line and returns.
//
// The left half comes from a snapshot: 0x0078C730 builds a reader over the
// request, 0x0078CF80 takes the snapshot, and 112 bytes of it are copied into
// the frame. MSVC left the reader's two arguments on the stack for 0x0078CF80
// -- which is declared `ret 0x8` -- to take off, so the two calls share one
// pair of pushes; on our side they are passed twice, which is the same two
// values reaching the same two functions.
//
// The frame's first 112 bytes are zeroed and then written by bStrCpy before the
// snapshot lands on top of them. Nothing reads them in between; the original
// does it in that order and so does this.
//
// The name of a track is looked up in two steps -- the prefix "TRACKNAME_" is
// joined to the found name, and the joined string is resolved -- and the
// original leaves the first lookup's result on the stack, where it becomes
// bSPrintf's third argument. That is deliberate and not a leak: the format
// string carries one %s. Where there is nothing to substitute the original
// still leaves the hash itself in that slot, and it is written out that way.
struct TrackRequest {
    unsigned char bytes[0x27c];
};



// ---------------------------------------------------------------------------
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b1be0, nfs::frontend::AppendTracedNode_5b1be0);
NFS_DIAGNOSTIC_CODE(0x005b1be0, nfs::frontend::AppendTracedNode_5b1be0);
NFS_BIND_CODE(0x00598e60, nfs::frontend::BuildWideReport_598e60);
NFS_DIAGNOSTIC_CODE(0x00598e60, nfs::frontend::BuildWideReport_598e60);
NFS_BIND_CODE(0x00598760, nfs::frontend::BuildTaggedReport_598760);
NFS_DIAGNOSTIC_CODE(0x00598760, nfs::frontend::BuildTaggedReport_598760);
NFS_BIND_CODE(0x00598c90, nfs::frontend::BuildLookedUpReport_598c90);
NFS_DIAGNOSTIC_CODE(0x00598c90, nfs::frontend::BuildLookedUpReport_598c90);
