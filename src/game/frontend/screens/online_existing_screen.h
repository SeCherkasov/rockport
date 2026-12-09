#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {

// Storage witnessed by this screen's own constructor, rows and notifications.
struct __attribute__((may_alias)) OnlineExistingScreen {
    BaseScreen base;
    unsigned char unk2C[8];
    union { void* volatile selectedWidget; void* volatile field_34; };
    unsigned char unk38[0xec];
    union { volatile unsigned nameIndex; volatile unsigned field_124; };
    union { volatile unsigned passwordIndex; volatile unsigned field_128; };
    union { char name[20]; volatile unsigned nameWords[5]; };
    union { char password[20]; volatile unsigned passwordWords[5]; };
    union { void* volatile nameRow; void* volatile field_154; };
    union { void* volatile passwordRow; void* volatile field_158; };
    union { volatile unsigned char confirming; volatile unsigned char field_15c; };
    unsigned char unk15D[3];

    static OnlineExistingScreen* __attribute__((noipa)) NFS_THISCALL Initialize(OnlineExistingScreen*, void* setup);
    static void __attribute__((naked, noipa)) NFS_THISCALL Destroy(OnlineExistingScreen*);
    static void NFS_THISCALL BuildRows(OnlineExistingScreen*);
    static void NFS_THISCALL Notify(OnlineExistingScreen*, unsigned, unsigned, unsigned, unsigned);
    // AL answers the credential check; high24 retain the native provider word.
    static unsigned NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        CheckLobbyLogin(OnlineExistingScreen*);
    static OnlineExistingScreen* __attribute__((naked, noipa)) NFS_THISCALL Delete(OnlineExistingScreen*, unsigned);
    static OnlineExistingScreen* __attribute__((naked, noipa)) Create(void*);

private:
    struct Construction;
    struct Rows;
    struct Creation;
    static void ConstructStorage(void*);
    static void ReleaseConstruction(void*);
    static void BuildRowsStorage(void*);
    static void ReleaseRow(void*);
    static unsigned BuildEditableRow(Rows&, unsigned kind);
    static void BuildFrame(Rows&, unsigned kind);
    static unsigned __attribute__((naked, noipa)) AskAndPost(OnlineExistingScreen*);
    static unsigned __attribute__((naked, noipa)) PostMissingCredentials(const char* package);
    static void CommitEditedValue(OnlineExistingScreen*, void* edited, bool password);
    static void Cancel(OnlineExistingScreen*);
    static void __attribute__((naked, noipa)) CopyInitialCredentials(OnlineExistingScreen*);
    static void* __attribute__((naked, noipa)) ConstructEditableRow(void* raw, unsigned kind);
    static unsigned __attribute__((naked, noipa)) AttachBuiltRow(Rows*, void*);
    static void __attribute__((naked, noipa)) PushBuiltFrame(Rows*, void*);
    static void __attribute__((naked, noipa)) PublishCaption(OnlineExistingScreen*, unsigned field, unsigned index, unsigned key);
    static void __attribute__((naked, noipa)) PostConfirmation(OnlineExistingScreen*);
    static void* __attribute__((naked, noipa)) MeasureEditedText(const char*, int* length);
    static OnlineExistingScreen* __attribute__((noipa)) DeleteArguments(OnlineExistingScreen*, const volatile unsigned char* flags);
    static OnlineExistingScreen* CreateArguments(const volatile unsigned* setupCell);
    static void CreateStorage(void*);
    static void ReleaseCreation(void*);
};
#define EXISTING_OFFSET(field, offset) static_assert(offsetof(OnlineExistingScreen, field) == offset)
EXISTING_OFFSET(selectedWidget, 0x34);
EXISTING_OFFSET(nameIndex, 0x124);
EXISTING_OFFSET(passwordIndex, 0x128);
EXISTING_OFFSET(name, 0x12c);
EXISTING_OFFSET(password, 0x140);
EXISTING_OFFSET(nameRow, 0x154);
EXISTING_OFFSET(passwordRow, 0x158);
EXISTING_OFFSET(confirming, 0x15c);
#undef EXISTING_OFFSET
static_assert(sizeof(OnlineExistingScreen) == 0x160);

}  // namespace nfs::frontend
