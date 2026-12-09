#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/legacy/subtitler.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/widgets/festring.h"
#include "game/world/streaming/track_streamer_readiness.h"
#include "game/frontend/manager/manager.h"
#include "game/message/queues/actionqueue.h"
#include "game/runtime/frame.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a19a8.h"
#include "game/frontend/messages/raceovermessage.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool NFS_THISCALL NameExists_516b50(void* self, const char* name);
void CopyName_515e60(void* record, const char* name);
void MarkSubtree(void* node);
void PublishField_515c00(void* field, unsigned value);
void* NFS_THISCALL InitNamedStyle_585ba0(void* self, void* request);
}  // namespace nfs::frontend
namespace nfs::init {
void* NFS_THISCALL Construct_621e80(void* self, unsigned value);
}  // namespace nfs::init
namespace nfs::leaf18 {
bool TestGlobals_4b8c40();
}  // namespace nfs::leaf18
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory
namespace nfs::message {
void NFS_THISCALL Destroy_6466b0(void* self);
}  // namespace nfs::message
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str
namespace nfs::sweep48 {
}  // namespace nfs::sweep48



// Clear, Construct, Destroy, Register and others, zFe2.obj.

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

inline const char* ImageText(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// 0x00591EB0, 134 bytes. Registers a named style: a request whose first
// word is not 0x30201 answers 0. Otherwise a 0x30-byte block (0x652ac0) is
// built from the request (0x585ba0) and linked at the head of the ring at
// 0x91D904 (a failed allocation links null, as the original does), and 1
// is answered. Cdecl, one stack word, bare ret.
int Register_591eb0(void* request) {
    using InitFn = void* NFS_THISCALL(void*, void*);
    if (At<unsigned>(request, 0x0) != 0x00030201u) {
        return 0;
    }
    void* const block = ::nfs::memory::runtime::Allocate(0x30);
    void* node = nullptr;
    if (block != nullptr) {
        node = ::nfs::Named<InitFn>(&::nfs::frontend::InitNamedStyle_585ba0)(block, request);
    }
    node = ::nfs::Opaque(node);
    void* const first = NFS_OBJ(bss_0091D904, .field_00);
    NFS_OBJ(bss_0091D904, .field_00) = node;
    At<void*>(first, 0x4) = node;
    At<unsigned>(node, 0x4) = NFS_AT(bss_0091D904);
    At<void*>(node, 0x0) = first;
    return 1;
}
// 0x00595040, 125 bytes. Shows a value line: the label +0x2C gets the
// language hash +0x50 (0x515c00); the float +0x4C is formatted as a double
// with the format +0x58 into 0x20 bytes (0x4647e0) and printed into +0x30
// as "%s %s" with the string of hash +0x54 (0x56bb80, falling back to
// 0x9BB9CCC3 when unknown), or as "%s" (0x8941F8) when +0x54 is zero.
// Thiscall, no stack words, bare ret.
void NFS_THISCALL Show_595040(void* self) {
    auto* const object = static_cast<::nfs::frontend::Class_008A19A8*>(self);
    using LanguageFn = void(void*, unsigned);
    using FormatFn = int(char*, unsigned, const char*, ...);
    using SearchFn = const char* NFS_REGPARM3(unsigned, unsigned);
    using PrintFn = int (void*, const char*, ...);
    ::nfs::Named<LanguageFn>(&::nfs::frontend::PublishField_515c00)(object->field_2c,
                                    object->field_50);
    char text[0x20];
    ::nfs::CodeAt<FormatFn>(0x004647e0u)(text, 0x20, object->field_58,
                                  static_cast<double>(object->field_4c));
    const unsigned hash = object->field_54;
    if (hash != 0) {
        const char* unit = ::nfs::CodeAt<SearchFn>(0x0056bb80u)(0, hash);
        if (unit == nullptr) {
            unit = ::nfs::CodeAt<SearchFn>(0x0056bb80u)(0, 0x9bb9ccc3u);
        }
        ::nfs::frontend::FEString::Format(object->field_30,
                                     ImageText(NFS_AT(twoWordsFormat)), text, unit);
        return;
    }
    ::nfs::frontend::FEString::Format(object->field_30,
                                 ImageText(NFS_AT(singleStringFormat)), text);
}
// 0x0059E0F0, 150 bytes. HUD element constructor. The base as at
// 0x59CA80 with mask +0x18 = 4 and the listener +0x30 added with
// 0x565040 (0x5d7930); then tables 0x8A20AC at +0x30 (the passing
// 0x8A02A0 is a dead store) and 0x8A20A4 at +0x0, bytes +0x38 and +0x39
// cleared. The third argument is not read. Answers self. The EH frame is
// dropped. Thiscall, three stack words, `ret 0xc`.
void* NFS_THISCALL Construct_59e0f0(void* self, void* owner, void* package,
                                   unsigned /*unused*/) {
    auto* const message = static_cast<::nfs::frontend::RaceOverMessage*>(self);
    using AddFn = void* NFS_THISCALL(void*, unsigned, void*);
    unsigned char* const bytes = static_cast<unsigned char*>(self);
    message->field_0 = NFS_AT(rdata_008A1E80);
    message->field_8 = bytes + 0x8;
    message->field_c = bytes + 0x8;
    message->field_10 = package;
    message->field_18 = 0x4;
    message->field_1c = 0;
    message->field_20 = 0;
    message->field_24 = 0;
    message->field_28 = 0;
    message->field_30 = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    message->field_34 = owner;
    ::nfs::CodeAt<AddFn>(0x005d7930u)(owner, CodeAddress(0x00565040u), bytes + 0x30);
    message->field_30 = NFS_AT(rdata_008A02A0);
    message->field_30 = NFS_AT(rdata_008A2070, 0x3c);
    message->field_38 = 0;
    message->field_39 = 0;
    message->field_0 = NFS_AT(rdata_008A2070, 0x34);
    return self;
}
// 0x005A0060, 159 bytes. HUD element constructor. The base as at
// 0x59CA80 with mask +0x18 = 0x2000000 and the listener +0x30 added with
// 0x565660 (0x5d7930); then +0x3C..+0x44 cleared, tables 0x8A247C at +0x0
// and 0x8A2470 at +0x30 (the passing 0x8A039C is a dead store), +0x48 and
// +0x4C cleared. The third argument is not read. Answers self. The EH
// frame is dropped. Thiscall, three stack words, `ret 0xc`.
void* NFS_THISCALL Construct_5a0060(void* self, void* owner, void* package,
                                   unsigned /*unused*/) {
    using AddFn = void* NFS_THISCALL(void*, unsigned, void*);
    unsigned char* const bytes = static_cast<unsigned char*>(self);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A1E80);
    At<void*>(self, 0x8) = bytes + 0x8;
    At<void*>(self, 0xc) = bytes + 0x8;
    At<void*>(self, 0x10) = package;
    At<unsigned>(self, 0x18) = 0x2000000u;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned char>(self, 0x28) = 0;
    At<unsigned>(self, 0x30) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    At<void*>(self, 0x34) = owner;
    ::nfs::CodeAt<AddFn>(0x005d7930u)(owner, CodeAddress(0x00565660u), bytes + 0x30);
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A02A0, 0xfc);
    At<unsigned>(self, 0x3c) = 0;
    At<unsigned>(self, 0x40) = 0;
    At<unsigned>(self, 0x44) = 0;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A23F8, 0x84);
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A23F8, 0x78);
    At<unsigned>(self, 0x48) = 0;
    At<unsigned>(self, 0x4c) = 0;
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00591eb0, nfs::frontend::Register_591eb0);
NFS_DIAGNOSTIC_CODE(0x00591eb0, nfs::frontend::Register_591eb0);
NFS_BIND_CODE(0x00595040, nfs::frontend::Show_595040);
NFS_DIAGNOSTIC_CODE(0x00595040, nfs::frontend::Show_595040);
NFS_BIND_CODE(0x0059e0f0, nfs::frontend::Construct_59e0f0);
NFS_DIAGNOSTIC_CODE(0x0059e0f0, nfs::frontend::Construct_59e0f0);
NFS_BIND_CODE(0x005a0060, nfs::frontend::Construct_5a0060);
NFS_DIAGNOSTIC_CODE(0x005a0060, nfs::frontend::Construct_5a0060);
