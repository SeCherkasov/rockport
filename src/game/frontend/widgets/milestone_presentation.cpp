#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/time/published_clock_ticks.h"
#include "core/hook.h"
#include "game/frontend/widgets/milestone_board.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/types/fe_color_channels.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
// Existing script and icon providers retain their own algorithms.
bool Matches_514da0(const void*, const void*);
bool Matches_514df0(void*, const void*);
void SelectEntryByKey(void*, const void*, char);
void SetField24_515b90(void*, unsigned);
namespace milestone_presentation_detail {
void Describe(void*, char*, unsigned, unsigned, unsigned);
}
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(base)) + offset);
}
void* Offset(const void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}
void* Art(const void* self, unsigned offset) { return At<Pointer>(self, offset); }
const void* Key(unsigned hash) { return reinterpret_cast<const void*>(hash); }
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
const float& Constant(unsigned address) { return *reinterpret_cast<const float*>(address); }
int Ticks() { return *reinterpret_cast<const volatile int*>(NFS_AT(publishedWorldClockTicks)); }
bool Matches(void* art, unsigned script) { return Matches_514da0(art, Key(script)); }
bool Held(void* art, unsigned script) { return Matches_514df0(art, Key(script)); }

bool DelayElapsed(int started, int now) {
    const int elapsed = static_cast<int>(static_cast<unsigned>(now) - static_cast<unsigned>(started));
    const float& scale = Constant(NFS_AT(sharedQuarterMillisecond));
    const float& delay = Constant(NFS_AT(sharedFloat3));
    unsigned short status;
    // Native tests C0 alone, including unordered/current-control-word behavior.
    asm volatile("fildl %1\n\tfmuls %2\n\tfcomps %3\n\tfnstsw %%ax"
                 : "=a"(status) : "m"(elapsed), "m"(scale), "m"(delay)
                 : "st", "memory");
    return (status & 0x100u) == 0;
}
int ScaledAlpha(const Word& alpha) {
    long double value;
    const float& full = Constant(NFS_AT(sharedUnsignedByteMaximum));
    // The multiply follows both colour providers and retains extended precision.
    asm volatile("flds %1\n\tfmuls %2" : "=t"(value)
                 : "m"(alpha), "m"(full) : "memory");
    return math::IntegerConversion::ToInt32(value);
}
}

int MilestoneBoard::CountPresentationRows(unsigned count, bool completed) const {
    unsigned result = 0;
    unsigned offset = 0x60;
    // The caller has already tested a previous count load; the native loop
    // consumes this second snapshot without another positivity check.
    do {
        if ((At<unsigned char>(this, offset) != 0) == completed) ++result;
        offset += 0x18;
    } while (--count != 0);
    return static_cast<int>(result);
}
void MilestoneBoard::SelectArt(unsigned offset, unsigned key) {
    SelectEntryByKey(Art(this, offset), Key(key), 1);
}
void MilestoneBoard::SelectArtUnlessMatching(unsigned offset, unsigned key) {
    if (!Matches(Art(this, offset), key)) SelectArt(offset, key);
}
void MilestoneBoard::SelectArtWhenMatching(unsigned offset, unsigned asked, unsigned key) {
    if (Matches(Art(this, offset), asked)) SelectArt(offset, key);
}
void MilestoneBoard::HideInactiveArt() {
    void* const info = Art(this, 0xac);
    At<int>(this, 0x48) = 0;
    if (Matches(info, 0x5079c8f8u)) SelectArt(0xac, 0x033113acu);
    SelectArtWhenMatching(0xb0, 0x5079c8f8u, 0x033113acu);
}
void MilestoneBoard::UpdateHeadings(int incomplete) {
    if (incomplete > 0) {
        SelectArtWhenMatching(0xd8, 0x0016a259u, 0x001ca7c0u);
        SelectArtWhenMatching(0xdc, 0x0016a259u, 0x001ca7c0u);
    } else {
        SelectArtUnlessMatching(0xd8, 0x0016a259u);
        SelectArtUnlessMatching(0xdc, 0x0016a259u);
    }
    SelectArtUnlessMatching(0xac, 0x5079c8f8u);
    SelectArtUnlessMatching(0xb0, 0x5079c8f8u);
}
void MilestoneBoard::UpdateSelection(int incomplete) {
    if (incomplete > 1) {
        const int stamp = At<int>(this, 0x48);
        if (stamp == 0 || stamp == 0x7fffffff) {
            At<int>(this, 0x48) = Ticks();
            At<int>(this, 0x44) = FirstIncomplete();
            return;
        }
        const int started = At<int>(this, 0x48);
        const int now = Ticks();
        if (!DelayElapsed(started, now)) return;
        if (Matches(Art(this, 0xdc), 0x001ca7c0u)) {
            SelectArt(0xdc, 0xaff37f61u);
        } else if (Matches(Art(this, 0xdc), 0xaff37f61u) &&
                   !Held(Art(this, 0xdc), 0xaff37f61u)) {
            SelectArt(0xdc, 0xd6c950a0u);
            At<int>(this, 0x48) = Ticks();
            At<int>(this, 0x44) = NextIncomplete();
        }
    } else if (incomplete == 1) {
        At<int>(this, 0x44) = FirstIncomplete();
    } else {
        At<int>(this, 0x44) = -1;
    }
}
void MilestoneBoard::UpdateBackingArt() {
    for (int index = 0; index != 4; ++index) {
        const unsigned offset = 0xc8u + static_cast<unsigned>(index) * 4;
        if (index < At<int>(this, 0x40) && index == At<int>(this, 0x44)) {
            if (!Matches(Art(this, offset), 0x249db7b7u) &&
                !Held(Art(this, offset), 0x03826a28u)) {
                SelectArt(offset, 0x249db7b7u);
            }
        } else {
            SelectArtUnlessMatching(offset, 0x001744b3u);
        }
    }
}
void MilestoneBoard::UpdateRowArt(void* scratch) {
    for (int index = 0; index != 4; ++index) {
        const unsigned artOffset = 0xb8u + static_cast<unsigned>(index) * 4;
        if (index >= At<int>(this, 0x40)) {
            SelectArtUnlessMatching(artOffset, 0x0016a259u);
            continue;
        }
        SelectArtUnlessMatching(artOffset, 0x001ca7c0u);
        const unsigned texture = MilestoneAt(static_cast<unsigned>(index)).iconHash;
        void* const icon = Art(this, artOffset);
        SetField24_515b90(icon, texture);
        const int count = At<int>(this, 0x40);
        Word alpha = 0x3f800000u;
        if (index >= count || MilestoneAt(static_cast<unsigned>(index)).complete != 0) {
            alpha = 0x3e800000u;
        }
        void* const filled = FEObject::CopyColorChannels(
            scratch, static_cast<FEObject*>(Art(this, artOffset)));
        const unsigned packed = static_cast<const FEColorChannels*>(filled)->PackClamped() & 0x00ffffffu;
        const int scaled = ScaledAlpha(alpha);
        FEObject::PublishPackedColor(static_cast<FEObject*>(Art(this, artOffset)),
            packed | (static_cast<unsigned>(static_cast<unsigned char>(scaled)) << 24));
    }
}
void MilestoneBoard::UpdateDescription(char* scratch) {
    const int selected = At<int>(this, 0x44);
    if (selected < 0) return;
    const unsigned rowOffset = 0x4cu + static_cast<unsigned>(selected) * 0x18;
    // Native pushes these float fields as raw words: do not load/quiet them in x87.
    const unsigned limit = At<Word>(this, rowOffset + 8);
    const unsigned amount = At<Word>(this, rowOffset + 0xc);
    const unsigned name = MilestoneAt(static_cast<unsigned>(selected)).type;
    void* const wording = *reinterpret_cast<volatile Pointer*>(NFS_AT(bss_0091CF90));
    milestone_presentation_detail::Describe(wording, scratch, name, amount, limit);
    FEString::Format(Art(this, 0xe0), Text(NFS_AT(singleStringFormat)), scratch);
}
void MilestoneBoard::Update() {
    if (At<unsigned char>(this, 0x38) == 0 || At<int>(this, 0x40) <= 0) {
        HideInactiveArt();
        return;
    }
    const int incomplete = CountPresentationRows(At<Word>(this, 0x40), false);
    UpdateHeadings(incomplete);
    int completed = 0;
    if (At<int>(this, 0x40) > 0) {
        completed = CountPresentationRows(At<Word>(this, 0x40), true);
    }
    FEString::Format(Art(this, 0xb4), Text(NFS_AT(rdata_0089D748, 0x1c)), completed);
    UpdateSelection(incomplete);
    UpdateBackingArt();
    // The native colour tuple and final sentence reuse this same 32-byte cell.
    alignas(unsigned) unsigned char scratch[0x20];
    UpdateRowArt(scratch);
    UpdateDescription(reinterpret_cast<char*>(scratch));
}
}

namespace nfs::frontend {
void NFS_THISCALL cFrontendDatabase_SetMilestoneDescriptionString(
    void*, char*, unsigned, float, float, unsigned);
namespace milestone_presentation_detail {
// Ordinary C++ receives opaque words; only the existing provider interprets
// the two float arguments. All five provider words are transported unchanged.
void __attribute__((naked, noipa))
Describe(void*, char*, unsigned, unsigned, unsigned) {
    asm volatile("movl 4(%%esp), %%ecx\n\t"
                 "pushl $1\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl 24(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl 24(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl 24(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl 24(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\t.cfi_adjust_cfa_offset -20\n\tret"
                 : : "i"(&cFrontendDatabase_SetMilestoneDescriptionString)
                 : "ecx", "memory");
}
}
namespace {
void __attribute__((noipa, force_align_arg_pointer)) Body(MilestoneBoard* self) {
    self->Update();
}
}
// Primary receiver, untouched unread S4, RET4. No incidental EAX promise.
void NFS_THISCALL __attribute__((naked, noipa)) MilestoneBoard::UpdateStorage(MilestoneBoard*, unsigned) {
    asm volatile("pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $4, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret $4"
                 : : "i"(&Body) : "memory");
}
}
NFS_BIND_CODE(0x0059f7c0, nfs::frontend::MilestoneBoard::UpdateStorage);
NFS_DIAGNOSTIC_CODE(0x0059f7c0, nfs::frontend::MilestoneBoard::UpdateStorage);
