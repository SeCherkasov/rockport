#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/frontend/career/career_settings.h"
#include "game/frontend/legacy/eastereggs.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/settings/option_records.h"
#include "game/input/bindings/action_binding_runtime.h"
#include "game/save/profile_buffer.h"
#include "core/fill.h"
#include "core/hash.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
unsigned NFS_THISCALL Reserve_576c50(void* self, void* first, void* second);
}
namespace nfs::message {
void* NFS_THISCALL MControlPathfinder_MControlPathfinder(
    void*, unsigned char, unsigned, unsigned, unsigned);
}
namespace nfs::audio {
unsigned NFS_THISCALL PublishOnHeldOrReset(void*, unsigned);
int NFS_THISCALL Bind_4aecb0(void*, void*, unsigned);
}

namespace nfs::attrib {
namespace {
template<class T> volatile T& Cell(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
void* Pointer(unsigned value) { return reinterpret_cast<void*>(value); }
unsigned Address(const void* value) { return reinterpret_cast<unsigned>(value); }
}

// A short image skips each absent field; it does not roll back prior writes.
class UserProfile::LoadOperation {
public:
    LoadOperation(UserProfile& profile, unsigned char* buffer, unsigned size,
                  unsigned announce, unsigned slot)
        : profile_(&profile), size_(size), announce_(announce), slot_(slot),
          body_(Address(buffer) + 0x10u), cursor_(body_), end_(Address(buffer) + size) {}

    bool Run() {
        ReadHeader();
        if (!VersionMatches()) return false;
        ReadProfileFields();
        ReadSessionTail();
        if (!SignatureMatches()) return false;
        PublishLoadedProfile();
        return true;
    }

private:
    unsigned Manager() const { return Cell<unsigned>(NFS_AT(bss_0091CF90)); }

    void ReadHeader() {
        if (slot_ != 0) {
            cursor_ += 0x59f9u;
            return;
        }
        cursor_ = Address(profile_->career.LoadProfile(
                reinterpret_cast<unsigned char*>(cursor_),
                reinterpret_cast<unsigned char*>(end_)));
        auto& flags = static_cast<volatile UserProfile*>(profile_)->career.field_4;
        const unsigned headerFlags = flags;
        if (((headerFlags >> 0x11) & 1u) == 0u &&
            frontend::EasterEggs::HasFlag(5)) {
            frontend::Reserve_576c50(Pointer(::nfs::frontend::CareerMarkerRecordAddress()), Pointer(2), nullptr);
            const unsigned freshFlags = flags;
            flags = freshFlags | 0x20000u;
        }
    }

    bool VersionMatches() {
        const unsigned version = cursor_ + 4u > end_
            ? announce_ : Cell<unsigned>(cursor_);
        const unsigned manager = Manager();
        return version == Cell<unsigned>(manager + 8u);
    }

    void ReadProfileFields() {
        const unsigned name = cursor_ + 4u;
        const unsigned afterName = name + 0x20u;
        if (afterName <= end_) CopyWords(profile_->name, Pointer(name), 8);
        cursor_ = afterName;
        if (slot_ == 0 && cursor_ + 0xf0u <= end_)
            CopyWords(profile_->licensedMusic, Pointer(cursor_), 0x3c);
        cursor_ += 0xf0u;
        if (cursor_ + 0x84u <= end_)
            CopyWords(&profile_->displaySettings, Pointer(cursor_), 0x21);
        cursor_ += 0x84u;
        // The car image is always read, regardless of capacity.
        cursor_ = Address(frontend::FEPlayerCarDB::ReadImage(
            &profile_->carDatabase, Pointer(cursor_), end_));
        if (frontend::EasterEggs::HasFlag(4)) {
            const unsigned manager = Manager();
            const unsigned owner = Cell<unsigned>(manager + 0x10u);
            const unsigned flags = Cell<unsigned>(owner + 0xacu);
            if (((flags >> 0x12) & 1u) == 0u)
                Cell<unsigned>(owner + 0xacu) = Cell<unsigned>(owner + 0xacu) | 0x40000u;
        }
        const unsigned afterByte = cursor_ + 1u;
        if (afterByte <= end_)
            static_cast<volatile UserProfile*>(profile_)->unk_90dc = Cell<unsigned char>(cursor_);
        cursor_ = afterByte;
        if (cursor_ + 0xbd8u <= end_)
            CopyWords(profile_->pursuitHistory, Pointer(cursor_), 0x2f6);
        cursor_ += 0xbd8u;
    }

    void ReadSessionTail() {
        unsigned word = announce_;
        for (unsigned offset = 0; offset < 0x108u; offset += 0x18u) {
            if (cursor_ + 4u <= end_) word = Cell<unsigned>(cursor_);
            cursor_ += 4u;
            const unsigned manager = Manager();
            const unsigned row = manager + 0x1cu + offset;
            Cell<unsigned>(row + slot_ * 4u + 0x10u) = word;
        }
        const unsigned manager = Manager();
        auto* const online = reinterpret_cast<frontend::OnlineSettings*>(manager + 0x134u);
        auto* const current = static_cast<unsigned char*>(online->ReadProfileTail(Pointer(cursor_)));
        cursor_ = Address(input::ActionBindingTable::ReadProfile(
            current, reinterpret_cast<unsigned char*>(end_)));
    }

    bool SignatureMatches() {
        return save::ProfileSignature::Matches(Pointer(body_), Pointer(cursor_), size_ - 0x20u);
    }

    void PublishLoadedProfile() {
        const auto announce = static_cast<unsigned char>(announce_);
        static_cast<volatile UserProfile*>(profile_)->loaded = 1u;
        if (announce == 0) return;
        auto& audioOption = static_cast<volatile UserProfile*>(profile_)->displaySettings.unk_4c;
        const unsigned previous = audioOption;
        const unsigned firstOwner = Cell<unsigned>(NFS_AT(bss_00911FA8));
        audioOption = audio::PublishOnHeldOrReset(Pointer(firstOwner), previous);
        const unsigned freshOwner = Cell<unsigned>(NFS_AT(bss_00911FA8));
        audio::Bind_4aecb0(Pointer(freshOwner), &profile_->displaySettings.unk_28, 0xbf800000u);
        const unsigned name = HashString_5cc240(
            reinterpret_cast<const char*>(NFS_AT(rdata_00899B70)));
        alignas(unsigned) unsigned char event[0x20];
        void* const built = message::MControlPathfinder_MControlPathfinder(event, 1, 0, 0, 0);
        Cell<unsigned>(Address(built) + 4u) = name;
        frontend::Hermes_Message_Deliver(built);
    }

    UserProfile* profile_;
    unsigned size_;
    unsigned announce_;
    unsigned slot_;
    unsigned body_;
    unsigned cursor_;
    unsigned end_;
};

bool UserProfile::ReadImage(unsigned char* buffer, unsigned size, unsigned announce, unsigned slot) {
    LoadOperation operation(*this, buffer, size, announce, slot);
    return operation.Run();
}
}  // namespace nfs::attrib
