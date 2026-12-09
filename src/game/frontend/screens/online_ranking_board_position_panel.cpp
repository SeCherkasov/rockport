#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/online_ranking_board.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/widgets/feobject.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned HashUpperUnsigned(const char* text); }
namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

    using FormatFn = int(char*, unsigned, const char*, ...);
    using HashFn = unsigned(const char*);

}  // namespace

// Borrowed board plus uninitialized POS scratch. Keep this context in the
// public operation through all heading/note/column callbacks; no board layout.
struct OnlineRankingBoard::PositionPanelPublication {
    Class_0089F044* self;
    char text[8];

    void PublishHeadings();
    void SelectOrRetireNote();
    void PublishColumns();
};

// Kind is held for the first heading; the second heading rereads the board.
void OnlineRankingBoard::PositionPanelPublication::PublishHeadings() {
    const int kind = self->field_30;
    if (kind == 0) {
        ::nfs::frontend::language::SetObjectTextKey(self->field_10, 0x116d2d5cu,
                                          0x034fa2c1u);
    } else if (kind == 1) {
        ::nfs::frontend::language::SetObjectTextKey(self->field_10, 0x116d2d5cu,
                                          0xb94fd70eu);
    } else if (kind == 2) {
        ::nfs::frontend::language::SetObjectTextKey(self->field_10, 0x116d2d5cu,
                                          0x6f547e4cu);
    }

    ::nfs::frontend::language::SetObjectTextKey(
        self->field_10, 0x2caec5d0u,
        reinterpret_cast<const unsigned*>(NFS_AT(data_008F33D8))[self->field_350]);

}

// Preserve the below-window/visible/hidden distinction and the held panel/name
// across the same callbacks. Only the visible branch posts instead of drops.
void OnlineRankingBoard::PositionPanelPublication::SelectOrRetireNote() {
    const char* const numbered = reinterpret_cast<const char*>(NFS_AT(rdata_0089C32C));  // "POS%d"
    void* panel = nullptr;
    unsigned name = 0;
    bool drop = true;

    const int position = At<int>(self, 0x358);
    if (position < 2) {
        ::nfs::CodeAt<FormatFn>(0x004647e0u)(text, 8, numbered, position + 1);
        panel = self->field_10;
        name = ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(text);
    } else {
        const int first = self->field_3c;
        if (first + 2 > position || position > first + 5) {
            panel = self->field_10;
            // "HIDE"
            name = ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(
                reinterpret_cast<const char*>(NFS_AT(rdata_0089E384)));
        } else {
            ::nfs::CodeAt<FormatFn>(0x004647e0u)(text, 8, numbered,
                                                 position - first + 1);
            panel = self->field_10;
            name = ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(text);
            ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
                static_cast<const char*>(panel), 0x9321399cu, name, 1);
            drop = false;
        }
    }

    if (drop && panel != nullptr) {
        void* const holder = ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(panel));
        if (holder != nullptr) {
            void* const group =
                static_cast<FEPackage*>(holder)->FindObjectByHash(0x9321399cu);
            if (group != nullptr) {
                void* const note = static_cast<FEObject*>(group)->FindScript(
                    reinterpret_cast<const void*>(name));
                if (note != nullptr) {
                    static_cast<FEObject*>(group)->MakeScriptCurrent(note, 0);
                    At<int>(note, 0x10) = 0;
                }
            }
        }
    }

}

// Each text publication can mutate the board: reread row/kind/name per column.
void OnlineRankingBoard::PositionPanelPublication::PublishColumns() {
    const unsigned* const columns[4] = {
        reinterpret_cast<const unsigned*>(NFS_AT(data_008F3378)),
        reinterpret_cast<const unsigned*>(NFS_AT(data_008F3384)),
        reinterpret_cast<const unsigned*>(NFS_AT(data_008F3390)),
        reinterpret_cast<const unsigned*>(NFS_AT(data_008F339C)),
    };
    static const unsigned keys[4] = {0x30ee5e68u, 0x1d303349u, 0x0972082au,
                                     0xf5b3dd0bu};
    for (int column = 0; column < 4; ++column) {
        const int row = self->field_3c * 3 + self->field_30;
        ::nfs::frontend::language::SetObjectTextKey(self->field_10, keys[column],
                                          columns[column][row]);
    }
}

// Original 0x541C30 whole-board ECX, void/RET0. Unknown358 stays signed raw
// borrowed access. Private stages use ordinary C++; scratch lives until return.
void NFS_THISCALL OnlineRankingBoard::RefreshPositionPanel(Class_0089F044* self) {
    PositionPanelPublication publication;
    publication.self = self;
    publication.PublishHeadings();
    publication.SelectOrRetireNote();
    publication.PublishColumns();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00541C30, nfs::frontend::OnlineRankingBoard::RefreshPositionPanel);
NFS_DIAGNOSTIC_CODE(0x00541C30, nfs::frontend::OnlineRankingBoard::RefreshPositionPanel);
