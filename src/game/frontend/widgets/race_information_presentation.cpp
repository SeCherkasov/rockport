#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/race/status/race_publication.h"
#include "core/hook.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/widgets/race_information.h"
#include "game/frontend/widgets/festring.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/race/parameters/race_parameters.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
bool Matches_514da0(const void*, const void*);
void SelectEntryByKey(void*, const void*, char);
void PublishField_515c00(void*, unsigned);
void* NFS_THISCALL FormatElapsedTime_6547a0(void*, void*, unsigned);
namespace {
typedef int SignedWord __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(base)) + offset);
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
const void* Key(unsigned value) { return reinterpret_cast<const void*>(value); }
long double LoadFloat(const volatile float& value) {
    long double result;
    asm volatile("flds %1\n\tfstpt %0" : "=m"(result) : "m"(value) : "st", "memory");
    return result;
}
long double LapTicks(const volatile float& seconds) {
    const float& scale = *reinterpret_cast<const float*>(NFS_AT(sharedFloat4000));
    const float& half = *reinterpret_cast<const float*>(NFS_AT(sharedGeneralHalf));
    long double result;
    asm volatile("flds %1\n\tfmuls %2\n\tfadds %3\n\tfstpt %0" : "=m"(result)
                 : "m"(seconds), "m"(scale), "m"(half) : "st", "memory");
    return result;
}
}
void RaceInformation::SelectCaptionUnlessMatching(unsigned offset, unsigned key) {
    if (!Matches_514da0(At<Pointer>(this, offset), Key(key))) {
        SelectEntryByKey(At<Pointer>(this, offset), Key(key), 1);
    }
}
void RaceInformation::PrintCounter(unsigned valueOffset, unsigned labelOffset) {
    const int value = At<SignedWord>(this, valueOffset);
    void* const label = At<Pointer>(this, labelOffset);
    void* const screen = At<Pointer>(this, 0x10);
    FormatObjectText(screen, label, Text(NFS_AT(rdata_0089D748, 0x1c)), value);
}
void RaceInformation::Update() {
    // The first session read is guarded; the second, after both counters,
    // deliberately dereferences the freshly loaded session without a guard.
    void* const initialSession = *reinterpret_cast<Pointer volatile*>(::nfs::race::PublishedRaceStatus::Address());
    bool tally = false;
    if (initialSession) {
        void* const race = At<Pointer>(initialSession, 0x1968);
        if (race) tally = static_cast<const ::nfs::race::RaceParameters*>(race)->RaceType() == 4;
    }
    if (tally) {
        SelectCaptionUnlessMatching(0x64, 0x0016a259u);
        SelectCaptionUnlessMatching(0x68, 0x5079c8f8u);
        PrintCounter(0x54, 0x6c);
        PrintCounter(0x58, 0x70);
    } else {
        SelectCaptionUnlessMatching(0x64, 0x001744b3u);
        SelectCaptionUnlessMatching(0x68, 0x0016a259u);
        PrintCounter(0x40, 0x74);
        PrintCounter(0x38, 0x78);
    }
    void* const session = *reinterpret_cast<Pointer volatile*>(::nfs::race::PublishedRaceStatus::Address());
    void* const raceObject = At<Pointer>(session, 0x1968);
    bool fraction = true;
    if (raceObject) {
        const int kind = static_cast<const ::nfs::race::RaceParameters*>(raceObject)->RaceType();
        if (kind == 0) fraction = false;
        else if (kind <= 3) fraction = true;
        else if (kind <= 5) fraction = false;
    }
    if (fraction) {
        PublishField_515c00(At<Pointer>(this, 0x60), 0x0000bf9cu);
        const int limit = At<SignedWord>(this, 0x3c);
        const int lap = At<SignedWord>(this, 0x44);
        void* const label = At<Pointer>(this, 0x7c);
        void* const screen = At<Pointer>(this, 0x10);
        FormatObjectText(screen, label, Text(NFS_AT(rdata_0089CE80)), lap, limit);
    } else {
        PublishField_515c00(At<Pointer>(this, 0x60), 0x59bb1918u);
        const int percent = math::IntegerConversion::ToInt32(LoadFloat(At<float>(this, 0x50)));
        void* const screen = At<Pointer>(this, 0x10);
        void* const label = At<Pointer>(this, 0x7c);
        FormatObjectText(screen, label, Text(NFS_AT(rdata_008A0D80)), percent);
    }
    if (At<unsigned char>(this, 0x4c) != 0) {
        PublishField_515c00(At<Pointer>(this, 0x5c), 0x733c8147u);
        return;
    }
    int ticks = math::IntegerConversion::ToInt32(LapTicks(At<float>(this, 0x48)));
    char rendered[0x10];
    FormatElapsedTime_6547a0(&ticks, rendered, 4);
    void* const label = At<Pointer>(this, 0x5c);
    FEString::Format(label, Text(NFS_AT(singleStringFormat)), rendered);
}
}

namespace nfs::frontend {
void NFS_THISCALL RaceInformation::UpdateStorage(RaceInformation* self, unsigned) { self->Update(); }
}

NFS_BIND_CODE(0x0057a900, nfs::frontend::RaceInformation::UpdateStorage);
NFS_DIAGNOSTIC_CODE(0x0057a900, nfs::frontend::RaceInformation::UpdateStorage);
