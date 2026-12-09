#include "game/input/bindings/action_binding_storage.h"

#include "core/original_data/copy.h"

namespace nfs::input {

// Action names retain their existing symbols in the copied RDATA.
extern const char kNameGAME_ACTION_GAS[] __asm__("rdata_008A5A98");
extern const char kNameGAME_ACTION_BRAKE[] __asm__("rdata_008A5A84");
extern const char kNameGAME_ACTION_STEERLEFT[] __asm__("rdata_008A5A6C");
extern const char kNameGAME_ACTION_STEERRIGHT[] __asm__("rdata_008A5A54");
extern const char kNameGAME_ACTION_HANDBRAKE[] __asm__("rdata_008A5A3C");
extern const char kNameGAME_ACTION_GAMEBREAKER[] __asm__("rdata_008A5A24");
extern const char kNameGAME_ACTION_NOS[] __asm__("rdata_008A5A14");
extern const char kNameGAME_ACTION_SHIFTDOWN[] __asm__("rdata_008A59FC");
extern const char kNameGAME_ACTION_SHIFTUP[] __asm__("rdata_008A59E8");
extern const char kNameGAME_ACTION_RESET[] __asm__("rdata_008A59D4");
extern const char kNameHUDACTION_ENGAGE_EVENT[] __asm__("rdata_008A62A8");
extern const char kNameHUDACTION_PAD_DOWN[] __asm__("rdata_008A6280");
extern const char kNameHUDACTION_PAD_LEFT[] __asm__("rdata_008A6294");
extern const char kNameHUDACTION_PAD_RIGHT[] __asm__("rdata_008A626C");
extern const char kNameFE_ACTION_B2[] __asm__("rdata_008A59C4");
extern const char kNameCAM_ACTION_CHANGE[] __asm__("rdata_008A59B0");
extern const char kNameCAM_ACTION_LOOKBACK[] __asm__("rdata_008A599C");
extern const char kNameCAM_ACTION_PULLBACK[] __asm__("rdata_008A5988");
extern const char kNameHUDACTION_PAUSEREQUEST[] __asm__("rdata_008A62C0");
extern const char kNameFE_ACTION_LEFT[] __asm__("rdata_008A5978");
extern const char kNameFE_ACTION_RIGHT[] __asm__("rdata_008A5968");
extern const char kNameFE_ACTION_UP[] __asm__("rdata_008A5958");
extern const char kNameFE_ACTION_DOWN[] __asm__("rdata_008A5948");
extern const char kNameHUDACTION_SKIPNIS[] __asm__("rdata_008A6258");
extern const char kNameHUDACTION_NEXTSONG[] __asm__("rdata_008A6244");
extern const char kNameSC_W[] __asm__("rdata_008A5940");
extern const char kNameSC_A[] __asm__("rdata_008A5938");
extern const char kNameSC_S[] __asm__("rdata_008A5930");
extern const char kNameSC_D[] __asm__("rdata_008A5928");
extern const char kNameFE_ACTION_RTRIGGER[] __asm__("rdata_008A5914");
extern const char kNameFE_ACTION_LTRIGGER[] __asm__("rdata_008A5900");
extern const char kNameSC_BACKSLASH[] __asm__("rdata_008A58F0");
extern const char kNameFE_ACTION_ACCEPT[] __asm__("rdata_008A58DC");
extern const char kNameFE_ACTION_CANCEL[] __asm__("rdata_008A58C8");
extern const char kNameFE_ACTION_START[] __asm__("rdata_008A58B8");
extern const char kNameFE_ACTION_LTRIG[] __asm__("rdata_008A58A8");
extern const char kNameFE_ACTION_RTRIG[] __asm__("rdata_008A5898");
extern const char kNameFE_ACTION_B0[] __asm__("rdata_008A5888");
extern const char kNameFE_ACTION_B1[] __asm__("rdata_008A5878");
extern const char kNameFE_ACTION_B3[] __asm__("rdata_008A5868");
extern const char kNameFE_ACTION_B4[] __asm__("rdata_008A5858");
extern const char kNameFE_ACTION_B5[] __asm__("rdata_008A5848");
extern const char kNameDEBUG_ACTION_TOGGLECAM[] __asm__("rdata_008A5830");
extern const char kNameDEBUG_ACTION_TOGGLECARCOLOR[] __asm__("rdata_008A5814");
extern const char kNameSC_Z[] __asm__("rdata_008A580C");
extern const char kNameSC_X[] __asm__("rdata_008A5804");
extern const char kNameSC_C[] __asm__("rdata_008A57FC");
extern const char kNameSC_V[] __asm__("rdata_008A57F4");
extern const char kNameSC_F1[] __asm__("rdata_008A57EC");
extern const char kNameSC_MINUS[] __asm__("rdata_008A57E0");
extern const char kNameSC_EQUALS[] __asm__("rdata_008A57D4");
extern const char kNameSC_LBRACKET[] __asm__("rdata_008A57C8");
extern const char kNameSC_RBRACKET[] __asm__("rdata_008A57BC");
extern const char kNameSC_LALT[] __asm__("rdata_008A57B4");
extern const char kNameSC_RALT[] __asm__("rdata_008A57AC");
extern const char kNameSC_NUMPADENTER[] __asm__("rdata_008A579C");
extern const char kNameSC_PAGEUP[] __asm__("rdata_008A5790");
extern const char kNameSC_PAGEDOWN[] __asm__("rdata_008A5784");
extern const char kNameSC_RETURN[] __asm__("rdata_008A5778");
extern const char kNameSC_ESCAPE[] __asm__("rdata_008A576C");
extern const char kNameSC_SPACE[] __asm__("rdata_008A5760");
extern const char kNameSC_INSERT[] __asm__("rdata_008A5754");
extern const char kNameSC_BACK[] __asm__("rdata_008A574C");
extern const char kNameSC_NUMPAD1[] __asm__("rdata_008A5740");
extern const char kNameSC_NUMPAD2[] __asm__("rdata_008A5734");
extern const char kNameSC_NUMPAD3[] __asm__("rdata_008A5728");
extern const char kNameSC_NUMPAD4[] __asm__("rdata_008A571C");
extern const char kNameSC_NUMPAD5[] __asm__("rdata_008A5710");
extern const char kNameSC_NUMPAD6[] __asm__("rdata_008A5704");
extern const char kNameSC_NUMPAD7[] __asm__("rdata_008A56F8");
extern const char kNameSC_NUMPAD8[] __asm__("rdata_008A56EC");
extern const char kNameSC_NUMPAD9[] __asm__("rdata_008A56E0");
extern const char kNameSC_NUMPAD0[] __asm__("rdata_008A56D4");
extern const char kNameSC_DECIMAL[] __asm__("rdata_008A56C8");
extern const char kNameSC_SUBTRACT[] __asm__("rdata_008A56BC");
// The SC_ADD string starts two bytes into its existing label.
extern const char kNameSC_ADD[] __asm__("rdata_008A56B2");

// The source table of 76 scan-code and pad binding records at 0x008F6D80.
NFS_COPY_DATA(0x008F6D80)
constinit ActionBindingTable NFS_COPY_NAME(defaultActionBindings) = {{
    {kNameGAME_ACTION_GAS, {{1, 0xc8, 0}, {}}, {{}, {}}},
    {kNameGAME_ACTION_BRAKE, {{1, 0xd0, 0}, {}}, {{}, {}}},
    {kNameGAME_ACTION_STEERLEFT, {{1, 0xcb, 0}, {}}, {{}, {}}},
    {kNameGAME_ACTION_STEERRIGHT, {{1, 0xcd, 0}, {}}, {{}, {}}},
    {kNameGAME_ACTION_HANDBRAKE, {{1, 0x39, 0}, {}}, {{}, {}}},
    {kNameGAME_ACTION_GAMEBREAKER, {{1, 0x9d, 0}, {1, 0x22, 0}}, {{}, {}}},
    {kNameGAME_ACTION_NOS, {{1, 0x38, 0}, {1, 0x2d, 0}}, {{}, {}}},
    {kNameGAME_ACTION_SHIFTDOWN, {{1, 0x1d, 0}, {}}, {{}, {}}},
    {kNameGAME_ACTION_SHIFTUP, {{1, 0x2a, 0}, {}}, {{}, {}}},
    {kNameGAME_ACTION_RESET, {{1, 0x13, 0}, {}}, {{}, {}}},
    {kNameHUDACTION_ENGAGE_EVENT, {{1, 0x1c, 0}, {}}, {{}, {}}},
    {kNameHUDACTION_PAD_DOWN, {{1, 0x30, 0}, {}}, {{}, {}}},
    {kNameHUDACTION_PAD_LEFT, {{1, 0x32, 0}, {}}, {{}, {}}},
    {kNameHUDACTION_PAD_RIGHT, {{1, 0xf, 0}, {}}, {{}, {}}},
    {kNameFE_ACTION_B2, {{1, 0x14, 0}, {}}, {{}, {}}},
    {kNameCAM_ACTION_CHANGE, {{1, 0x2e, 0}, {}}, {{}, {}}},
    {kNameCAM_ACTION_LOOKBACK, {{1, 0x26, 0}, {}}, {{}, {}}},
    {kNameCAM_ACTION_PULLBACK, {{1, 0x19, 0}, {}}, {{}, {}}},
    {kNameHUDACTION_PAUSEREQUEST, {{1, 1, 0}, {}}, {{}, {}}},
    {kNameFE_ACTION_LEFT, {{1, 0xcb, 0}, {}}, {{3, 0, 3}, {}}},
    {kNameFE_ACTION_RIGHT, {{1, 0xcd, 0}, {}}, {{3, 0, 1}, {}}},
    {kNameFE_ACTION_UP, {{1, 0xc8, 0}, {}}, {{3, 0, 0}, {}}},
    {kNameFE_ACTION_DOWN, {{1, 0xd0, 0}, {}}, {{3, 0, 2}, {}}},
    {kNameHUDACTION_SKIPNIS, {{1, 0x1c, 0}, {}}, {{}, {}}},
    {kNameHUDACTION_NEXTSONG, {{1, 0x14, 0}, {}}, {{}, {}}},
    {kNameSC_W, {{1, 0x11, 0}, {}}, {{}, {}}},
    {kNameSC_A, {{1, 0x1e, 0}, {}}, {{}, {}}},
    {kNameSC_S, {{1, 0x1f, 0}, {}}, {{}, {}}},
    {kNameSC_D, {{1, 0x20, 0}, {}}, {{}, {}}},
    {kNameFE_ACTION_RTRIGGER, {{1, 0x3b, 0}, {}}, {{}, {}}},
    {kNameFE_ACTION_LTRIGGER, {{1, 0x3c, 0}, {}}, {{}, {}}},
    {kNameSC_BACKSLASH, {{1, 0x2b, 0}, {}}, {{}, {}}},
    {kNameFE_ACTION_ACCEPT, {{1, 0x1c, 0}, {}}, {{2, 0, 1}, {}}},
    {kNameFE_ACTION_CANCEL, {{1, 1, 0}, {}}, {{2, 0, 2}, {}}},
    {kNameFE_ACTION_START, {{1, 0x39, 0}, {}}, {{2, 0, 9}, {}}},
    {kNameFE_ACTION_LTRIG, {{1, 0xa, 0}, {}}, {{2, 0, 4}, {}}},
    {kNameFE_ACTION_RTRIG, {{1, 0xb, 0}, {}}, {{2, 0, 5}, {}}},
    {kNameFE_ACTION_B0, {{1, 4, 0}, {}}, {{}, {}}},
    {kNameFE_ACTION_B1, {{1, 0x32, 0}, {}}, {{}, {}}},
    {kNameFE_ACTION_B3, {{1, 5, 0}, {}}, {{}, {}}},
    {kNameFE_ACTION_B4, {{1, 3, 0}, {}}, {{}, {}}},
    {kNameFE_ACTION_B5, {{1, 2, 0}, {}}, {{2, 0, 0}, {}}},
    {kNameDEBUG_ACTION_TOGGLECAM, {{1, 0x18, 0}, {}}, {{}, {}}},
    {kNameDEBUG_ACTION_TOGGLECARCOLOR, {{1, 0x17, 0}, {}}, {{}, {}}},
    {kNameSC_Z, {{1, 0x2c, 0}, {}}, {{}, {}}},
    {kNameSC_X, {{1, 0x2d, 0}, {}}, {{}, {}}},
    {kNameSC_C, {{1, 0x2e, 0}, {}}, {{}, {}}},
    {kNameSC_V, {{1, 0x2f, 0}, {}}, {{}, {}}},
    {kNameSC_F1, {{1, 0x3b, 0}, {}}, {{}, {}}},
    {kNameSC_MINUS, {{1, 0xc, 0}, {}}, {{}, {}}},
    {kNameSC_EQUALS, {{1, 0xd, 0}, {}}, {{}, {}}},
    {kNameSC_LBRACKET, {{1, 0x1a, 0}, {}}, {{}, {}}},
    {kNameSC_RBRACKET, {{1, 0x1b, 0}, {}}, {{}, {}}},
    {kNameSC_LALT, {{1, 0x38, 0}, {}}, {{}, {}}},
    {kNameSC_RALT, {{1, 0xb8, 0}, {}}, {{}, {}}},
    {kNameSC_NUMPADENTER, {{1, 0x9c, 0}, {}}, {{}, {}}},
    {kNameSC_PAGEUP, {{1, 0xc9, 0}, {}}, {{}, {}}},
    {kNameSC_PAGEDOWN, {{1, 0xd1, 0}, {}}, {{}, {}}},
    {kNameSC_RETURN, {{1, 0x1c, 0}, {}}, {{}, {}}},
    {kNameSC_ESCAPE, {{1, 1, 0}, {}}, {{}, {}}},
    {kNameSC_SPACE, {{1, 0x39, 0}, {}}, {{}, {}}},
    {kNameSC_INSERT, {{1, 0xd2, 0}, {}}, {{}, {}}},
    {kNameSC_BACK, {{1, 0xe, 0}, {}}, {{}, {}}},
    {kNameSC_NUMPAD1, {{1, 0x4f, 0}, {}}, {{2, 0, 6}, {}}},
    {kNameSC_NUMPAD2, {{1, 0x50, 0}, {}}, {{5, 0, 1}, {}}},
    {kNameSC_NUMPAD3, {{1, 0x51, 0}, {}}, {{7, 0, 2}, {}}},
    {kNameSC_NUMPAD4, {{1, 0x4b, 0}, {}}, {{4, 0, 0}, {}}},
    {kNameSC_NUMPAD5, {{1, 0x4c, 0}, {}}, {{}, {}}},
    {kNameSC_NUMPAD6, {{1, 0x4d, 0}, {}}, {{5, 0, 0}, {}}},
    {kNameSC_NUMPAD7, {{1, 0x47, 0}, {}}, {{2, 0, 4}, {}}},
    {kNameSC_NUMPAD8, {{1, 0x48, 0}, {}}, {{4, 0, 1}, {}}},
    {kNameSC_NUMPAD9, {{1, 0x49, 0}, {}}, {{6, 0, 2}, {}}},
    {kNameSC_NUMPAD0, {{1, 0x52, 0}, {}}, {{4, 0, 2}, {}}},
    {kNameSC_DECIMAL, {{1, 0x53, 0}, {}}, {{5, 0, 2}, {}}},
    {kNameSC_SUBTRACT, {{1, 0x4a, 0}, {}}, {{}, {}}},
    {kNameSC_ADD + 0x2, {{1, 0x4e, 0}, {}}, {{}, {}}},
}};
NFS_COPY_ALIAS(data_008F6D80, defaultActionBindings, 0);

}  // namespace nfs::input
