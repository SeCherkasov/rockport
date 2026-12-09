#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/database/frontend_database.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/save/memory_card_imp.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/save/memcard_list_detail.h"

namespace nfs::frontend {
namespace {
constexpr unsigned kStartRun=0x406415e3u;
constexpr unsigned kSelectFirst=0x35f8620bu;
constexpr unsigned kPickUp=0x72619778u;
constexpr unsigned kCancel=0x911ab364u;
constexpr unsigned kPickDown=0x911c0a4bu;
constexpr unsigned kRefresh=0x9803f6e2u;
constexpr unsigned kFill=0xc98356bau;
constexpr unsigned kFinished=0xeb29392au;
inline void PublishValue(unsigned value) { Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::PendingValue()))=value; }
}
void MemcardListScreen::StartRun(unsigned value) {
    PublishValue(value);
    if (static_cast<unsigned char>(Check_469120(CurrentRecord()))==0) {
        const unsigned selected = At<unsigned>(CurrentSlots(),0x50);
        const unsigned mapped = static_cast<unsigned>(IndexOfBit_572ff0(value));
        // The platform stub ignores ECX; preserve the original database reload.
        (void)CurrentRecord();
        cFrontendDatabase::SetPlayersJoystickPort(selected,mapped);
    }
    static_cast<MemoryCard*>(CurrentSlots())->ResetStorageMonitor(0);
}
void MemcardListScreen::SelectFirstRow() {
    OptionRowLink* const first = View(this)->files.rows.next;
    auto* const row = first!=nullptr ? reinterpret_cast<OptionRow*>(reinterpret_cast<unsigned>(first)-4u) : nullptr;
    files.SelectRow(row);
    files.ScriptSelected(0x249db7b7u);
    View(this)->refreshCount = View(this)->refreshCount+1u;
    if (At<unsigned char>(CurrentSlots(),0x18)!=0) {
        const char* const package = Package(this);
        ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(package),0xb8a7c6cdu,0x1a294dadu);
    }
}
unsigned MemcardListScreen::FillRecords(const volatile unsigned* arguments,unsigned message) {
    if (View(this)->refreshCount!=0) return message;
    View(this)->refreshCount=1;
    void* const owner = At<void*>(CurrentSlots(),0xcc);
    void* const head = reinterpret_cast<void*>(reinterpret_cast<unsigned>(owner)+0x7cu);
    void* entry = At<void*>(owner,0x7c);
    const bool hadEntries = entry!=head;
    while (entry!=head) {
        void* const device = At<void*>(CurrentSlots(),0xd0);
        const char* const prefix = MemoryCardImp::Prefix(static_cast<MemoryCardImp*>(device));
        const unsigned offset = str::Length(prefix);
        const char* const name = reinterpret_cast<const char*>(reinterpret_cast<unsigned>(entry)+8u+offset);
        const unsigned length = str::Length(name);
        if (__builtin_bit_cast(int,length)<8 && str::FindChar(const_cast<char*>(name),' ')==nullptr) {
            const unsigned size = At<unsigned>(entry,0x48);
            const unsigned status = At<unsigned>(entry,0x4c);
            // AddRecord's original packet is separate from Notify's four words.
            volatile unsigned rowArguments[4]{reinterpret_cast<unsigned>(name),reinterpret_cast<unsigned>(entry)+0x28u,status,size};
            AddRecord(rowArguments);
        }
        entry=At<void*>(entry,0);
    }
    if (hadEntries) message=arguments[0];
    void* const package = LookupName(Registry(),reinterpret_cast<const char*>(NFS_AT(rdata_0089B810)));
    if (package==nullptr) return message;
    auto* const group = static_cast<FEObject*>(FindByMatcher(package,reinterpret_cast<const void*>(0x47ff4e7cu)));
    if (group!=nullptr) {
        void* const field = group->FindScript(reinterpret_cast<const void*>(0x0013c37bu));
        if (field!=nullptr) {
            group->MakeScriptCurrent(field,0);
            At<unsigned>(field,0x10)=0;
        }
    }
    return arguments[0];
}
void MemcardListScreen::HandleMessage(const volatile unsigned* arguments) {
    unsigned message = arguments[0];
    switch (message) {
    case kStartRun: StartRun(arguments[2]); break;
    case kSelectFirst: SelectFirstRow(); break;
    case kPickUp:
        PublishValue(arguments[2]);
        DispatchEdgeCode_5a8cb0(&files);
        break;
    case kCancel: {
        void* const owner = At<void*>(CurrentSlots(),0xcc);
        const unsigned ownerPackage = At<unsigned>(owner,0x10);
        void* const queue = Registry();
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(queue), 0x8867412du,
            reinterpret_cast<const char*>(ownerPackage), -1, 0xff);
        PublishValue(arguments[2]);
        break;
    }
    case kPickDown: PublishValue(arguments[2]); files.Next(); break;
    case kRefresh: StepListPointer_5a5540(&files); break;
    case kFinished:
        if (View(this)->lastMessage==kStartRun) {
            const char* const package = Package(this);
            void* const selected = View(this)->files.selectedDatum;
            sweep52::Notify_527370(selected,const_cast<char*>(package),
                                   reinterpret_cast<void*>(kStartRun));
        }
        break;
    case kFill: message=FillRecords(arguments,message); break;
    default: break;
    }
    View(this)->lastMessage=message;
}
} // namespace nfs::frontend
