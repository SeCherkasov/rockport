#include "game/frontend/settings/player_settings_row.h"

#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
struct PlayerSettingsRowEntries {
    static unsigned NFS_THISCALL StepTransmission51c590(PlayerSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->StepTransmission(key);
        // Keep the original two-word packet distinct from the outgoing call.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL ToggleFlag51c690(PlayerSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ToggleFlag(PlayerOptionFlag::Field86, key);
        // Keep the original two-word packet distinct from the outgoing call.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL StepPair51c770(PlayerSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->StepPair(key);
        // Keep the original two-word packet distinct from the outgoing call.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL ToggleFlag51c9e0(PlayerSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ToggleFlag(PlayerOptionFlag::Field80, key);
        // Keep the original two-word packet distinct from the outgoing call.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL ToggleFlag51cac0(PlayerSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ToggleFlag(PlayerOptionFlag::Field81, key);
        // Keep the original two-word packet distinct from the outgoing call.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL ToggleFlag51cba0(PlayerSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ToggleFlag(PlayerOptionFlag::Field82, key);
        // Keep the original two-word packet distinct from the outgoing call.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL ToggleFlag51cc80(PlayerSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ToggleFlag(PlayerOptionFlag::Field83, key);
        // Keep the original two-word packet distinct from the outgoing call.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL ToggleMask51cd60(PlayerSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ToggleMask(key);
        // Keep the original two-word packet distinct from the outgoing call.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL ToggleFlag51ce90(PlayerSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ToggleFlag(PlayerOptionFlag::Field85, key);
        // Keep the original two-word packet distinct from the outgoing call.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL ToggleFlag51d090(PlayerSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ToggleFlag(PlayerOptionFlag::Field87, key);
        // Keep the original two-word packet distinct from the outgoing call.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL DrawTransmission51c5f0(PlayerSettingsRow* row) {
        return row->DrawTransmission();
    }
    static unsigned NFS_THISCALL DrawPair51c7d0(PlayerSettingsRow* row) {
        return row->DrawPair();
    }
    static unsigned NFS_THISCALL DrawDrivingCamera51c910(PlayerSettingsRow* row) {
        return row->DrawDrivingCamera();
    }
    static unsigned NFS_THISCALL DrawMask51cdc0(PlayerSettingsRow* row) {
        return row->DrawMask();
    }
    static unsigned NFS_THISCALL DrawFlag51c6e0(PlayerSettingsRow* row) {
        return row->DrawFlag(PlayerOptionFlag::Field86);
    }
    static unsigned NFS_THISCALL DrawFlag51ca30(PlayerSettingsRow* row) {
        return row->DrawFlag(PlayerOptionFlag::Field80);
    }
    static unsigned NFS_THISCALL DrawFlag51cb10(PlayerSettingsRow* row) {
        return row->DrawFlag(PlayerOptionFlag::Field81);
    }
    static unsigned NFS_THISCALL DrawFlag51cbf0(PlayerSettingsRow* row) {
        return row->DrawFlag(PlayerOptionFlag::Field82);
    }
    static unsigned NFS_THISCALL DrawFlag51ccd0(PlayerSettingsRow* row) {
        return row->DrawFlag(PlayerOptionFlag::Field83);
    }
    static unsigned NFS_THISCALL DrawFlag51cee0(PlayerSettingsRow* row) {
        return row->DrawFlag(PlayerOptionFlag::Field85);
    }
    static unsigned NFS_THISCALL DrawFlag51d000(PlayerSettingsRow* row) {
        return row->DrawFlag(PlayerOptionFlag::Field84);
    }
    static unsigned NFS_THISCALL DrawFlag51d0e0(PlayerSettingsRow* row) {
        return row->DrawFlag(PlayerOptionFlag::Field87);
    }
    static unsigned NFS_THISCALL StepDrivingCamera51c870(PlayerSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->StepDrivingCamera(key);
        // Keep the original two-word packet distinct from the outgoing call.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL ToggleDeviceFlag51cf70(PlayerSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ToggleDeviceFlag(key);
        // Keep the original two-word packet distinct from the outgoing call.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
};
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0051c590, nfs::frontend::PlayerSettingsRowEntries::StepTransmission51c590);
NFS_DIAGNOSTIC_CODE(0x0051c590, nfs::frontend::PlayerSettingsRowEntries::StepTransmission51c590);
NFS_BIND_CODE(0x0051c690, nfs::frontend::PlayerSettingsRowEntries::ToggleFlag51c690);
NFS_DIAGNOSTIC_CODE(0x0051c690, nfs::frontend::PlayerSettingsRowEntries::ToggleFlag51c690);
NFS_BIND_CODE(0x0051c770, nfs::frontend::PlayerSettingsRowEntries::StepPair51c770);
NFS_DIAGNOSTIC_CODE(0x0051c770, nfs::frontend::PlayerSettingsRowEntries::StepPair51c770);
NFS_BIND_CODE(0x0051c9e0, nfs::frontend::PlayerSettingsRowEntries::ToggleFlag51c9e0);
NFS_DIAGNOSTIC_CODE(0x0051c9e0, nfs::frontend::PlayerSettingsRowEntries::ToggleFlag51c9e0);
NFS_BIND_CODE(0x0051cac0, nfs::frontend::PlayerSettingsRowEntries::ToggleFlag51cac0);
NFS_DIAGNOSTIC_CODE(0x0051cac0, nfs::frontend::PlayerSettingsRowEntries::ToggleFlag51cac0);
NFS_BIND_CODE(0x0051cba0, nfs::frontend::PlayerSettingsRowEntries::ToggleFlag51cba0);
NFS_DIAGNOSTIC_CODE(0x0051cba0, nfs::frontend::PlayerSettingsRowEntries::ToggleFlag51cba0);
NFS_BIND_CODE(0x0051cc80, nfs::frontend::PlayerSettingsRowEntries::ToggleFlag51cc80);
NFS_DIAGNOSTIC_CODE(0x0051cc80, nfs::frontend::PlayerSettingsRowEntries::ToggleFlag51cc80);
NFS_BIND_CODE(0x0051cd60, nfs::frontend::PlayerSettingsRowEntries::ToggleMask51cd60);
NFS_DIAGNOSTIC_CODE(0x0051cd60, nfs::frontend::PlayerSettingsRowEntries::ToggleMask51cd60);
NFS_BIND_CODE(0x0051ce90, nfs::frontend::PlayerSettingsRowEntries::ToggleFlag51ce90);
NFS_DIAGNOSTIC_CODE(0x0051ce90, nfs::frontend::PlayerSettingsRowEntries::ToggleFlag51ce90);
NFS_BIND_CODE(0x0051d090, nfs::frontend::PlayerSettingsRowEntries::ToggleFlag51d090);
NFS_DIAGNOSTIC_CODE(0x0051d090, nfs::frontend::PlayerSettingsRowEntries::ToggleFlag51d090);
NFS_BIND_CODE(0x0051c5f0, nfs::frontend::PlayerSettingsRowEntries::DrawTransmission51c5f0);
NFS_DIAGNOSTIC_CODE(0x0051c5f0, nfs::frontend::PlayerSettingsRowEntries::DrawTransmission51c5f0);
NFS_BIND_CODE(0x0051c7d0, nfs::frontend::PlayerSettingsRowEntries::DrawPair51c7d0);
NFS_DIAGNOSTIC_CODE(0x0051c7d0, nfs::frontend::PlayerSettingsRowEntries::DrawPair51c7d0);
NFS_BIND_CODE(0x0051c910, nfs::frontend::PlayerSettingsRowEntries::DrawDrivingCamera51c910);
NFS_DIAGNOSTIC_CODE(0x0051c910, nfs::frontend::PlayerSettingsRowEntries::DrawDrivingCamera51c910);
NFS_BIND_CODE(0x0051cdc0, nfs::frontend::PlayerSettingsRowEntries::DrawMask51cdc0);
NFS_DIAGNOSTIC_CODE(0x0051cdc0, nfs::frontend::PlayerSettingsRowEntries::DrawMask51cdc0);

NFS_BIND_CODE(0x0051c6e0, nfs::frontend::PlayerSettingsRowEntries::DrawFlag51c6e0);
NFS_DIAGNOSTIC_CODE(0x0051c6e0, nfs::frontend::PlayerSettingsRowEntries::DrawFlag51c6e0);

NFS_BIND_CODE(0x0051ca30, nfs::frontend::PlayerSettingsRowEntries::DrawFlag51ca30);
NFS_DIAGNOSTIC_CODE(0x0051ca30, nfs::frontend::PlayerSettingsRowEntries::DrawFlag51ca30);

NFS_BIND_CODE(0x0051cb10, nfs::frontend::PlayerSettingsRowEntries::DrawFlag51cb10);
NFS_DIAGNOSTIC_CODE(0x0051cb10, nfs::frontend::PlayerSettingsRowEntries::DrawFlag51cb10);

NFS_BIND_CODE(0x0051cbf0, nfs::frontend::PlayerSettingsRowEntries::DrawFlag51cbf0);
NFS_DIAGNOSTIC_CODE(0x0051cbf0, nfs::frontend::PlayerSettingsRowEntries::DrawFlag51cbf0);

NFS_BIND_CODE(0x0051ccd0, nfs::frontend::PlayerSettingsRowEntries::DrawFlag51ccd0);
NFS_DIAGNOSTIC_CODE(0x0051ccd0, nfs::frontend::PlayerSettingsRowEntries::DrawFlag51ccd0);

NFS_BIND_CODE(0x0051cee0, nfs::frontend::PlayerSettingsRowEntries::DrawFlag51cee0);
NFS_DIAGNOSTIC_CODE(0x0051cee0, nfs::frontend::PlayerSettingsRowEntries::DrawFlag51cee0);

NFS_BIND_CODE(0x0051d000, nfs::frontend::PlayerSettingsRowEntries::DrawFlag51d000);
NFS_DIAGNOSTIC_CODE(0x0051d000, nfs::frontend::PlayerSettingsRowEntries::DrawFlag51d000);

NFS_BIND_CODE(0x0051d0e0, nfs::frontend::PlayerSettingsRowEntries::DrawFlag51d0e0);
NFS_DIAGNOSTIC_CODE(0x0051d0e0, nfs::frontend::PlayerSettingsRowEntries::DrawFlag51d0e0);

NFS_BIND_CODE(0x0051c870, nfs::frontend::PlayerSettingsRowEntries::StepDrivingCamera51c870);
NFS_DIAGNOSTIC_CODE(0x0051c870, nfs::frontend::PlayerSettingsRowEntries::StepDrivingCamera51c870);

NFS_BIND_CODE(0x0051cf70, nfs::frontend::PlayerSettingsRowEntries::ToggleDeviceFlag51cf70);
NFS_DIAGNOSTIC_CODE(0x0051cf70, nfs::frontend::PlayerSettingsRowEntries::ToggleDeviceFlag51cf70);
