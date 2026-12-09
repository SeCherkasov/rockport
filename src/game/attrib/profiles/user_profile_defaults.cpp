#include "game/frontend/career/career_settings.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/attrib/profiles/licensed_music_catalogue.h"
#include "game/frontend/legacy/eastereggs.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned NFS_REGPARM3 FindByHash(unsigned, unsigned);
void NFS_THISCALL Init_56d660(void*);
}
namespace nfs::attrib {
namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
template<class T> volatile T& Borrow(T& value) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(&value);
}
// The once-only mark and the sixty-three twelve-byte slots
// the tail looks for a free one in.
constexpr auto kBuilt = NFS_DATA_LOCATION(bss_0091DCB0);
constexpr auto kHolder = NFS_DATA_LOCATION(bss_0091CF90);
constexpr auto kSlots = [] { return ::nfs::frontend::CareerMarkerRecordAddress(); };
constexpr unsigned kSlotsBytes = 0x2f4u;

} // namespace

struct UserProfile::DefaultOperation {
    UserProfile* self;
    int reduced;
    LicensedMusicCatalogue catalogue;
    DefaultOperation(UserProfile* value, int mode, volatile unsigned* cells)
        : self(value), reduced(mode), catalogue(cells) {}

    void ResetNameAndSlots() {
        // 0x005AB47B and 0x005AB4C2 -- the same eight words cleared on both paths,
        // the inlined constructor of the name field.
        for (unsigned word = 0; word < 8u; ++word) {
            At<unsigned>(self, word * 4u) = 0;
        }

        const unsigned key = reduced != 0 ? 0x7b070985u : 0x7b070984u;
        const char* text = reinterpret_cast<const char*>(
            ::nfs::frontend::FindByHash(0, key));
        if (text == nullptr) {
            text = reinterpret_cast<const char*>(
                ::nfs::frontend::FindByHash(0, 0x9bb9ccc3u));
        }

        // 0x005AB4AC..0x005AB50F -- through a local and only then into the field.
        char scratch[0x20];
        str::CopyN(scratch, text, 0x20);
        str::CopyN(self->name, scratch, 0x20);

        Borrow(self->loaded) = 0;
        frontend::FEPlayerCarDB::Reset(&self->carDatabase);

    }

    void ResetCareerAndMusic() {
        frontend::Init_56d660(&self->displaySettings);
        frontend::CareerSettings::ResetMessages(&self->career);
        ZeroWordsBlock(self->pursuitHistory, sizeof(self->pursuitHistory) / sizeof(unsigned));
        // Native5AB54B reads this byte before clearing self90DC at5AB551.
        const unsigned char built = Global<unsigned char>(NFS_LOCATION_ADDRESS(kBuilt));
        Borrow(self->unk_90dc) = 0;
        if (built == 0) {
            Global<unsigned char>(NFS_LOCATION_ADDRESS(kBuilt)) = 1;
            catalogue.Rebuild();
        }
        catalogue.PublishKinds(self->licensedMusic);
    }

    void ApplyInitialFlags() {
        // 0x005AB856.
        if (frontend::EasterEggs::HasFlag(4)) {
            void* const owner = At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kHolder)), 0x10);
            if (((At<unsigned>(owner, 0xac) >> 0x12) & 1u) == 0) {
                At<unsigned>(owner, 0xac) |= 0x40000u;
            }
        }

        // 0x005AB887 -- the same object again, this time through ecx.
        if (((Borrow(self->career.field_4) >> 0x11) & 1u) == 0 &&
            frontend::EasterEggs::HasFlag(5)) {
            // 0x005AB8A4 -- the first free twelve-byte slot takes {2, 0, 1}. When
            // there is none the flag below is still set, which is what the jump at
            // 0x005AB8BB does.
            const unsigned slots = ::nfs::Opaque(NFS_LOCATION_ADDRESS(kSlots));
            for (unsigned offset = 0; offset < kSlotsBytes; offset += 0xcu) {
                if (Global<unsigned>(slots + offset) == 0) {
                    Global<unsigned>(slots + offset) = 2;
                    Global<unsigned>(slots + offset + 4u) = 0;
                    Global<unsigned>(slots + offset + 8u) = 1;
                    break;
                }
            }
            Borrow(self->career.field_4) |= 0x20000u;
        }
    }

    static void Execute(void* payload) {
        auto& operation = *static_cast<DefaultOperation*>(payload);
        operation.ResetNameAndSlots();
        if (operation.reduced == 0) operation.ResetCareerAndMusic();
        operation.ApplyInitialFlags();
    }
    static void Cleanup(void* payload) {
        auto& operation = *static_cast<DefaultOperation*>(payload);
        operation.catalogue.Unwind();
    }
};

void UserProfile::DefaultBorrowed(UserProfile* self, int reduced, volatile unsigned* arguments) {
    static_assert(sizeof(DefaultOperation) == 0x38);
    DefaultOperation operation{self, reduced, arguments};
    platform::RunWithRuntimeCleanup(DefaultOperation::Execute, DefaultOperation::Cleanup, &operation);
}
void NFS_THISCALL UserProfile::Default(UserProfile*, int, int) {
    asm volatile("movl 4(%%esp),%%eax\n\tleal 4(%%esp),%%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
        "addl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $8"
        :: "i"(&DefaultBorrowed) : "memory");
}
} // namespace nfs::attrib
NFS_BIND_CODE(0x005ab450, nfs::attrib::UserProfile::Default);
NFS_DIAGNOSTIC_CODE(0x005ab450, nfs::attrib::UserProfile::Default);
