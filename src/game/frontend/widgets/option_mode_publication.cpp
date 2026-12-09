#include "game/frontend/language/language_services.h"
#include "game/frontend/widgets/option_scroll_screen.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned FindOrFallback(unsigned key);
void NFS_THISCALL StoreQuad_513140(void* self, unsigned first, unsigned second,
                                  unsigned third, unsigned fourth);
void NFS_THISCALL Push_56e300(void* self, void* value);

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

}

unsigned OptionScrollScreen::BeginModePublication() {
    // Hold the mode before clearing the publication flags. Providers in the
    // next stage may change the screen; they do not change this selection.
    const unsigned mode = field_25c;
    field_260 = 0;
    transientFlag = 1;
    return mode;
}

void OptionScrollScreen::PublishModeState(unsigned mode) {
    if (mode == 0u) {
        At<char>(this, 0x1ab) = 1;
    } else if (mode == 0x7567616du || mode == 0x66756c6cu) {
        const unsigned key = mode == 0x7567616du ? 0x331f4f58u : 0xd155595au;
        field_1c0 = ::nfs::frontend::FindOrFallback(key);
        field_1b4 = 0x417b2601u;
        field_1b8 = 0x023f1bfau;
        field_1bc = 0x023f1bfau;
        At<char>(this, 0x1b0) = 1;
        ++field_198;
    } else if (mode == 0x70617373u) {
        Global<unsigned>(NFS_AT(bss_0091CA74)) = 0u;
        const unsigned found = ::nfs::frontend::FindOrFallback(
            0xb5eaa702u);
        field_1b4 = 0x417b2601u;
        field_1b8 = 0xffffffffu;
        field_1bc = 0xffffffffu;
        field_1c0 = found;
        At<char>(this, 0x1b0) = 1;
    } else if (mode == 0x61737461u) {
        ::nfs::frontend::StoreQuad_513140(
            this, 0x417b2601u, 0x023f1bfau, 0x023f1bfau,
            ::nfs::frontend::FindOrFallback(0x1c098ddfu));
        ++field_198;
    } else if (mode == 0x696e7670u) {
        ::nfs::frontend::StoreQuad_513140(
            this, 0x417b2601u, 0xffffffffu, 0xffffffffu,
            ::nfs::frontend::FindOrFallback(0x4ad41e75u));
    } else {
        ::nfs::frontend::StoreQuad_513140(
            this, 0x417b2601u, 0x0b1fb0b6u, 0x0b1fb0b6u,
            ::nfs::frontend::FindOrFallback(0x4b5c9721u));
    }
}

void OptionScrollScreen::QueueModeRefresh() {
    // Read settings after all mode-specific callbacks and stores. The queue
    // receives the same opaque word 2, without acquiring a screen resource.
    ::nfs::frontend::Push_56e300(
        static_cast<unsigned char*>(Global<void*>(NFS_AT(bss_0091CF90))) + 0x134,
        reinterpret_cast<void*>(2u));
}

void OptionScrollScreen::ApplySelectedMode() {
    const unsigned mode = BeginModePublication();
    PublishModeState(mode);
    QueueModeRefresh();
}

// Original5220C0: ECX screen, no stack words, bare RET, void result.
void NFS_THISCALL OptionModePublicationEntry(void* self) {
    static_cast<OptionScrollScreen*>(self)->ApplySelectedMode();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005220c0, nfs::frontend::OptionModePublicationEntry);
NFS_DIAGNOSTIC_CODE(0x005220c0, nfs::frontend::OptionModePublicationEntry);
