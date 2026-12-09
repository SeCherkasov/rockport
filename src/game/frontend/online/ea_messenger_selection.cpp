#include "core/original_data/shared/online_mixed_operands.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/online/ea_messenger.h"
#include "game/race/database/race_database.h"
#include "core/fill.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::frontend { void* SingletonAt9b4c08(); }
namespace nfs::net { void* NFS_THISCALL ReadRecord_78cf80(void*, void*, void*); }
namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class T> T& At(void* p, unsigned offset) { return *reinterpret_cast<T*>(static_cast<unsigned char*>(p) + offset); }
using LabelFn = unsigned(unsigned);
using PostThreeFn = int(void*, unsigned, unsigned);
using PostFiveFn = int(void*, unsigned, unsigned, void*, void*);
using CopyTextFn = char*(char*, const char*);
using NameFn = const char*();
using JoinFn = unsigned(unsigned, void*);
using FormatTwoFn = int(void*, unsigned);
using FormatThreeFn = int(void*, unsigned, unsigned);
__attribute__((noinline, noipa, optimize("no-omit-frame-pointer")))
const void* ReadSelectionSnapshot(void* reader, const volatile OptionSessionSummary* record) {
    const void* result;
    void* const frame = __builtin_frame_address(0);
    asm volatile("" : : "r"(frame) : "memory");
    asm volatile("push %[record]\n\tpush %[reader]\n\tcall %P[singleton]\n\tmov %%eax, %%ecx\n\tcall %P[snapshot]\n\t"
        : "=&a"(result)
        : [record] "m"(record), [reader] "m"(reader),
          [singleton] "i"(&SingletonAt9b4c08), [snapshot] "i"(&net::ReadRecord_78cf80)
        : "ecx", "edx", "memory", "cc", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
}
void OnlineEAMessenger::PublishSelection(const volatile OptionSessionSummary& request) {

    auto* const fields = static_cast<volatile OnlineEAMessenger*>(this);
    const volatile unsigned char* const asked = reinterpret_cast<const volatile unsigned char*>(&request);
    const unsigned label = ::nfs::CodeAt<LabelFn>(0x00837200u)(*reinterpret_cast<const volatile unsigned*>(asked + 0x58));

    if (*reinterpret_cast<const volatile unsigned*>(asked + 0x2c) == 0u) {
        void* const package = const_cast<char*>(fields->base.packageName);
        const unsigned text = ::nfs::frontend::FindOrFallback(0x221e85b4u);
        ::nfs::frontend::FormatPackageText(package, 0xa0ed7306u, reinterpret_cast<const char*>(text));
        return;
    }

    unsigned char frame[0x1e0];
    ::nfs::ZeroWordsBlock(frame, 0x1c);
    CodeAt<CopyTextFn>(0x00460c70u)(reinterpret_cast<char*>(frame),
                                    CodeAt<NameFn>(0x0078b220u)());

    // The reader lives at frame+0x170: `lea eax,[esp+0x184]` at 0x0053F216
    // under five pushes. It is 0x70 bytes long and ends at the frame's top;
    // at +0x174 its last word went over the saved registers.
    const void* const snapshot = ReadSelectionSnapshot(&frame[0x170], &request);
    ::nfs::CopyWords(frame, snapshot, 0x1c);

    bool named = false;
    if (*reinterpret_cast<const volatile unsigned*>(asked + 0x18) != 0u && At<unsigned char>(frame, 0x28) != 0 &&
        At<unsigned>(frame, 0x6c) == 0u) {
        if (At<unsigned>(frame, 0x24) != 0u) {
            void* const track = reinterpret_cast<::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()))->FindByEventHash(__builtin_bit_cast(unsigned, At<void*>(frame, 0x20)));
            if (track != nullptr) {
                const unsigned joined = ::nfs::frontend::FindOrFallback(
                    ::nfs::CodeAt<JoinFn>(0x0056e560u)(NFS_AT(rdata_0089D7C4), track));
                const unsigned pattern = ::nfs::frontend::FindOrFallback(0x36915b3eu);
                ::nfs::CodeAt<FormatThreeFn>(0x004647c0u)(&frame[0x70], pattern, joined);
            } else {
                ::nfs::CodeAt<FormatTwoFn>(0x004647c0u)(&frame[0x70], NFS_AT(rdata_0089DFA0));
            }
        } else {
            const unsigned pattern = ::nfs::frontend::FindOrFallback(0x56a46b33u);
            ::nfs::CodeAt<FormatThreeFn>(0x004647c0u)(&frame[0x70], pattern, 0x56a46b33u);
        }
        named = true;
    }
    if (!named) {
        ::nfs::CodeAt<FormatTwoFn>(0x004647c0u)(&frame[0x70], NFS_AT(rdata_0089DFA0));
    }

    if (*reinterpret_cast<const volatile unsigned*>(asked + 0x34) != 0u) {
        const unsigned pattern = ::nfs::frontend::FindOrFallback(0x679fd4e9u);
        ::nfs::CodeAt<FormatThreeFn>(0x004647c0u)(&frame[0xf0], pattern, label);
    } else if (label != 0u) {
        const unsigned pattern = ::nfs::frontend::FindOrFallback(0x8d3ee1afu);
        ::nfs::CodeAt<FormatThreeFn>(0x004647c0u)(&frame[0xf0], pattern, label);
    } else {
        const unsigned pattern = ::nfs::frontend::FindOrFallback(0x02d32a79u);
        ::nfs::CodeAt<FormatThreeFn>(0x004647c0u)(&frame[0xf0], pattern, 0x02d32a79u);
    }

    ::nfs::frontend::FormatPackageText(const_cast<char*>(fields->base.packageName), 0xa0ed7306u,
                                    reinterpret_cast<const char*>(NFS_AT(twoWordsFormat)), &frame[0xf0], &frame[0x70]);

}
} // namespace nfs::frontend
