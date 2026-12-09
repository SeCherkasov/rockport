#include "game/frontend/online/account_registration_detail.h"

namespace nfs::frontend {
using namespace account_registration_detail;
namespace {
constexpr int kMinimumLength = 4;
constexpr int kMaximumLength = 16;
unsigned EmptyName() { return NFS_AT(sharedZeroSentinel); }
}

bool OnlineAccountRegistrationScreen::ValidateEnteredFields(const volatile unsigned* recordCell) {
    EnteredFields* const fields = Fields();
    auto* const live = static_cast<volatile OnlineAccountRegistrationScreen*>(this);
    if (At<unsigned char>(fields) == 0 || At<unsigned char>(fields, 0x40) == 0 ||
        At<unsigned char>(fields, 0x60) == 0 || At<unsigned char>(fields, 0x80) == 0) {
        void* const package = live->menu.package;
        const unsigned explanation = FindOrFallback(0xa5cf4291u);
        ShowOneButton_598a30(
            reinterpret_cast<unsigned>(package), EmptyName(), 1, 0x417b2601u,
            0xffffffffu, explanation);
        return false;
    }
    const int passwordResult = Validate_512a90(fields);
    if (passwordResult == 1 || passwordResult == 4) {
        const unsigned key = passwordResult == 1 ? 0xff99d845u : 0xa8da51cfu;
        void* const package = live->menu.package;
        const unsigned explanation = FindOrFallback(key);
        ShowOneButton_598970(
            reinterpret_cast<unsigned>(package), EmptyName(), 1, 0x417b2601u,
            0xffffffffu, 0xffffffffu, explanation);
        return false;
    }

    // 512d2a reads the actual argument only after the password callback.
    const char* const userName = Text(*recordCell);
    // Native signed branches interpret the complete unsigned length word as signed.
    if (__builtin_bit_cast(int, str::Length(userName)) < kMinimumLength ||
        __builtin_bit_cast(int, str::Length(userName)) > kMaximumLength) {
        PostText_598700(
            reinterpret_cast<unsigned>(live->menu.package), EmptyName(), 1, 0x4da10f66u,
            kMinimumLength, kMaximumLength);
        return false;
    }
    const char character = __builtin_bit_cast(char, At<unsigned char>(userName));
    if (static_cast<unsigned char>(IsAsciiDigit_5afad0(character)) != 0) {
        PostText_598700(reinterpret_cast<unsigned>(live->menu.package), EmptyName(), 1, 0x536c452du);
        return false;
    }
    const char* const password = userName + 0x40;
    if (__builtin_bit_cast(int, str::Length(password)) < kMinimumLength ||
        __builtin_bit_cast(int, str::Length(password)) > kMaximumLength) {
        PostText_598700(
            reinterpret_cast<unsigned>(live->menu.package), EmptyName(), 1, 0xd29a1a18u,
            kMinimumLength, kMaximumLength);
        return false;
    }
    if (CheckAtAndDot_512ae0(userName + 0x80)) {
        return true;
    }
    PostText_598700(reinterpret_cast<unsigned>(live->menu.package), EmptyName(), 1, 0x7e77208cu);
    return false;
}
}  // namespace nfs::frontend
