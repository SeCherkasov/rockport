#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/icon_scroller.h"

namespace nfs::frontend {
void NFS_THISCALL HandleListPageMessage_587d30(void*, unsigned, void*, unsigned, unsigned);
void NFS_THISCALL IconScrollerMenu_RememberMessage_573840(void*, unsigned, unsigned, unsigned, unsigned);
int NFS_THISCALL Handle_573810(void*, unsigned, int);
void* NFS_THISCALL AppendThenSetField_573960(void*, void*);

// Observed screen prefix, including the embedded scroller; allocation is external.
struct __attribute__((may_alias)) IconScrollerMenu {
    union {
        struct {
            BaseScreen base;
            IconScroller scroller;
            unsigned char cursorAnnounced;
            unsigned char active;
            unsigned char unk_12a[2];
            void* label;
            void* labelShadow;
            void* description;
            unsigned pendingMessage;
            unsigned pendingFirst;
            unsigned pendingSecond;
            unsigned pendingThird;
        };
        struct {
            unsigned char pad_0[0x10];
            const char* field_10;
            unsigned char pad_14[0x24];
            void* field_38;
            void* field_3c;
            unsigned char pad_40[0x14];
            unsigned char field_54;
            unsigned char field_55;
            unsigned char pad_56[1];
            unsigned char field_57;
            unsigned char pad_58[0xb8];
            unsigned field_110;
            unsigned field_114;
            unsigned char field_118;
            unsigned char field_119;
            unsigned char field_11a;
            unsigned char pad_11b[0xd];
            unsigned char field_128;
            unsigned char pad_129[3];
            void* field_12c;
            void* field_130;
            void* field_134;
            unsigned field_138;
            unsigned char pad_13c[4];
            unsigned field_140;
            unsigned field_144;
        };
        struct {
            unsigned char unk_0[0x110];
            unsigned selectionWord;
            unsigned previousSelectionWord;
            unsigned char selectionRequested;
            unsigned char selectionPending;
            unsigned char selectionRestored;
        };
    };

    void Initialize(void* setup);
    unsigned Destroy();
    static unsigned NFS_THISCALL DestroyStorage(IconScrollerMenu*);
    static IconScrollerMenu* NFS_THISCALL DeleteStorage(IconScrollerMenu*, unsigned)
        __attribute__((naked, noipa));
    int FilterAction(unsigned key, const int& fallback);
    void RememberMessage(unsigned message, unsigned first, unsigned second, unsigned third);
    void Refresh();
    void* AppendOption(void* item);
    void AppendWidget();
    void HandleMessage(unsigned message, void* first, unsigned second, unsigned third);

private:
    void* AppendOptionArgument(void* const& item);
    friend void* NFS_THISCALL AppendThenSetField_573960(void*, void*);
    void RememberMessageArguments(const unsigned& message, const unsigned& first,
                                  const unsigned& second, const unsigned& third);
    void HandleMessageArguments(const unsigned& message, void*& first,
                                unsigned& second, unsigned& third);
    friend void NFS_THISCALL IconScrollerMenu_RememberMessage_573840(
        void*, unsigned, unsigned, unsigned, unsigned);
    friend void NFS_THISCALL HandleListPageMessage_587d30(
        void*, unsigned, void*, unsigned, unsigned);

    using Word __attribute__((may_alias)) = unsigned;
    using Float __attribute__((may_alias)) = float;
    template <class T> static volatile T& At(void* base, unsigned offset) {
        return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
    }
    template <class Fn> static Fn* Slot(void* object, unsigned offset) {
        void* const table = At<void*>(object, 0);
        return At<Fn*>(table, offset);
    }
};
static_assert(sizeof(IconScrollerMenu) == 0x148);
static_assert(offsetof(IconScrollerMenu, scroller) == 0x2c);
static_assert(offsetof(IconScrollerMenu, field_38) == 0x38);
static_assert(offsetof(IconScrollerMenu, field_54) == 0x54);
static_assert(offsetof(IconScrollerMenu, selectionWord) == 0x110);
static_assert(offsetof(IconScrollerMenu, cursorAnnounced) == 0x128);
static_assert(offsetof(IconScrollerMenu, label) == 0x12c);
static_assert(offsetof(IconScrollerMenu, pendingMessage) == 0x138);
static_assert(offsetof(IconScrollerMenu, pendingThird) == 0x144);
}  // namespace nfs::frontend
