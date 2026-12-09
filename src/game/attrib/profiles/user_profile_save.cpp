#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/career/career_settings.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/settings/option_records.h"
#include "game/input/bindings/action_binding_runtime.h"
#include "game/save/profile_buffer.h"
#include "core/fill.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
namespace {
template<class T> volatile T& Cell(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
void* Pointer(unsigned value) { return reinterpret_cast<void*>(value); }
}

class UserProfile::SaveOperation {
public:
    SaveOperation(UserProfile& profile, void* buffer, unsigned size)
        : profile_(&profile), start_(reinterpret_cast<unsigned>(buffer)), size_(size) {}

    unsigned Run() {
        InitializeImage();
        WriteProfileFields();
        WriteSessionTail();
        return PublishSignature();
    }

private:
    void InitializeImage() {
        end_ = start_ + size_;
        FillBlock(Pointer(start_), 0, size_);
        body_ = start_ + 0x10u;
        cursor_ = start_;
        if (body_ <= end_) {
            Cell<unsigned>(start_) = 0;
            Cell<unsigned>(start_ + 4) = 0;
            Cell<unsigned>(start_ + 8) = 0;
            Cell<unsigned>(start_ + 12) = 0;
            cursor_ = body_;
        }
    }

    void WriteProfileFields() {
        cursor_ = reinterpret_cast<unsigned>(
            profile_->career.SaveProfile(Pointer(cursor_), Pointer(end_)));
        if (cursor_ + 4u <= end_) {
            const unsigned global = Cell<unsigned>(NFS_AT(bss_0091CF90));
            Cell<unsigned>(cursor_) = Cell<unsigned>(global + 8);
            cursor_ += 4;
        }
        if (cursor_ + 0x20u <= end_) {
            CopyWords(Pointer(cursor_), profile_->name, 8);
            cursor_ += 0x20;
        }
        if (cursor_ + 0xf0u <= end_) {
            CopyWords(Pointer(cursor_), profile_->licensedMusic, 0x3c);
            cursor_ += 0xf0;
        }
        if (cursor_ + 0x84u <= end_) {
            CopyWords(Pointer(cursor_), &profile_->displaySettings, 0x21);
            cursor_ += 0x84;
        }
        cursor_ = reinterpret_cast<unsigned>(
            frontend::FEPlayerCarDB::WriteImage(
                &profile_->carDatabase, Pointer(cursor_), end_));
        if (cursor_ + 1u <= end_) {
            Cell<unsigned char>(cursor_) = static_cast<volatile UserProfile*>(profile_)->unk_90dc;
            ++cursor_;
        }
        if (cursor_ + 0xbd8u <= end_) {
            CopyWords(Pointer(cursor_), profile_->pursuitHistory, 0x2f6);
            cursor_ += 0xbd8;
        }
    }

    void WriteSessionTail() {
        unsigned global = Cell<unsigned>(NFS_AT(bss_0091CF90));
        for (unsigned offset = 0; offset < 0x108u; offset += 0x18u) {
            const unsigned word = Cell<unsigned>(global + 0x2cu + offset);
            if (cursor_ + 4u <= end_) {
                Cell<unsigned>(cursor_) = word;
                global = Cell<unsigned>(NFS_AT(bss_0091CF90));
                cursor_ += 4;
            }
        }
        const auto* const online =
            reinterpret_cast<const frontend::OnlineSettings*>(global + 0x134u);
        cursor_ = reinterpret_cast<unsigned>(online->WriteProfileTail(Pointer(cursor_)));
        cursor_ = reinterpret_cast<unsigned>(input::ActionBindingTable::WriteProfile(
            reinterpret_cast<unsigned char*>(cursor_), reinterpret_cast<unsigned char*>(end_)));
    }

    unsigned PublishSignature() {
        return save::ProfileSignature::Sign(
            Pointer(body_), Pointer(cursor_), size_ - 32u, Pointer(end_));
    }

    UserProfile* profile_;
    unsigned start_;
    unsigned size_;
    unsigned body_;
    unsigned end_;
    unsigned cursor_;
};

unsigned UserProfile::WriteImage(void* buffer, unsigned size) {
    SaveOperation operation(*this, buffer, size);
    return operation.Run();
}
}  // namespace nfs::attrib
