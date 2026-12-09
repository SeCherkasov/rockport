#include "core/hook.h"
#include "core/original.h"
#include "game/message/legacy/mforcepursuitstart.h"

// Конструкторы сообщений: взять ленивый идентификатор своего типа, положить
// его в первое поле, обнулить два указателя и записать длину 0x10.
//
// Идентификатор возвращается через выходной указатель, а не в eax — это
// соглашение MSVC для функции-локального статика нетривиального типа. Слот
// под него оригинал заводит одним `push ecx`, то есть неинициализированным;
// здесь он такой же.

namespace nfs::message {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
}  // namespace

// The identifiers are restored in message/ids.cpp; OriginalAt on them is
// wrong, because those addresses carry our own jumps now.
unsigned* MICECameraFinished__GetKind(unsigned* out);
unsigned* MJackKnife__GetKind(unsigned* out);
unsigned* MCountdownDone__GetKind(unsigned* out);
unsigned* MNotifyRaceAbandoned__GetKind(unsigned* out);
unsigned* MFlowReadyForOutro__GetKind(unsigned* out);
unsigned* MNotifyMessageDone__GetKind(unsigned* out);
unsigned* MAcceptEnterCareerEvent__GetKind(unsigned* out);
unsigned* MDeclineEnterCareerEvent__GetKind(unsigned* out);
unsigned* MNotifyMovieFinished__GetKind(unsigned* out);
unsigned* MNotifyRaceTimeExpired__GetKind(unsigned* out);
unsigned* MLoadingComplete__GetKind(unsigned* out);
unsigned* MEnteringGameplay__GetKind(unsigned* out);
unsigned* MRestartRace__GetKind(unsigned* out);
unsigned* MNotifyCellCallComplete__GetKind(unsigned* out);
unsigned* MNotifyCellCallStarted__GetKind(unsigned* out);

unsigned* MEnterSafeHouse__GetKind(unsigned* out);
unsigned* MForcePursuitStart__GetKind(unsigned* out);
unsigned* MJumpCut__GetKind(unsigned* out);
unsigned* MMiscSound__GetKind(unsigned* out);
unsigned* MNISComplete__GetKind(unsigned* out);
unsigned* MNotifyChallengePassed__GetKind(unsigned* out);
unsigned* MNotifyEngineBlown__GetKind(unsigned* out);
unsigned* MNotifyFinished__GetKind(unsigned* out);
unsigned* MNotifyKnockedOut__GetKind(unsigned* out);
unsigned* MNotifyMusicFlow__GetKind(unsigned* out);
unsigned* MNotifyRaceTimeSecTick__GetKind(unsigned* out);
unsigned* MNotifySpeechStatus__GetKind(unsigned* out);
unsigned* MNotifyTimer__GetKind(unsigned* out);
unsigned* MNotifyVehicleDestroyed__GetKind(unsigned* out);
unsigned* MPerpBusted__GetKind(unsigned* out);
unsigned* MPerpEscaped__GetKind(unsigned* out);
unsigned* MReqBackup__GetKind(unsigned* out);
unsigned* MReqRoadBlock__GetKind(unsigned* out);

using IdFn = unsigned*(unsigned*);


// Второе семейство: то же самое плюс одно слово полезной нагрузки по +0x10,
// и длина у него 0x14, а не 0x10.
// 0X00405870
void* NFS_THISCALL MForcePursuitStart_MForcePursuitStart(void* self, unsigned payload) {
    auto* const start = static_cast<MForcePursuitStart*>(self);
    unsigned id;
    nfs::message::MForcePursuitStart__GetKind(&id);
    start->field_0 = id;
    start->field_4 = 0;
    start->field_c = 0;
    start->field_8 = 0x14;
    start->field_10 = payload;
    return self;
}
// 0X00405A40
void* NFS_THISCALL MReqRoadBlock_MReqRoadBlock(void* self, unsigned payload) {
    unsigned id;
    nfs::message::MReqRoadBlock__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x14;
    At<unsigned>(self, 0x10) = payload;
    return self;
}
// 0X00405B20
void* NFS_THISCALL MReqBackup_MReqBackup(void* self, unsigned payload) {
    unsigned id;
    nfs::message::MReqBackup__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x14;
    At<unsigned>(self, 0x10) = payload;
    return self;
}
// 0X00405CC0
void* NFS_THISCALL InitId_405cc0(void* self, unsigned payload) {
    unsigned id;
    nfs::message::MPerpEscaped__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x14;
    At<unsigned>(self, 0x10) = payload;
    return self;
}
// 0X00408150
void* NFS_THISCALL MPerpBusted_MPerpBusted(void* self, unsigned payload) {
    unsigned id;
    nfs::message::MPerpBusted__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x14;
    At<unsigned>(self, 0x10) = payload;
    return self;
}
// 0X00469DA0
void* NFS_THISCALL MMiscSound_MMiscSound(void* self, unsigned payload) {
    unsigned id;
    nfs::message::MMiscSound__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x14;
    At<unsigned>(self, 0x10) = payload;
    return self;
}
// 0X004AE340
void* NFS_THISCALL InitId_4ae340(void* self, unsigned payload) {
    unsigned id;
    nfs::message::MNotifyMusicFlow__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x14;
    At<unsigned>(self, 0x10) = payload;
    return self;
}
// 0X00568FC0
void* NFS_THISCALL InitId_568fc0(void* self, unsigned payload) {
    unsigned id;
    nfs::message::MEnterSafeHouse__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x14;
    At<unsigned>(self, 0x10) = payload;
    return self;
}
// 0X005DBA10
void* NFS_THISCALL InitId_5dba10(void* self, unsigned payload) {
    unsigned id;
    nfs::message::MNotifyRaceTimeSecTick__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x14;
    At<unsigned>(self, 0x10) = payload;
    return self;
}
// 0X005DDE40
void* NFS_THISCALL InitId_5dde40(void* self, unsigned payload) {
    unsigned id;
    nfs::message::MNotifyTimer__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x14;
    At<unsigned>(self, 0x10) = payload;
    return self;
}
// 0X006042F0
void* NFS_THISCALL InitId_6042f0(void* self, unsigned payload) {
    unsigned id;
    nfs::message::MNISComplete__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x14;
    At<unsigned>(self, 0x10) = payload;
    return self;
}
// 0X006045B0
void* NFS_THISCALL InitId_6045b0(void* self, unsigned payload) {
    unsigned id;
    nfs::message::MNotifyKnockedOut__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x14;
    At<unsigned>(self, 0x10) = payload;
    return self;
}
// 0X00604740
void* NFS_THISCALL InitId_604740(void* self, unsigned payload) {
    unsigned id;
    nfs::message::MNotifyChallengePassed__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x14;
    At<unsigned>(self, 0x10) = payload;
    return self;
}
// 0X00604820
void* NFS_THISCALL InitId_604820(void* self, unsigned payload) {
    unsigned id;
    nfs::message::MNotifyFinished__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x14;
    At<unsigned>(self, 0x10) = payload;
    return self;
}
// 0X00621A80
void* NFS_THISCALL InitId_621a80(void* self, unsigned payload) {
    unsigned id;
    nfs::message::MNotifyEngineBlown__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x14;
    At<unsigned>(self, 0x10) = payload;
    return self;
}
// 0X00625920
void* NFS_THISCALL InitId_625920(void* self, unsigned payload) {
    unsigned id;
    nfs::message::MNotifyVehicleDestroyed__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x14;
    At<unsigned>(self, 0x10) = payload;
    return self;
}
// 0X00668DA0
void* NFS_THISCALL InitId_668da0(void* self, unsigned payload) {
    unsigned id;
    nfs::message::MJumpCut__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x14;
    At<unsigned>(self, 0x10) = payload;
    return self;
}
// 0X006FEE80
void* NFS_THISCALL InitId_6fee80(void* self, unsigned payload) {
    unsigned id;
    nfs::message::MNotifySpeechStatus__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x14;
    At<unsigned>(self, 0x10) = payload;
    return self;
}
// 0x00469CD0
void* NFS_THISCALL InitId_469cd0(void* self) {
    unsigned id;
    nfs::message::MICECameraFinished__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x10;
    return self;
}
// 0x00510840
void* NFS_THISCALL InitId_510840(void* self) {
    unsigned id;
    nfs::message::MNotifyRaceAbandoned__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x10;
    return self;
}
// 0x005117C0
void* NFS_THISCALL InitId_5117c0(void* self) {
    unsigned id;
    nfs::message::MFlowReadyForOutro__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x10;
    return self;
}
// 0x00567970
void* NFS_THISCALL InitId_567970(void* self) {
    unsigned id;
    nfs::message::MCountdownDone__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x10;
    return self;
}
// 0x0056AA30
void* NFS_THISCALL InitId_56aa30(void* self) {
    unsigned id;
    nfs::message::MNotifyMessageDone__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x10;
    return self;
}
// 0x0056B2F0
void* NFS_THISCALL InitId_56b2f0(void* self) {
    unsigned id;
    nfs::message::MAcceptEnterCareerEvent__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x10;
    return self;
}
// 0x0056B3C0
void* NFS_THISCALL InitId_56b3c0(void* self) {
    unsigned id;
    nfs::message::MDeclineEnterCareerEvent__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x10;
    return self;
}
// 0x0056B570
void* NFS_THISCALL InitId_56b570(void* self) {
    unsigned id;
    nfs::message::MNotifyMovieFinished__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x10;
    return self;
}
// 0x005DBAF0
void* NFS_THISCALL InitId_5dbaf0(void* self) {
    unsigned id;
    nfs::message::MNotifyRaceTimeExpired__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x10;
    return self;
}
// 0x005DBBC0
void* NFS_THISCALL InitId_5dbbc0(void* self) {
    unsigned id;
    nfs::message::MLoadingComplete__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x10;
    return self;
}
// 0x005DD750
void* NFS_THISCALL InitId_5dd750(void* self) {
    unsigned id;
    nfs::message::MEnteringGameplay__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x10;
    return self;
}
// 0x00604670
void* NFS_THISCALL InitId_604670(void* self) {
    unsigned id;
    MJackKnife__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x10;
    return self;
}
// 0x00624AC0
void* NFS_THISCALL InitId_624ac0(void* self) {
    unsigned id;
    nfs::message::MRestartRace__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x10;
    return self;
}
// 0x006FEEF0
void* NFS_THISCALL InitId_6feef0(void* self) {
    unsigned id;
    nfs::message::MNotifyCellCallComplete__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x10;
    return self;
}
// 0x006FEF40
void* NFS_THISCALL InitId_6fef40(void* self) {
    unsigned id;
    nfs::message::MNotifyCellCallStarted__GetKind(&id);
    At<unsigned>(self, 0) = id;
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 8) = 0x10;
    return self;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x00405870, nfs::message::MForcePursuitStart_MForcePursuitStart);
NFS_DIAGNOSTIC_CODE(0x00405870, nfs::message::MForcePursuitStart_MForcePursuitStart);
NFS_BIND_CODE(0x00405a40, nfs::message::MReqRoadBlock_MReqRoadBlock);
NFS_DIAGNOSTIC_CODE(0x00405a40, nfs::message::MReqRoadBlock_MReqRoadBlock);
NFS_BIND_CODE(0x00405b20, nfs::message::MReqBackup_MReqBackup);
NFS_DIAGNOSTIC_CODE(0x00405b20, nfs::message::MReqBackup_MReqBackup);
NFS_BIND_CODE(0x00405cc0, nfs::message::InitId_405cc0);
NFS_DIAGNOSTIC_CODE(0x00405cc0, nfs::message::InitId_405cc0);
NFS_BIND_CODE(0x00408150, nfs::message::MPerpBusted_MPerpBusted);
NFS_DIAGNOSTIC_CODE(0x00408150, nfs::message::MPerpBusted_MPerpBusted);
NFS_BIND_CODE(0x00469da0, nfs::message::MMiscSound_MMiscSound);
NFS_DIAGNOSTIC_CODE(0x00469da0, nfs::message::MMiscSound_MMiscSound);
NFS_BIND_CODE(0x004ae340, nfs::message::InitId_4ae340);
NFS_DIAGNOSTIC_CODE(0x004ae340, nfs::message::InitId_4ae340);
NFS_BIND_CODE(0x00568fc0, nfs::message::InitId_568fc0);
NFS_DIAGNOSTIC_CODE(0x00568fc0, nfs::message::InitId_568fc0);
NFS_BIND_CODE(0x005dba10, nfs::message::InitId_5dba10);
NFS_DIAGNOSTIC_CODE(0x005dba10, nfs::message::InitId_5dba10);
NFS_BIND_CODE(0x005dde40, nfs::message::InitId_5dde40);
NFS_DIAGNOSTIC_CODE(0x005dde40, nfs::message::InitId_5dde40);
NFS_BIND_CODE(0x006042f0, nfs::message::InitId_6042f0);
NFS_DIAGNOSTIC_CODE(0x006042f0, nfs::message::InitId_6042f0);
NFS_BIND_CODE(0x006045b0, nfs::message::InitId_6045b0);
NFS_DIAGNOSTIC_CODE(0x006045b0, nfs::message::InitId_6045b0);
NFS_BIND_CODE(0x00604740, nfs::message::InitId_604740);
NFS_DIAGNOSTIC_CODE(0x00604740, nfs::message::InitId_604740);
NFS_BIND_CODE(0x00604820, nfs::message::InitId_604820);
NFS_DIAGNOSTIC_CODE(0x00604820, nfs::message::InitId_604820);
NFS_BIND_CODE(0x00621a80, nfs::message::InitId_621a80);
NFS_DIAGNOSTIC_CODE(0x00621a80, nfs::message::InitId_621a80);
NFS_BIND_CODE(0x00625920, nfs::message::InitId_625920);
NFS_DIAGNOSTIC_CODE(0x00625920, nfs::message::InitId_625920);
NFS_BIND_CODE(0x00668da0, nfs::message::InitId_668da0);
NFS_DIAGNOSTIC_CODE(0x00668da0, nfs::message::InitId_668da0);
NFS_BIND_CODE(0x006fee80, nfs::message::InitId_6fee80);
NFS_DIAGNOSTIC_CODE(0x006fee80, nfs::message::InitId_6fee80);
NFS_BIND_CODE(0x00469cd0, nfs::message::InitId_469cd0);
NFS_DIAGNOSTIC_CODE(0x00469cd0, nfs::message::InitId_469cd0);
NFS_BIND_CODE(0x00510840, nfs::message::InitId_510840);
NFS_DIAGNOSTIC_CODE(0x00510840, nfs::message::InitId_510840);
NFS_BIND_CODE(0x005117c0, nfs::message::InitId_5117c0);
NFS_DIAGNOSTIC_CODE(0x005117c0, nfs::message::InitId_5117c0);
NFS_BIND_CODE(0x00567970, nfs::message::InitId_567970);
NFS_DIAGNOSTIC_CODE(0x00567970, nfs::message::InitId_567970);
NFS_BIND_CODE(0x0056aa30, nfs::message::InitId_56aa30);
NFS_DIAGNOSTIC_CODE(0x0056aa30, nfs::message::InitId_56aa30);
NFS_BIND_CODE(0x0056b2f0, nfs::message::InitId_56b2f0);
NFS_DIAGNOSTIC_CODE(0x0056b2f0, nfs::message::InitId_56b2f0);
NFS_BIND_CODE(0x0056b3c0, nfs::message::InitId_56b3c0);
NFS_DIAGNOSTIC_CODE(0x0056b3c0, nfs::message::InitId_56b3c0);
NFS_BIND_CODE(0x0056b570, nfs::message::InitId_56b570);
NFS_DIAGNOSTIC_CODE(0x0056b570, nfs::message::InitId_56b570);
NFS_BIND_CODE(0x005dbaf0, nfs::message::InitId_5dbaf0);
NFS_DIAGNOSTIC_CODE(0x005dbaf0, nfs::message::InitId_5dbaf0);
NFS_BIND_CODE(0x005dbbc0, nfs::message::InitId_5dbbc0);
NFS_DIAGNOSTIC_CODE(0x005dbbc0, nfs::message::InitId_5dbbc0);
NFS_BIND_CODE(0x005dd750, nfs::message::InitId_5dd750);
NFS_DIAGNOSTIC_CODE(0x005dd750, nfs::message::InitId_5dd750);
NFS_BIND_CODE(0x00604670, nfs::message::InitId_604670);
NFS_DIAGNOSTIC_CODE(0x00604670, nfs::message::InitId_604670);
NFS_BIND_CODE(0x00624ac0, nfs::message::InitId_624ac0);
NFS_DIAGNOSTIC_CODE(0x00624ac0, nfs::message::InitId_624ac0);
NFS_BIND_CODE(0x006feef0, nfs::message::InitId_6feef0);
NFS_DIAGNOSTIC_CODE(0x006feef0, nfs::message::InitId_6feef0);
NFS_BIND_CODE(0x006fef40, nfs::message::InitId_6fef40);
NFS_DIAGNOSTIC_CODE(0x006fef40, nfs::message::InitId_6fef40);
