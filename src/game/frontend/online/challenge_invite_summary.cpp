#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/language/package_text.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/online/challenge_invite_detail.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/database/race_database.h"
namespace nfs::frontend {
using namespace challenge_invite_detail;
void OnlineChallengeInviteScreen::PublishSummary() {
    const auto* const fields=static_cast<const volatile OnlineChallengeInviteScreen*>(this);
    unsigned mode=0;
    switch(fields->raceType) {
    case 0:mode=0xb94fd70e;break;
    case 1:mode=0x034fa2c1;break;
    case 2:mode=0x6f547e4c;break;
    default:break;
    }
    ::nfs::frontend::language::SetObjectTextKey(Package(fields),0x0ca49d8b,mode);
    ::nfs::frontend::language::SetObjectTextKey(Package(fields),0x0ca49d8c,fields->ranked!=0?0x66cf56ae:0x0e1f1271);
    auto* const database=static_cast<race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()));
    auto* const track=static_cast<race::RaceParameters*>(database->FindByEventHash(fields->eventHash));
    if(track!=nullptr) {
        const unsigned name=::nfs::frontend::language::EventTextKey(reinterpret_cast<const char*>(NFS_AT(rdata_0089D7C4)),track);
        if(HasString_56bc00(name)) ::nfs::frontend::language::SetObjectTextKey(Package(fields),0x0ca49d8d,name);
        else {
            void* const package=Package(fields);
            const char* const name=static_cast<const char*>(track->EventID());
            FormatPackageText(package,0x0ca49d8d,name);
        }
    } else ::nfs::frontend::language::SetObjectTextKey(Package(fields),0x0ca49d8d,0x7818f85e);
    if(fields->raceType==1) FormatPackageText(Package(fields),0x0ca49d8e,reinterpret_cast<const char*>(NFS_AT(rdata_0089D748,0x1c)),fields->laps);
    else {
        void* const package=Package(fields);
        const char* const text=Text(0x7f2f7ad6);
        FormatPackageText(package,0x0ca49d8e,text);
    }
    ::nfs::frontend::language::SetObjectTextKey(Package(fields),0x0ca49d8f,fields->traffic!=0?0x417b2604:0x70dfe5c2);
    ::nfs::frontend::language::SetObjectTextKey(Package(fields),0x0ca49d90,fields->nitrous!=0?0x417b2604:0x70dfe5c2);
    ::nfs::frontend::language::SetObjectTextKey(Package(fields),0x0ca49d91,fields->collision!=0?0x417b2604:0x70dfe5c2);
    FormatPackageText(Package(fields),0x0ca49d92,reinterpret_cast<const char*>(NFS_AT(rdata_0089E358)),fields->playerCount);
    ::nfs::frontend::language::SetObjectTextKey(Package(fields),0x0ca49d93,fields->privateRace!=0?0x70e01038:0x417b25e4);
}
void OnlineChallengeInviteScreen::LoadSummary() {
    auto* const fields=static_cast<volatile OnlineChallengeInviteScreen*>(this);
    void* const slot=static_cast<unsigned char*>(Session())+0x4c;
    void* const list=sweep13::GetSingleton_79bac0();
    void* const record=CodeAt<void* NFS_THISCALL(void*,void*)>(0x00796280)(list,slot);
    const char* const description=static_cast<const char*>(record)+0x90;
    const unsigned event=static_cast<unsigned>(str::ParseInt(::nfs::net::ParameterLookup::Find(description,reinterpret_cast<const char*>(NFS_AT(onlineEventKey))),0));
    auto* const database=static_cast<race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()));
    auto* const track=static_cast<race::RaceParameters*>(database->FindByEventHash(event));
    fields->eventHash=event;
    fields->raceType=static_cast<int>(track->RaceType());
    // Each source load is fresh: publishing a field may alias the record.
    fields->nitrous=At<unsigned>(record,0xc)&0x400;
    fields->traffic=At<unsigned>(record,0xc)&0x800;
    fields->ranked=At<unsigned>(record,0xc)&0x200;
    fields->reversed=(At<unsigned>(record,0xc)>>12)&1;
    fields->laps=static_cast<unsigned>(str::ParseInt(::nfs::net::ParameterLookup::Find(description,reinterpret_cast<const char*>(NFS_AT(onlineLapCountKey))),0));
    fields->playerCount=At<unsigned>(record,0x24);
    fields->privateRace=At<unsigned>(record,0xc)&2;
    fields->collision=At<unsigned>(record,0xc)&0x2000;
    PublishSummary();
}
int OnlineChallengeInviteScreen::ReadSessionNumber(const char* key,int fallback) {
    const auto* const fields=static_cast<const volatile OnlineChallengeInviteScreen*>(this);
    const char* const description=At<const char*>(fields->invitation,0x20);
    return str::ParseInt(::nfs::net::ParameterLookup::Find(description,key),fallback);
}
void OnlineChallengeInviteScreen::Refill() {
    auto* const fields=static_cast<volatile OnlineChallengeInviteScreen*>(this);
    void* const room=Session();
    void* const package=Package(fields);
    if(room!=nullptr) {
        const unsigned title=At<unsigned char>(room,0x110)==1?0xd4abf03d:0x79dfa0b9;
        FormatPackageText(package,0x42adb44c,Text(title));
        FormatPackageText(Package(fields),0xcc8d0942,static_cast<const char*>(Session())+0x2c);
    } else {
        FormatPackageText(package,0x42adb44c,Text(0xd4abf03d));
        fields->raceType=ReadSessionNumber(reinterpret_cast<const char*>(NFS_AT(rdata_0089E9E0)),0);
        fields->ranked=static_cast<unsigned>(ReadSessionNumber(reinterpret_cast<const char*>(NFS_AT(rdata_0089E9D8)),0));
        fields->playerCount=static_cast<unsigned>(ReadSessionNumber(reinterpret_cast<const char*>(NFS_AT(rdata_0089E9D0)),0));
        fields->nitrous=static_cast<unsigned>(ReadSessionNumber(reinterpret_cast<const char*>(NFS_AT(rdata_0089E9C8)),0));
        fields->collision=static_cast<unsigned>(ReadSessionNumber(reinterpret_cast<const char*>(NFS_AT(rdata_0089E9C0)),1));
        fields->traffic=static_cast<unsigned>(ReadSessionNumber(reinterpret_cast<const char*>(NFS_AT(nosFieldToken)),0));
        fields->eventHash=static_cast<unsigned>(ReadSessionNumber(reinterpret_cast<const char*>(NFS_AT(rdata_0089E9B8)),0));
        fields->reversed=static_cast<unsigned>(ReadSessionNumber(reinterpret_cast<const char*>(NFS_AT(rdata_0089E9B0)),0));
        fields->laps=static_cast<unsigned>(ReadSessionNumber(reinterpret_cast<const char*>(NFS_AT(rdata_0089E9A8)),0));
        const char* const packed=::nfs::net::ParameterLookup::Find(At<const char*>(fields->invitation,0x20),reinterpret_cast<const char*>(NFS_AT(rdata_0089E994)));
        ::nfs::net::ParameterValueReader::Read(
            packed,
            sessionDescription,
            0x20,
            reinterpret_cast<const char*>(NFS_AT(rdata_0089E9A0)));
        fields->privateRace=static_cast<unsigned>(ReadSessionNumber(reinterpret_cast<const char*>(NFS_AT(rdata_0089E98C)),0));
        FormatPackageText(Package(fields),0xcc8d0942,static_cast<const char*>(fields->invitation)+0xc);
    }
    constexpr unsigned widgets[][2]={{0x7248670a,0xfd143578},{0x7248670b,0x145890ee},{0x7248670c,0xc419592e},{0x7248670d,0x9c302c85},{0x7248670e,0xcfb4caa6},{0x7248670f,0x932538c3},{0x72486710,0x911d6309},{0x72486711,0x12f6a0b7},{0x72486712,0x883d13ca},{0x57ad6797,0xd157c200}};
    for(const auto& widget:widgets) ::nfs::frontend::language::SetObjectTextKey(Package(fields),widget[0],widget[1]);
    if(Session()==nullptr) PublishSummary();
}
} // namespace nfs::frontend
