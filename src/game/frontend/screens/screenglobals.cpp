#include "game/runtime/flow/launch_flags.h"
#include "game/frontend/engine/frontend_presentation_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/time/published_clock_ticks.h"
#include "game/runtime/process_state.h"
#include "game/text/percent_text.h"
#include "core/original_data/location.h"
#include "game/frontend/language/text_encoding.h"
#include "game/frontend/language/language_catalog.h"
#include "game/race/session/session_race_settings.h"
#include "game/text/game_language.h"
#include "game/frontend/screens/ingameanytutorialscreen.h"
#include "game/frontend/screens/postpursuitinfractionsscreen.h"
#include "game/file/filesystem/data_location.h"
#include "game/runtime/flow/manager.h"
#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/flow/boot_flow_manager.h"
#include "game/frontend/screens/postraceresultsscreen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned HandleOrZero_6cbb00();
void Finish_56b5c0();
void NFS_THISCALL MarkPackagesDirty_525a00(void* self);
void NFS_THISCALL StepTimedEntries_54f350(void* self, unsigned key);
void PublishRaceFields_57ea20();
}  // namespace nfs::frontend
namespace nfs::string {
}  // namespace nfs::string



namespace nfs::frontend {
}  // namespace nfs::frontend

// The front-end block between 0x0057D2F0 and 0x0057F530: message handlers,
// small list walks and the run of globals at 0x00904FB8 that the front end
// keeps its current screen state in.
//
// What holds these together is the block they were compiled in rather than one
// subsystem. Three shapes repeat inside it. The first is a vtable slot that
// answers one hashed message and makes one or two plain calls out of it
// (0x0057DF10, 0x0057E400, 0x0057E4F0, 0x0057E630). The second is a text
// conversion that picks between a widening copy and the game's own converter
// according to the word at 0x0091CF84 (0x0057E860, 0x0057E8A0, 0x0057E920 and
// the four around 0x0057F180). The third is the block of globals from
// 0x00904FB8 to 0x00905030 being filled from one of three sources
// (0x0057EBE0, 0x0057ECD0 and the pair that resets it).
//
// Half of what is reached from here is ours already and is called by name; the
// declarations below are copied word for word from the definitions, so that a
// signature drifting apart is a build error rather than a wrong call. The rest
// is still the original's and is reached by address, with the convention read
// off the disassembly.
//
// Two of the addresses in this block are deliberately left alone. 0x0057E8C0
// is called through OriginalAt from src/game/frontend/legacy/movie.cpp and
// src/game/frontend/legacy/objects.cpp. Eight other original entries set up an SEH frame (`mov eax,fs:0x0`) and are out of
// reach with stack unwinding switched off.

// ------------------------------------------------------------- ours ----


namespace nfs::frontend {
int ElapsedOver_5172c0();
}  // namespace nfs::frontend

namespace nfs::frontend {
void NFS_THISCALL EnterOnce_56af70(void* self);
}  // namespace nfs::frontend


namespace nfs::str {
int CompareNoCase(const char* left, const char* right);
short* WidenCopy(short* dst, const char* src);
char* CopyN(char* dst, const char* src, unsigned count);
}  // namespace nfs::str

namespace nfs::frontend {
void ClearSubtree(void* node);
unsigned NFS_REGPARM3 FindByHash(unsigned unused_eax, unsigned key);
void* SelectByName(const char* name, const void* key);
}  // namespace nfs::frontend

namespace nfs::message {
}  // namespace nfs::message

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

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// ------------------------------------------- the original's side ----

// 0x0056BE80. Narrowing copy: `this` is the converter in 0x0091CF84, then the
// destination, the room it has and the wide source. `ret 0xc`.
using NarrowCopy = unsigned NFS_THISCALL(void*, char*, int, const short*);

// 0x0054F350. One hashed message pushed into the sink at `this`. `ret 0x4`.
using PostHash = void NFS_THISCALL(void*, unsigned);

void* Converter() { return NFS_OBJ(bss_0091CF84); }

void* Session() { return NFS_OBJ(bss_0091CF90, .field_00); }

// The two ends of the record the session keeps its current row in: the row is
// twenty-four bytes long and the index sits at +0x18.
unsigned char* CurrentRow(void* session) {
    return static_cast<unsigned char*>(session) +
           At<unsigned>(session, 0x18) * 24u + 0x1cu;
}

}  // namespace

// Native callback rewrites its original argument before the ClearSubtree tail.
void PostPursuitInfractionsScreen::TextureLoadedCallback(void*) {
    asm volatile("push 4(%%esp)\n\tcall %P0\n\tadd $4,%%esp\n\t"
                 "mov %%eax,4(%%esp)\n\tjmp %P1"
                 :: "i"(&PostPursuitInfractionsScreen::SelectTextureSubject),
                    "i"(&ClearSubtree));
}
void* PostPursuitInfractionsScreen::SelectTextureSubject(void* subject) {
    const char* const package = *reinterpret_cast<const char* volatile*>(
        static_cast<unsigned char*>(subject) + 0x10);
    return SelectByName(package, reinterpret_cast<const void*>(0x2347122au));
}

// 0x0057D380. One attribute hash per value of the mode word, through a jump
// table of thirteen arms; every mode outside 1..13 answers with the last one.
// The table is in the image at 0x0057D3E8 and is indexed by mode - 1.
unsigned HashForMode_57d380() {
    static const unsigned kByMode[13] = {
        0xb419f122u, 0xb419f3c3u, 0xb419fe23u, 0xb41a2829u, 0xb419e912u,
        0xb41a2914u, 0xb419e678u, 0xb41a1b50u, 0xb419f002u, 0xb41a0611u,
        0xb419e319u, 0xb41a0000u, 0xb41a2b62u,
    };
    const unsigned mode = ::nfs::text::GameLanguage::Current() - 1u;
    if (mode > 12u) {
        return 0xb419ec5fu;
    }
    return kByMode[mode];
}

// Native this is the borrowed StatsPanel interior, not the enclosing screen.
void* NFS_THISCALL Append_57d6a0(void* self, void* entry) {
    return post_race::Append(*static_cast<StatsPanel*>(self),
        reinterpret_cast<void* const volatile&>(entry));
}

// 0x0057D6F0. Carry the pair at +0x08 of the source over into the far object,
// but only when the second word of it is set, and then push the session's
// current mode into the block that follows it at +0x134.
void CarryPair_57d6f0(void* source, void* target) {
    if (At<unsigned>(source, 0xc) != 0) {
        At<unsigned>(target, 0x1f4) = At<unsigned>(source, 0x8);
        At<unsigned>(target, 0x1f8) = At<unsigned>(source, 0xc);
    }
    void* const session = Session();
    const unsigned mode = At<unsigned>(session, 0x19c);
    unsigned char* const block =
        static_cast<unsigned char*>(session) + 0x134;
    At<unsigned>(block, 0x6c) = mode;
    At<unsigned>(block, 0x68) = 5;
    At<unsigned>(block, 0x48) = 0;
}

// 0x0057D860. Raise the byte at +0x131 and register the handler at 0x0057ADA0
// against the object, which goes in twice -- once as the subject and once as
// the context.
unsigned NFS_THISCALL Arm_57d860(void* self) {
    At<unsigned char>(self, 0x131) = 1;
    return CodeAt<unsigned(void*, unsigned, void*, unsigned)>(0x00507dc0)(
        self, CodeAddress(0x0057ada0u), self, 0);
}

// 0x0057DF10. A message slot: three hashes are answered, everything else is
// dropped. `ret 0x10` -- four words of arguments, of which only the hash is
// read.
//
// The middle branch measures the ticks since +0x30 against a scale and a
// threshold that are both single floats in the image, and goes on only when
// the product is strictly greater; the original branches on `test ah,0x41`
// after `fcomp`, which is true for less-than, equal and unordered alike. The
// bit that gates both branches is 0x400 of the word at +0x0C of the object at
// +0x34, written `test ah,4` in one arm and `test ch,4` in the other.
void NFS_THISCALL Message_57df10(void* self, unsigned key, unsigned, unsigned,
                                 unsigned) {
    if (key == 0x0c407210u || key == 0x406415e3u) {
        void* const object = At<void*>(self, 0x34);
        if (object == nullptr) {
            return;
        }
        if ((At<unsigned>(object, 0xc) & 0x400u) == 0) {
            return;
        }
        Global<unsigned char>(NFS_AT(data_008F3F38)) = 1;
        ::nfs::frontend::FEManager::Current()->allowControllerPromptsDuringSimulation = 0;
        const unsigned char pending = At<unsigned char>(self, 0x39);
        ::nfs::frontend::FEManager::Current()->controllerPromptsBlocked =
            pending;
        return;
    }

    if (key != 0xc98356bau) {
        return;
    }
    if (LoadingScreenMayAdvance() == 0) {
        return;
    }
    const int elapsed = static_cast<int>(Global<unsigned>(NFS_AT(publishedWallClockTicks)) -
                                         At<unsigned>(self, 0x30));
    const float scaled =
        static_cast<float>(elapsed) * NFS_OBJ(sharedQuarterMillisecond);
    if (!(scaled > NFS_OBJ(rdata_0089F298, .field_00))) {
        return;
    }
    void* const object = At<void*>(self, 0x34);
    if ((At<unsigned>(object, 0xc) & 0x400u) == 0) {
        return;
    }
    ::nfs::frontend::EnterOnce_56af70(self);
}

// 0x0057E400, slot 4 of the vtable at 0x008A0FBC. Every message is passed on
// to the sink at +0x2C first; two of them then decide whether a third message
// goes in behind it and the notifier at 0x0056B5C0 runs.
//
// The condition is a chain of three: the byte at +0xB0 of the session's
// sub-object being 0x0F or below, or the word at 0x00926144 being set, or the
// interval at 0x005172C0 having run out. Any one of the three is enough.
void NFS_THISCALL Enter_57e400(void* self, unsigned key, unsigned, unsigned,
                               unsigned) {
    void* const sink = static_cast<unsigned char*>(self) + 0x2c;
    ::nfs::Named<PostHash>(&::nfs::frontend::StepTimedEntries_54f350)(sink, key);

    if (key == 0x406415e3u || key == 0xb5af2461u) {
        void* const sub = At<void*>(Session(), 0x10);
        const bool ready = At<unsigned char>(sub, 0xb0) <= 0x0fu ||
                           Global<unsigned>(NFS_AT(retailSkipMovies)) != 0 ||
                           ::nfs::frontend::ElapsedOver_5172c0() != 0;
        if (!ready) {
            return;
        }
        ::nfs::Named<PostHash>(&::nfs::frontend::StepTimedEntries_54f350)(sink, 0xc3960eb9u);
        ::nfs::Named<void()>(&::nfs::frontend::Finish_56b5c0)();
        return;
    }

    if (key == 0xc3960eb9u) {
        ::nfs::Named<void()>(&::nfs::frontend::Finish_56b5c0)();
    }
}

// 0x0057E4F0, slot 7 of the same vtable. The mirror of the one above: the
// leaving notifier runs first and the extra message goes in after it.
void NFS_THISCALL Leave_57e4f0(void* self, unsigned key, unsigned, unsigned,
                               unsigned) {
    static_cast<InGameAnyTutorialScreen*>(self)->HandleMessage(key);
}

// 0x0057E630. Another message slot, this one with nothing of its own in ecx.
// One hash is answered, and the answer depends on the tag in the subject: the
// expected tag goes to 0x0057DBB0 through the object in 0x0091CF48 if the gate
// at 0x006C2700 is open, any other tag just raises the word at 0x009257EC.
void NFS_THISCALL Message_57e630(void*, unsigned key, void* subject, unsigned,
                                 unsigned) {
    if (key != 0x0c407210u) {
        return;
    }
    if (subject == nullptr) {
        return;
    }
    if (At<unsigned>(subject, 0x10) != 0x4f876b6fu) {
        ::nfs::game::ProcessState::RequestQuit();
        return;
    }
    if (!::nfs::file::GameDataLocation::Available()) {
        return;
    }
    BootFlowManager::StepBack(
        static_cast<BootFlowManager*>(NFS_OBJ(bss_0091CF48)), 0xff);
}

// 0x0057E680. One of two adjacent constants by the mode word: five of the
// modes take the first, everything else the second.
void* TableForMode_57e680() {
    const unsigned mode = ::nfs::text::GameLanguage::Current();
    if (mode == 7u || mode == 0xdu || mode == 1u || mode == 2u || mode == 6u) {
        return const_cast<char*>(::nfs::text::SpacedPercentSuffix());
    }
    return const_cast<char*>(::nfs::text::PercentSuffix());
}

// 0x0057E6B0. Put the byte at +0x3B of the session's sub-object up or down
// according to whether a mode is selected at all, and then let the notifier in
// 0x0091CADC finish. The caller at 0x0057E805 pushes one word that this never
// reads.
void Sync_57e6b0(unsigned) {
    void* const session = Session();
    if (session != nullptr) {
        void* const sub = At<void*>(session, 0x10);
        At<unsigned char>(sub, 0x3b) =
            ::nfs::text::GameLanguage::Current() != 0 ? 1 : 0;
    }
    ::nfs::Named<void NFS_THISCALL(void*)>(&::nfs::frontend::MarkPackagesDirty_525a00)(
        NFS_OBJ(publishedFrontendController));
}

// 0x0057E850. Switch to the mode 0x006CBB00 answers with.
void LoadCurrentLanguage() {
    ::nfs::frontend::language::LanguageCatalog::Select(
        ::nfs::Named<unsigned()>(&::nfs::frontend::HandleOrZero_6cbb00)());
}

// 0x0057E860. Widen a string into the destination, through the game's own
// converter when there is one and with a plain sign-extending copy when there
// is not. The plain path ignores the room it was given, exactly as before.
unsigned PackedStringToWideString(short* destination, int room, const char* source) {
    if (Converter() == nullptr) {
        return reinterpret_cast<unsigned>(
            ::nfs::str::WidenCopy(destination, source));
    }
    return ::nfs::frontend::language::TextEncoding::Widen(
        Converter(), reinterpret_cast<unsigned short*>(destination), room,
        reinterpret_cast<const unsigned char*>(source));
}

// 0x0057E8A0. The narrowing direction of the same thing, which always goes
// through the converter.
//
// 0x006FBE80 is the same two instructions over another pair: the converter at
// 0x00988ECC and the copy at 0x006FBDA0.
template <auto ConverterAt, unsigned CopyAt>
unsigned Narrow(char* destination, int room, const short* source) {
    return CodeAt<NarrowCopy>(CopyAt)(Global<void*>(ConverterAt.Address()), destination,
                                      room, source);
}

// 0x0057E920. Look a string up by hash and widen it into the destination;
// false when the hash is not in the table, in which case nothing is written.
bool Lookup_57e920(short* destination, int room, unsigned key) {
    const unsigned found = ::nfs::frontend::FindByHash(0, key);
    if (found == 0) {
        return false;
    }
    const char* const text = reinterpret_cast<const char*>(found);
    if (Converter() == nullptr) {
        ::nfs::str::WidenCopy(destination, text);
        return true;
    }
    ::nfs::frontend::language::TextEncoding::Widen(
        Converter(), reinterpret_cast<unsigned short*>(destination), room,
        reinterpret_cast<const unsigned char*>(text));
    return true;
}

// 0x0057E9D0. Three answers by a small index, through a jump table at
// 0x0057EA00 whose arms are shared. The arm for index 1 loads a byte out of
// the session's current row and drops it again; the load has no effect and is
// not reproduced.
unsigned Classify_57e9d0(int value) {
    switch (value) {
        case -1:
        case 0:
        case 2:
            return 1u;
        case 1:
        case 3:
            return 3u;
        default:
            return 0u;
    }
}

// 0x0057EB10. The full fill at 0x0057EA20 followed by two flags of its own.
// 0x0057EA20 is reached by address rather than by name, the way the original
// calls it; it is replaced in publishracefields.cpp.
void FillThenFlag_57eb10() {
    auto& settings = ::nfs::race::SessionRaceSettings::Current();
    ::nfs::Named<void()>(&::nfs::frontend::PublishRaceFields_57ea20)();
    settings.unk_43 = 1;
    settings.unk_46 = 0;
}

// 0x0057EBE0. The same block of globals filled for the case with no opponents:
// the two scales are one, the counts are zero and the two byte fields are the
// fixed pair 1 and 2 rather than being derived from the row.
void FillSolo_57ebe0() {
    auto& settings = ::nfs::race::SessionRaceSettings::Current();
    void* const session = Session();
    settings.unk_42 = 1;

    const unsigned mode = At<unsigned char>(session, 0);
    unsigned char* const row = CurrentRow(session);
    settings.unk_24 = mode;
    if (mode == 1u) {
        settings.unk_28 = At<unsigned char>(row, 0x7);
    } else {
        settings.unk_28 = 0;
    }
    settings.unk_14 = 1;
    settings.unk_60 = 0;
    settings.unk_8 = At<unsigned char>(row, 0xa);
    settings.unk_34 = 1;
    settings.unk_35 = 2;
    settings.unk_64 = 0x3f800000u;
    settings.unk_68 = 0x3f800000u;
    settings.unk_5c = At<unsigned char>(row, 0x8);

    const unsigned char flag = At<unsigned char>(At<void*>(session, 0x10), 0x3a);
    settings.lapCount = 0;
    settings.unk_4 = 0;
    settings.unk_18 = 0;
    settings.unk_36 = flag;
    settings.trackCode = 0x7d0;
}

// 0x0057ECA0. Tear the block down: hand it to 0x00733B00, drop the flag, put
// the identifier back and reset the object at 0x00925E70 to its two starting
// words. The last step is a jump in the original, into a function that is ours
// already, so it is called by name -- and its base goes through the barrier
// first, or inlining would turn its four field offsets into four absolute
// addresses the original never names.
void Teardown_57eca0() {
    auto& settings = ::nfs::race::SessionRaceSettings::Current();
    settings.ResetDefaults();
    settings.unk_44 = 0;
    settings.trackCode = 0x7d0;
    ::nfs::game::GameFlowManager::Current().UnloadFrontend();
}

// 0x0057F480. The digest object at its starting state: the vtable, a zero
// length and the four words the algorithm begins from.
void* NFS_THISCALL Construct_57f480(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A071C);
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x8) = 0x67452301u;
    At<unsigned>(self, 0xc) = 0xefcdab89u;
    At<unsigned>(self, 0x10) = 0x98badcfeu;
    At<unsigned>(self, 0x14) = 0x10325476u;
    At<unsigned char>(self, 0x58) = 0;
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057d2f0, nfs::frontend::PostPursuitInfractionsScreen::TextureLoadedCallback);
NFS_DIAGNOSTIC_CODE(0x0057d2f0, nfs::frontend::PostPursuitInfractionsScreen::TextureLoadedCallback);
NFS_BIND_CODE(0x0057d380, nfs::frontend::HashForMode_57d380);
NFS_DIAGNOSTIC_CODE(0x0057d380, nfs::frontend::HashForMode_57d380);
NFS_BIND_CODE(0x0057d6a0, nfs::frontend::Append_57d6a0);
NFS_DIAGNOSTIC_CODE(0x0057d6a0, nfs::frontend::Append_57d6a0);
NFS_BIND_CODE(0x0057d6f0, nfs::frontend::CarryPair_57d6f0);
NFS_DIAGNOSTIC_CODE(0x0057d6f0, nfs::frontend::CarryPair_57d6f0);
NFS_BIND_CODE(0x0057d860, nfs::frontend::Arm_57d860);
NFS_DIAGNOSTIC_CODE(0x0057d860, nfs::frontend::Arm_57d860);
NFS_BIND_CODE(0x0057df10, nfs::frontend::Message_57df10);
NFS_DIAGNOSTIC_CODE(0x0057df10, nfs::frontend::Message_57df10);
NFS_BIND_CODE(0x0057e400, nfs::frontend::Enter_57e400);
NFS_DIAGNOSTIC_CODE(0x0057e400, nfs::frontend::Enter_57e400);
NFS_BIND_CODE(0x0057e4f0, nfs::frontend::Leave_57e4f0);
NFS_DIAGNOSTIC_CODE(0x0057e4f0, nfs::frontend::Leave_57e4f0);
NFS_BIND_CODE(0x0057e630, nfs::frontend::Message_57e630);
NFS_DIAGNOSTIC_CODE(0x0057e630, nfs::frontend::Message_57e630);
NFS_BIND_CODE(0x0057e680, nfs::frontend::TableForMode_57e680);
NFS_DIAGNOSTIC_CODE(0x0057e680, nfs::frontend::TableForMode_57e680);
NFS_BIND_CODE(0x0057e6b0, nfs::frontend::Sync_57e6b0);
NFS_DIAGNOSTIC_CODE(0x0057e6b0, nfs::frontend::Sync_57e6b0);
NFS_BIND_CODE(0x0057e850, nfs::frontend::LoadCurrentLanguage);
NFS_DIAGNOSTIC_CODE(0x0057e850, nfs::frontend::LoadCurrentLanguage);
NFS_BIND_CODE(0x0057e860, nfs::frontend::PackedStringToWideString);
NFS_DIAGNOSTIC_CODE(0x0057e860, nfs::frontend::PackedStringToWideString);
NFS_BIND_CODE(0x0057e8a0, nfs::frontend::Narrow<NFS_COPY_LOCATION(bss_0091CF84), 0x0056be80u>);
NFS_DIAGNOSTIC_CODE(0x0057e8a0, nfs::frontend::Narrow<NFS_COPY_LOCATION(bss_0091CF84), 0x0056be80u>);
NFS_BIND_CODE(0x0057e920, nfs::frontend::Lookup_57e920);
NFS_DIAGNOSTIC_CODE(0x0057e920, nfs::frontend::Lookup_57e920);
NFS_BIND_CODE(0x0057e9d0, nfs::frontend::Classify_57e9d0);
NFS_DIAGNOSTIC_CODE(0x0057e9d0, nfs::frontend::Classify_57e9d0);
NFS_BIND_CODE(0x0057eb10, nfs::frontend::FillThenFlag_57eb10);
NFS_DIAGNOSTIC_CODE(0x0057eb10, nfs::frontend::FillThenFlag_57eb10);
NFS_BIND_CODE(0x0057ebe0, nfs::frontend::FillSolo_57ebe0);
NFS_DIAGNOSTIC_CODE(0x0057ebe0, nfs::frontend::FillSolo_57ebe0);
NFS_BIND_CODE(0x0057eca0, nfs::frontend::Teardown_57eca0);
NFS_DIAGNOSTIC_CODE(0x0057eca0, nfs::frontend::Teardown_57eca0);
NFS_BIND_CODE(0x0057f480, nfs::frontend::Construct_57f480);
NFS_DIAGNOSTIC_CODE(0x0057f480, nfs::frontend::Construct_57f480);
