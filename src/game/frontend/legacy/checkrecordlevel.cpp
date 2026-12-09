#include "game/memory/pools/fast_memory.h"
#include "game/stl/original_data/low_rdata.h"
#include "game/frontend/career/unlock_records.h"
#include "game/frontend/flow/availability_override.h"
#include "game/frontend/widgets/slider_row_list.h"
#include "game/file/archives/streamed_texture_bindings.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/frontend/legacy/ferenderobject.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL Unload_5855b0(void* self);
void PlaceElementCentre_525050(void* element, float across, float down);
void VisitPackage_5167e0(void* package);
}  // namespace nfs::frontend

// The 0x00580F40..0x0059B7EA sweep of the screen/menu layer.
//
// What holds the batch together is one data structure rather than one subject:
// almost every body here walks the game's intrusive doubly linked list. The
// original spells the walk out in full every time -- the head field holds a
// pointer to the *link* of the first node, a node's base is its link minus
// four, and a null link stands for "no node" -- so the same seven instructions
// (`test r,r / lea r,[r-4] / jmp / xor r,r`) open every iteration. `Step`
// below is that idiom and nothing more.
//
// Around the walks sit the constructors and the leaves that share their
// neighbourhood: the screen-record allocator at 0x00585400, the glyph and
// string measuring of 0x00586050..0x00586210, the row checks of
// 0x0058A020..0x0058A9F0 (the same family as 0x00576560..0x00576790 already
// in frontend/screenfields.cpp), and the colour/HUD readers at 0x0058C760.
//
// Left out of the batch, and why, is written at the end of the file.

namespace nfs::sweep31 {

// game/frontend/legacy/clipagainstaxis.cpp: all four stages of the clipper are ours
// now, and they have to be called by name -- OriginalAt on an address we
// replaced goes into our own jump and comes straight back.
struct ClipLowX;
struct ClipLowY;
struct ClipHighX;
struct ClipHighY;
template <class Plane>
int ClipAgainstAxis(float* outPos, float* outUv, float* outAux,
                    const float* inPos, const float* inUv, const float* inAux,
                    unsigned count, float plane);

}  // namespace nfs::sweep31

namespace nfs::str {

unsigned Hash(const char* text);
int CompareNoCase(const char* left, const char* right);
unsigned HashFormatted(const char* format, ...);
unsigned HashUpperUnsigned(const char* text);

}  // namespace nfs::str

namespace nfs::memory {

struct FastMem;
void HeapFree(void* block);
void* NFS_THISCALL FastMemAlloc(FastMem* self, unsigned size, const char* tag);

}  // namespace nfs::memory

namespace nfs::frontend {

unsigned CodeFor_5768a0(int code);

}  // namespace nfs::frontend

namespace nfs::math {

bool PointInsideSpannedBox(float x, float y, const float* corner,
                           const float* span);

}  // namespace nfs::math

namespace nfs::frontend {

unsigned char Check_576670(unsigned mask, int index, int value,
                           unsigned char extra);
void* NFS_THISCALL PostZero_516a20(void* self);

}  // namespace nfs::frontend

namespace nfs::sweep08 {

void* NFS_THISCALL FindByField18_5857e0(void* self, void* key);

}  // namespace nfs::sweep08

namespace nfs::sweep22 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The list idiom of the original: a link pointer of zero means "no node", and
// a node's base sits four bytes below its link.
unsigned char* Step(void* link) {
    return link != nullptr ? static_cast<unsigned char*>(link) - 4 : nullptr;
}

unsigned char* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// Slot N of the object's own table.
template <class Fn>
Fn* Slot(void* object, unsigned index) {
    return reinterpret_cast<Fn*>(
        (*reinterpret_cast<void***>(object))[index]);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00585320. One record of the 0xB0-byte array that starts at +0x10 takes a
// colour. The high-water mark at +0x00 is raised to the index first, then
// 0x005848B0 fills four integers, and each is clamped into a byte and written
// backwards -- red at +0xAB down to alpha at +0xA8.
//
// 0x005848B0 is a thiscall and the object it wants is this one. It spills ecx
// at 0x005848CD before touching it and reads it back at 0x00584DB1 as the base
// of the same 0xB0-byte array -- `movzx edx,[eax+ecx*1+0xB9]` with eax the
// index times 0xB0. The original of this function never writes ecx either: it
// works out of it directly (`mov edx,[ecx]`, `lea esi,[eax+ecx*1+0x10]`) and
// leaves it standing across the call. Declared stdcall, we handed over
// whatever GCC had left there.
//
// The tail attaches the record to its owner. The walk over the owner's list at
// +0x64 that follows reads and discards; the original runs it, and nothing
// comes of it either way.
void NFS_THISCALL TintRecord_585320(void* self, unsigned short index,
                                    void* owner) {
    if (At<unsigned>(self, 0) < index) {
        At<unsigned>(self, 0) = index;
    }

    unsigned char* const record =
        Field(self, index * 0xb0u + 0x10u);

    int channel[4];
    ::nfs::CodeAt<void NFS_THISCALL(void*, void*, void*, int*, unsigned,
                                 unsigned)>(0x005848b0u)(
        self, At<void*>(owner, 0x2c), record, channel,
        At<unsigned short>(owner, 0x20), 0x3f800000u);

    static const unsigned kOffset[4] = {0xabu, 0xaau, 0xa9u, 0xa8u};
    for (unsigned which = 0; which < 4u; ++which) {
        int value = channel[which];
        if (value <= 0) {
            value = 0;
        } else if (value > 0xff) {
            value = 0xff;
        }
        At<unsigned char>(record, kOffset[which]) =
            static_cast<unsigned char>(value);
    }

    if (At<void*>(record, 0xa0) != owner) {
        At<void*>(record, 0xa0) = owner;
        At<unsigned>(record, 0xa4) = 0u;
        void* walk = At<void*>(owner, 0x64);
        while (walk != nullptr) {
            walk = At<void*>(walk, 0x4);
        }
    }
}

// ---------------------------------------------------------------------------
// 0x00571D60 -- the page builder, and it takes the name hash in edi. It reads
// the register without ever having written it: the body opens
// `sub esp,0xc; push esi; xor esi,esi` and the loop over the 0xB2 entries of
// the table at 0x008F4320 does `cmp edi,eax` at 0x00571D80 against the hash of
// each entry's name. A match whose handler at +4 of the entry is not null is
// the only thing that makes the indirect call at 0x00571DBF happen; a hash
// that matches nothing leaves through 0x00571D98 with zero. Nothing in the
// loop writes edi, so the whole choice rests on what the caller left there.
//
// edi is callee-saved, and no calling convention GCC knows will carry it -- the
// thunk is the fix. Its two stack arguments are the page and the extra, in
// that order (`push ecx; push ebx` at 0x00585580), and the caller takes them
// off again (`add esp,0x8` at 0x0058558F): plain cdecl, matching the plain
// `ret` at 0x00571D9E.
NFS_PASS_EDI_CDECL_R(2, void*, BuildPage_571d60,
                     ([[maybe_unused]] void* page,
                      [[maybe_unused]] void* extra,
                      [[maybe_unused]] unsigned hash),
                     0x00571d60)


// ---------------------------------------------------------------------------
// 0x00585D10. Every entry of the ring whose sentinel is the word at
// 0x0091D904 is handed to 0x005035A0 together with the two arguments, and the
// answer replaces the entry's +0x08 when it differs.
void FEngFontNotifyTextureLoading(void* owner, unsigned char latch) {
    unsigned char* const sentinel = OpaqueAt<unsigned char>(NFS_AT(bss_0091D904));
    unsigned char* entry =
        static_cast<unsigned char*>(NFS_OBJ(bss_0091D904, .field_00));
    while (entry != sentinel) {
        void* const answer = file::StreamedTextureBindings::RefreshOptional(
            At<void*>(entry, 0x8), At<unsigned>(entry, 0x18), owner, latch);
        if (answer != At<void*>(entry, 0x8)) {
            At<void*>(entry, 0x8) = answer;
        }
        entry = static_cast<unsigned char*>(At<void*>(entry, 0x0));
    }
}

// ---------------------------------------------------------------------------
// 0x005864B0. True when the screen currently open is none of the eight the
// game treats as furniture. The original asks about all eight whatever the
// answers are, folding each into the same byte, so the calls are written out
// one after another rather than short-circuited.
bool NFS_THISCALL NotAFixedScreen_5864b0(void* self) {
    const unsigned current = At<unsigned>(At<void*>(self, 0x18), 0x10);
    static const unsigned kNames[8] = {
        NFS_AT(rdata_008A1320),  // EA_TRAX_JUKEBOX.FNG
        NFS_AT(rdata_008A1314),  // MC_MAIN.FNG
        NFS_AT(rdata_008A1304),  // FEANYMOVIE.FNG
        NFS_AT(rdata_008A12F8),  // LS_PSA.FNG
        NFS_AT(rdata_008A12E8),  // LS_EALOGO.FNG
        NFS_AT(rdata_008A12D0),  // MW_LS_ATTRACTFMV.FNG
        NFS_AT(rdata_008A12BC),  // MW_LS_SPLASH.FNG
        NFS_AT(rdata_008A12B0),  // LOADING.FNG
    };
    unsigned char answer = 1u;
    for (unsigned which = 0; which < 8u; ++which) {
        const unsigned char one =
            (current != str::HashFormatted(
                           reinterpret_cast<const char*>(kNames[which])))
                ? 1u
                : 0u;
        answer = static_cast<unsigned char>(answer & one);
    }
    return answer != 0u;
}

// ---------------------------------------------------------------------------
// 0x00586680. The entry of the list at +0x0C whose name at +0x0C matches.
void* NFS_THISCALL FindByName_586680(void* self, const char* name) {
    unsigned char* const link = Field(self, 0xc);
    void* const head = *reinterpret_cast<void**>(link);
    if (head == link) {
        return nullptr;
    }
    unsigned char* node = Step(head);
    while (node != Step(link)) {
        if (str::CompareNoCase(reinterpret_cast<const char*>(Field(node, 0xc)),
                               name) == 0) {
            return node;
        }
        node = Step(At<void*>(node, 0x4));
    }
    return nullptr;
}

// ---------------------------------------------------------------------------
// 0x00586950. The first entry of the list at +0x10 that owns the named child,
// and 0x005869B0, the first entry of the list at +0x08 that answers yes to
// 0x00586890.
void* NFS_THISCALL FindOwnerOfName_586950(void* self, const char* name) {
    return static_cast<frontend::SliderRowList*>(self)->FindDatum(name);
}


namespace {

// ---------------------------------------------------------------------------
// 0x0058A020 and 0x0058A4A0, the same body twice; 0x0058A080 and 0x0058A500,
// likewise. They belong to the family already in frontend/screenfields.cpp:
// a row of the table at 0x0091CD14, one entry per eight bytes, holds the level
// a row needs, and the answer is "yes" when the level asked about is no
// higher -- or when the object says so at +0xAC bit 14 or +0x90DC, or when the
// global at 0x00926124 is set. The first pair reads the level out of the fifth
// byte of the record handed in and also answers yes for level zero; the second
// pair is given the level as a number.

void* Owner() {
    return At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
}

}  // namespace

unsigned char CheckRecordLevel_58a020(unsigned, unsigned key, void* record,
                                      unsigned, unsigned) {
    void* const owner = Owner();
    const unsigned char level =
        static_cast<unsigned char>(At<unsigned char>(record, 0x5) >> 5);
    const signed char limit = static_cast<signed char>(
        frontend::UnlockRows()[frontend::CodeFor_5768a0(static_cast<int>(key))].bytes[4]);

    unsigned char answer =
        (static_cast<signed char>(level) <= limit) ? 1u : 0u;
    answer |= static_cast<unsigned char>((At<unsigned>(owner, 0xac) >> 14) &
                                         1u);
    answer |= (level == 0u) ? 1u : 0u;
    answer |= At<unsigned char>(owner, 0x90dc);
    answer |= ::nfs::frontend::ContentAvailabilityOverride::Byte();
    return answer;
}

// 0x0058A570. The same level, asked about through the row check at
// 0x00576670 rather than against the table directly.
unsigned char CheckThroughRow_58a570(unsigned mask, unsigned key, void* record,
                                     unsigned char extra) {
    const unsigned char level =
        static_cast<unsigned char>(At<unsigned char>(record, 0x5) >> 5);
    unsigned char answer = frontend::Check_576670(
        mask, static_cast<int>(frontend::CodeFor_5768a0(static_cast<int>(key))),
        static_cast<signed char>(level), extra);
    answer |= (level == 0u) ? 1u : 0u;
    answer |= ::nfs::frontend::ContentAvailabilityOverride::Byte();
    return answer;
}

// ---------------------------------------------------------------------------
// 0x0058A8D0, 0x0058A960 and 0x0058A9F0. The three checks under one mask, with
// the global at 0x00926124 short-circuiting the whole thing. The first arm
// gets five arguments and the other two get four, which is the shape the
// original pushes; the last of the three also lets a key the game already
// knows answer yes on its own.
unsigned char AnyRecordCheck_58a8d0(unsigned mask, unsigned key, void* record,
                                    unsigned fourth, unsigned fifth) {
    if (::nfs::frontend::ContentAvailabilityOverride::Byte() != 0u) {
        return 1u;
    }
    unsigned char answer = 0u;
    if ((mask & 1u) != 0u) {
        answer = CheckRecordLevel_58a020(mask, key, record, fourth, fifth);
    }
    if ((mask & 2u) != 0u) {
        answer |= CheckThroughRow_58a570(mask, key, record,
                                         static_cast<unsigned char>(fifth));
    }
    if ((mask & 4u) != 0u) {
        answer |= CheckRecordLevel_58a020(mask, key, record, fifth, 0u);
    }
    return answer;
}

// ---------------------------------------------------------------------------
// 0x0058B5B0. A twenty-byte node out of the small-block pool, filled from the
// five arguments -- the fourth of which is a pointer whose target, not the
// pointer, is what goes in at +0x0C. A pool that has nothing left answers
// null and nothing is written.
void* NFS_STDCALL MakeNode_58b5b0(void* first, void* second, void* third,
                                  void** fourth, unsigned char fifth) {
    void* const node = memory::FastMemAlloc(
        reinterpret_cast<memory::FastMem*>(NFS_AT(fastMemoryPool)), 0x14u,
        reinterpret_cast<const char*>(NFS_AT(stlPoolTag)));
    if (node != nullptr) {
        At<void*>(node, 0x0) = first;
        At<void*>(node, 0x4) = second;
        At<void*>(node, 0x8) = third;
        At<void*>(node, 0xc) = *fourth;
        At<unsigned char>(node, 0x10) = fifth;
        At<unsigned char>(node, 0x11) = 0u;
    }
    return node;
}

// ---------------------------------------------------------------------------
// 0x00599970. A twenty-byte request built on the stack and handed to
// 0x00591160: the identifier at +0xBD4, no owner, and two bytes of 0xFF. No
// identifier means no request at all.
int NFS_THISCALL Request_599970(void* self) {
    const unsigned what = At<unsigned>(self, 0xbd4);
    if (what == 0u) {
        return 0;
    }

    unsigned char frame[0x14];
    At<unsigned>(frame, 0x10) = 0u;
    At<unsigned char>(frame, 0x10) = 0xffu;
    At<unsigned char>(frame, 0x11) = 0xffu;
    At<unsigned>(frame, 0x8) = 0u;
    At<unsigned>(frame, 0x0) = 0xffffffffu;
    At<unsigned>(frame, 0xc) = 0u;
    At<unsigned>(frame, 0x4) = what;
    return ::nfs::CodeAt<int NFS_THISCALL(void*)>(0x00591160u)(frame);
}

// ---------------------------------------------------------------------------
// 0x00584800. Four stages of one pipeline, each given the same six arguments
// of the seven this takes plus the previous stage's answer and one field of
// the object the first argument points at. A stage that answers zero ends the
// run, and the answer is zero.
void* NFS_STDCALL RunPipeline_584800(void* self, void* second, void* third,
                                     void* fourth, void* fifth, void* sixth,
                                     void* seventh) {
    auto* const ferenderobject = static_cast<::nfs::frontend::FERenderObject*>(self);
    // All four stages are frontend/clipagainstaxis.cpp's now -- one polygon
    // clip each, against the plane the field names, with the two vertex
    // buffers changing places between them. The count travels from stage to
    // stage, and the last stage's count is what this answers.
    int stage = ::nfs::sweep31::ClipAgainstAxis<::nfs::sweep31::ClipLowX>(
        static_cast<float*>(fifth), static_cast<float*>(sixth),
        static_cast<float*>(seventh), static_cast<const float*>(second),
        static_cast<const float*>(third), static_cast<const float*>(fourth), 4u,
        ferenderobject->field_4c);
    if (stage == 0) {
        return nullptr;
    }

    stage = ::nfs::sweep31::ClipAgainstAxis<::nfs::sweep31::ClipLowY>(
        static_cast<float*>(second), static_cast<float*>(third),
        static_cast<float*>(fourth), static_cast<const float*>(fifth),
        static_cast<const float*>(sixth), static_cast<const float*>(seventh),
        static_cast<unsigned>(stage), ferenderobject->field_40);
    if (stage == 0) {
        return nullptr;
    }

    stage = ::nfs::sweep31::ClipAgainstAxis<::nfs::sweep31::ClipHighX>(
        static_cast<float*>(fifth), static_cast<float*>(sixth),
        static_cast<float*>(seventh), static_cast<const float*>(second),
        static_cast<const float*>(third), static_cast<const float*>(fourth),
        static_cast<unsigned>(stage), ferenderobject->field_44);
    if (stage == 0) {
        return nullptr;
    }

    stage = ::nfs::sweep31::ClipAgainstAxis<::nfs::sweep31::ClipHighY>(
        static_cast<float*>(second), static_cast<float*>(third),
        static_cast<float*>(fourth), static_cast<const float*>(fifth),
        static_cast<const float*>(sixth), static_cast<const float*>(seventh),
        static_cast<unsigned>(stage), ferenderobject->field_48);
    return reinterpret_cast<void*>(stage);
}

}  // namespace nfs::sweep22

NFS_BIND_CODE(0x00584800, nfs::sweep22::RunPipeline_584800);
NFS_DIAGNOSTIC_CODE(0x00584800, nfs::sweep22::RunPipeline_584800);
NFS_BIND_CODE(0x00585320, nfs::sweep22::TintRecord_585320);
NFS_DIAGNOSTIC_CODE(0x00585320, nfs::sweep22::TintRecord_585320);
NFS_BIND_CODE(0x00585d10, nfs::sweep22::FEngFontNotifyTextureLoading);
NFS_DIAGNOSTIC_CODE(0x00585d10, nfs::sweep22::FEngFontNotifyTextureLoading);
NFS_BIND_CODE(0x005864b0, nfs::sweep22::NotAFixedScreen_5864b0);
NFS_DIAGNOSTIC_CODE(0x005864b0, nfs::sweep22::NotAFixedScreen_5864b0);
NFS_BIND_CODE(0x00586680, nfs::sweep22::FindByName_586680);
NFS_DIAGNOSTIC_CODE(0x00586680, nfs::sweep22::FindByName_586680);
NFS_BIND_CODE(0x00586950, nfs::sweep22::FindOwnerOfName_586950);
NFS_DIAGNOSTIC_CODE(0x00586950, nfs::sweep22::FindOwnerOfName_586950);
NFS_BIND_CODE(0x0058a020, nfs::sweep22::CheckRecordLevel_58a020);
NFS_DIAGNOSTIC_CODE(0x0058a020, nfs::sweep22::CheckRecordLevel_58a020);
NFS_BIND_CODE(0x0058a4a0, nfs::sweep22::CheckRecordLevel_58a020);
NFS_DIAGNOSTIC_CODE(0x0058a4a0, nfs::sweep22::CheckRecordLevel_58a020);
NFS_BIND_CODE(0x0058a570, nfs::sweep22::CheckThroughRow_58a570);
NFS_DIAGNOSTIC_CODE(0x0058a570, nfs::sweep22::CheckThroughRow_58a570);
NFS_BIND_CODE(0x0058a8d0, nfs::sweep22::AnyRecordCheck_58a8d0);
NFS_DIAGNOSTIC_CODE(0x0058a8d0, nfs::sweep22::AnyRecordCheck_58a8d0);
NFS_BIND_CODE(0x0058b5b0, nfs::sweep22::MakeNode_58b5b0);
NFS_DIAGNOSTIC_CODE(0x0058b5b0, nfs::sweep22::MakeNode_58b5b0);
NFS_BIND_CODE(0x00599970, nfs::sweep22::Request_599970);
NFS_DIAGNOSTIC_CODE(0x00599970, nfs::sweep22::Request_599970);
