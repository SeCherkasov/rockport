#include "game/frontend/settings/video_settings_row.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
struct VideoSettingsRowEntries {
    static unsigned NFS_THISCALL ToggleFlag50f760(VideoSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ToggleFlag(VideoFlag::Field34, key);
        // A normal call keeps the original two-word packet intact.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL ApplyScalar50f810(VideoSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ApplyScalar(VideoScalar::Field30, key);
        // A normal call keeps the original two-word packet intact.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL ApplyScalar50f880(VideoSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ApplyScalar(VideoScalar::Field28, key);
        // A normal call keeps the original two-word packet intact.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL ToggleFlag510050(VideoSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ToggleFlag(VideoFlag::Field3a, key);
        // A normal call keeps the original two-word packet intact.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL ToggleFlag510090(VideoSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ToggleFlag(VideoFlag::Field47, key);
        // A normal call keeps the original two-word packet intact.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL ToggleFlag5100d0(VideoSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ToggleFlag(VideoFlag::Field39, key);
        // A normal call keeps the original two-word packet intact.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL StepPair510110(VideoSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->StepPair(key);
        // A normal call keeps the original two-word packet intact.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL CycleQuality510160(VideoSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->CycleQuality(VideoQuality::Field3c, key);
        // A normal call keeps the original two-word packet intact.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL CycleQuality5101b0(VideoSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->CycleQuality(VideoQuality::Field3d, key);
        // A normal call keeps the original two-word packet intact.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL DrawScalar51b5e0(VideoSettingsRow* row) {
        return row->DrawScalar(VideoScalar::Field2c, 0xa9cfe581u);
    }
    static unsigned NFS_THISCALL DrawScalar51b640(VideoSettingsRow* row) {
        return row->DrawScalar(VideoScalar::Field30, 0x375b62f1u);
    }
    static unsigned NFS_THISCALL DrawScalar51b6a0(VideoSettingsRow* row) {
        return row->DrawScalar(VideoScalar::Field28, 0x39ef3a6cu);
    }
    static unsigned NFS_THISCALL DrawSliderName51b700(VideoSettingsRow* row) {
        return row->DrawSliderName(0x999d1383u);
    }
    static unsigned NFS_THISCALL DrawSliderName51b750(VideoSettingsRow* row) {
        return row->DrawSliderName(0x6bd21b26u);
    }
    static unsigned NFS_THISCALL DrawQuality51c450(VideoSettingsRow* row) {
        return row->DrawQuality(VideoQuality::Field3c, 0x9fa5ec9eu);
    }
    static unsigned NFS_THISCALL DrawQuality51c4f0(VideoSettingsRow* row) {
        return row->DrawQuality(VideoQuality::Field3d, 0xc6269082u);
    }
    static unsigned NFS_THISCALL ChangeResolution50f970(VideoSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ChangeResolution(key);
        // A normal call keeps the original two-word packet intact.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static void NFS_THISCALL DrawResolution51b7a0(VideoSettingsRow* row) {
        row->DrawResolution();
    }
    static unsigned NFS_THISCALL ConfigureLevelOfDetail50f9e0(VideoSettingsRow* row) {
        return row->ConfigureLevelOfDetail();
    }
    static unsigned NFS_THISCALL ConfigureShadowDetail510010(VideoSettingsRow* row) {
        return row->ConfigureShadowDetail();
    }
    static unsigned NFS_THISCALL DrawLevelOfDetail51b8e0(VideoSettingsRow* row) {
        return row->DrawLevelOfDetail();
    }
    static unsigned NFS_THISCALL ApplyDetail50fa10(VideoSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ApplyDetail(DisplayDetail::Field58, key);
        // A normal call keeps the original two-word packet intact.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL DrawDetail51b940(VideoSettingsRow* row) {
        return row->DrawDetail(DisplayDetail::Field58, 0xe7a04885u);
    }
    static unsigned NFS_THISCALL ApplyDetail50fa80(VideoSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ApplyDetail(DisplayDetail::Field68, key);
        // A normal call keeps the original two-word packet intact.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL DrawDetail51b9a0(VideoSettingsRow* row) {
        return row->DrawDetail(DisplayDetail::Field68, 0xfd068897u);
    }
    static unsigned NFS_THISCALL ApplyDetail50fb40(VideoSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ApplyDetail(DisplayDetail::Field08, key);
        // A normal call keeps the original two-word packet intact.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL DrawDetail51ba90(VideoSettingsRow* row) {
        return row->DrawDetail(DisplayDetail::Field08, 0xf2e2d84au);
    }
    static unsigned NFS_THISCALL ApplyDetail50fdb0(VideoSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ApplyDetail(DisplayDetail::Field44, key);
        // A normal call keeps the original two-word packet intact.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL DrawDetail51be20(VideoSettingsRow* row) {
        return row->DrawDetail(DisplayDetail::Field44, 0xa271a8e9u);
    }
    static unsigned NFS_THISCALL ApplyDetail50ff60(VideoSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ApplyDetail(DisplayDetail::Field24, key);
        // A normal call keeps the original two-word packet intact.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL DrawDetail51c0c0(VideoSettingsRow* row) {
        return row->DrawDetail(DisplayDetail::Field24, 0x9032df3fu);
    }
    static unsigned NFS_THISCALL ApplyDetail50ffd0(VideoSettingsRow* row, unsigned, unsigned key) {
        unsigned reply = row->ApplyDetail(DisplayDetail::Shadow, key);
        // A normal call keeps the original two-word packet intact.
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }
    static unsigned NFS_THISCALL DrawDetail51c120(VideoSettingsRow* row) {
        return row->DrawDetail(DisplayDetail::Shadow, 0x1052ed5bu);
    }
};
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0050f760, nfs::frontend::VideoSettingsRowEntries::ToggleFlag50f760);
NFS_DIAGNOSTIC_CODE(0x0050f760, nfs::frontend::VideoSettingsRowEntries::ToggleFlag50f760);
NFS_BIND_CODE(0x0050f810, nfs::frontend::VideoSettingsRowEntries::ApplyScalar50f810);
NFS_DIAGNOSTIC_CODE(0x0050f810, nfs::frontend::VideoSettingsRowEntries::ApplyScalar50f810);
NFS_BIND_CODE(0x0050f880, nfs::frontend::VideoSettingsRowEntries::ApplyScalar50f880);
NFS_DIAGNOSTIC_CODE(0x0050f880, nfs::frontend::VideoSettingsRowEntries::ApplyScalar50f880);
NFS_BIND_CODE(0x00510050, nfs::frontend::VideoSettingsRowEntries::ToggleFlag510050);
NFS_DIAGNOSTIC_CODE(0x00510050, nfs::frontend::VideoSettingsRowEntries::ToggleFlag510050);
NFS_BIND_CODE(0x00510090, nfs::frontend::VideoSettingsRowEntries::ToggleFlag510090);
NFS_DIAGNOSTIC_CODE(0x00510090, nfs::frontend::VideoSettingsRowEntries::ToggleFlag510090);
NFS_BIND_CODE(0x005100d0, nfs::frontend::VideoSettingsRowEntries::ToggleFlag5100d0);
NFS_DIAGNOSTIC_CODE(0x005100d0, nfs::frontend::VideoSettingsRowEntries::ToggleFlag5100d0);
NFS_BIND_CODE(0x00510110, nfs::frontend::VideoSettingsRowEntries::StepPair510110);
NFS_DIAGNOSTIC_CODE(0x00510110, nfs::frontend::VideoSettingsRowEntries::StepPair510110);
NFS_BIND_CODE(0x00510160, nfs::frontend::VideoSettingsRowEntries::CycleQuality510160);
NFS_DIAGNOSTIC_CODE(0x00510160, nfs::frontend::VideoSettingsRowEntries::CycleQuality510160);
NFS_BIND_CODE(0x005101b0, nfs::frontend::VideoSettingsRowEntries::CycleQuality5101b0);
NFS_DIAGNOSTIC_CODE(0x005101b0, nfs::frontend::VideoSettingsRowEntries::CycleQuality5101b0);
NFS_BIND_CODE(0x0051b5e0, nfs::frontend::VideoSettingsRowEntries::DrawScalar51b5e0);
NFS_DIAGNOSTIC_CODE(0x0051b5e0, nfs::frontend::VideoSettingsRowEntries::DrawScalar51b5e0);
NFS_BIND_CODE(0x0051b640, nfs::frontend::VideoSettingsRowEntries::DrawScalar51b640);
NFS_DIAGNOSTIC_CODE(0x0051b640, nfs::frontend::VideoSettingsRowEntries::DrawScalar51b640);
NFS_BIND_CODE(0x0051b6a0, nfs::frontend::VideoSettingsRowEntries::DrawScalar51b6a0);
NFS_DIAGNOSTIC_CODE(0x0051b6a0, nfs::frontend::VideoSettingsRowEntries::DrawScalar51b6a0);
NFS_BIND_CODE(0x0051b700, nfs::frontend::VideoSettingsRowEntries::DrawSliderName51b700);
NFS_DIAGNOSTIC_CODE(0x0051b700, nfs::frontend::VideoSettingsRowEntries::DrawSliderName51b700);
NFS_BIND_CODE(0x0051b750, nfs::frontend::VideoSettingsRowEntries::DrawSliderName51b750);
NFS_DIAGNOSTIC_CODE(0x0051b750, nfs::frontend::VideoSettingsRowEntries::DrawSliderName51b750);
NFS_BIND_CODE(0x0051c450, nfs::frontend::VideoSettingsRowEntries::DrawQuality51c450);
NFS_DIAGNOSTIC_CODE(0x0051c450, nfs::frontend::VideoSettingsRowEntries::DrawQuality51c450);
NFS_BIND_CODE(0x0051c4f0, nfs::frontend::VideoSettingsRowEntries::DrawQuality51c4f0);
NFS_DIAGNOSTIC_CODE(0x0051c4f0, nfs::frontend::VideoSettingsRowEntries::DrawQuality51c4f0);
NFS_BIND_CODE(0x0050f970, nfs::frontend::VideoSettingsRowEntries::ChangeResolution50f970);
NFS_DIAGNOSTIC_CODE(0x0050f970, nfs::frontend::VideoSettingsRowEntries::ChangeResolution50f970);
NFS_BIND_CODE(0x0051b7a0, nfs::frontend::VideoSettingsRowEntries::DrawResolution51b7a0);
NFS_DIAGNOSTIC_CODE(0x0051b7a0, nfs::frontend::VideoSettingsRowEntries::DrawResolution51b7a0);
NFS_BIND_CODE(0x0050f9e0, nfs::frontend::VideoSettingsRowEntries::ConfigureLevelOfDetail50f9e0);
NFS_DIAGNOSTIC_CODE(0x0050f9e0, nfs::frontend::VideoSettingsRowEntries::ConfigureLevelOfDetail50f9e0);
NFS_BIND_CODE(0x00510010, nfs::frontend::VideoSettingsRowEntries::ConfigureShadowDetail510010);
NFS_DIAGNOSTIC_CODE(0x00510010, nfs::frontend::VideoSettingsRowEntries::ConfigureShadowDetail510010);
NFS_BIND_CODE(0x0051b8e0, nfs::frontend::VideoSettingsRowEntries::DrawLevelOfDetail51b8e0);
NFS_DIAGNOSTIC_CODE(0x0051b8e0, nfs::frontend::VideoSettingsRowEntries::DrawLevelOfDetail51b8e0);
NFS_BIND_CODE(0x0050fa10, nfs::frontend::VideoSettingsRowEntries::ApplyDetail50fa10);
NFS_DIAGNOSTIC_CODE(0x0050fa10, nfs::frontend::VideoSettingsRowEntries::ApplyDetail50fa10);
NFS_BIND_CODE(0x0051b940, nfs::frontend::VideoSettingsRowEntries::DrawDetail51b940);
NFS_DIAGNOSTIC_CODE(0x0051b940, nfs::frontend::VideoSettingsRowEntries::DrawDetail51b940);
NFS_BIND_CODE(0x0050fa80, nfs::frontend::VideoSettingsRowEntries::ApplyDetail50fa80);
NFS_DIAGNOSTIC_CODE(0x0050fa80, nfs::frontend::VideoSettingsRowEntries::ApplyDetail50fa80);
NFS_BIND_CODE(0x0051b9a0, nfs::frontend::VideoSettingsRowEntries::DrawDetail51b9a0);
NFS_DIAGNOSTIC_CODE(0x0051b9a0, nfs::frontend::VideoSettingsRowEntries::DrawDetail51b9a0);
NFS_BIND_CODE(0x0050fb40, nfs::frontend::VideoSettingsRowEntries::ApplyDetail50fb40);
NFS_DIAGNOSTIC_CODE(0x0050fb40, nfs::frontend::VideoSettingsRowEntries::ApplyDetail50fb40);
NFS_BIND_CODE(0x0051ba90, nfs::frontend::VideoSettingsRowEntries::DrawDetail51ba90);
NFS_DIAGNOSTIC_CODE(0x0051ba90, nfs::frontend::VideoSettingsRowEntries::DrawDetail51ba90);
NFS_BIND_CODE(0x0050fdb0, nfs::frontend::VideoSettingsRowEntries::ApplyDetail50fdb0);
NFS_DIAGNOSTIC_CODE(0x0050fdb0, nfs::frontend::VideoSettingsRowEntries::ApplyDetail50fdb0);
NFS_BIND_CODE(0x0051be20, nfs::frontend::VideoSettingsRowEntries::DrawDetail51be20);
NFS_DIAGNOSTIC_CODE(0x0051be20, nfs::frontend::VideoSettingsRowEntries::DrawDetail51be20);
NFS_BIND_CODE(0x0050ff60, nfs::frontend::VideoSettingsRowEntries::ApplyDetail50ff60);
NFS_DIAGNOSTIC_CODE(0x0050ff60, nfs::frontend::VideoSettingsRowEntries::ApplyDetail50ff60);
NFS_BIND_CODE(0x0051c0c0, nfs::frontend::VideoSettingsRowEntries::DrawDetail51c0c0);
NFS_DIAGNOSTIC_CODE(0x0051c0c0, nfs::frontend::VideoSettingsRowEntries::DrawDetail51c0c0);
NFS_BIND_CODE(0x0050ffd0, nfs::frontend::VideoSettingsRowEntries::ApplyDetail50ffd0);
NFS_DIAGNOSTIC_CODE(0x0050ffd0, nfs::frontend::VideoSettingsRowEntries::ApplyDetail50ffd0);
NFS_BIND_CODE(0x0051c120, nfs::frontend::VideoSettingsRowEntries::DrawDetail51c120);
NFS_DIAGNOSTIC_CODE(0x0051c120, nfs::frontend::VideoSettingsRowEntries::DrawDetail51c120);
