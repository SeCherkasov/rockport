#include "game/frontend/engine/native_frontend_events.h"

#include "core/log.h"
#include "game/math/scalar/integer_conversion.h"
#include <utility>

namespace nfs::frontend::native {
namespace {
unsigned Word(const NativeRecord& record) {
    unsigned word=0;
    if (record.bytes.size()>=4) __builtin_memcpy(&word,record.bytes.data(),4);
    return word;
}
struct Response { unsigned code=0,parameter=0,target=0; std::string text; };
}

void FrontendEvents::Clear() {
    queue_.clear(); notifications_.clear(); requests_.clear(); attached_=0; inputEnabled_=true;
}

void FrontendEvents::Dispatch(NativePackage& package,MainMenuEvent event) {
    queue_.push_back({event,0,0});
    Drain(package);
}

void FrontendEvents::DispatchInput(NativePackage& package, MainMenuEvent event) {
    queue_.push_back({event,0,attached_});
    Drain(package);
}

void FrontendEvents::SelectAttached(NativePackage& package, std::uint32_t guid) {
    QueueAttachment(guid);
    Drain(package);
}

// FEPackage::SetAttachedObject (5B8610) queues both object and screen
// notifications before publishing the new attachment.
void FrontendEvents::QueueAttachment(std::uint32_t guid) {
    if (attached_ != 0) {
        queue_.push_back({{0x55d1e635u},0,attached_});
        queue_.push_back({{0x55d1e635u,attached_},attached_,0xfffffffbu});
    }
    if (guid != 0) {
        queue_.push_back({{0xabc08912u},0,guid});
        queue_.push_back({{0xabc08912u,guid},guid,0xfffffffbu});
    }
    attached_=guid;
}

std::int32_t FrontendEvents::TimelineStep(float elapsedSeconds) {
    // The original multiplies the published binary32 seconds by 1200 and
    // converts through _ftol; do not treat authored FNG ticks as milliseconds.
    return math::IntegerConversion::ToInt32(static_cast<math::Calculation>(elapsedSeconds)*1200.f);
}

void FrontendEvents::Advance(NativePackage& package,std::int32_t elapsedMilliseconds) {
    AdvanceSeconds(package,static_cast<float>(elapsedMilliseconds)/1000.f);
}

void FrontendEvents::AdvanceSeconds(NativePackage& package,float elapsedSeconds) {
    package.Advance(TimelineStep(elapsedSeconds));
    for (const auto& signal:package.TakeScriptEvents()) {
        if (signal.message==0x1b3909aau &&
            (signal.kind==0 || signal.kind<0xfffffff0u)) {
            QueueAttachment(package.FindGuid(signal.kind)?signal.kind:0);
            continue;
        }
        queue_.push_back({{signal.message,signal.objectGuid},signal.objectGuid,signal.kind});
    }
    Drain(package);
}

void FrontendEvents::Apply(NativePackage& package,NativeObject* object,
                            std::span<const NativeRecord> records,const Message& message) {
    bool matched=false;
    std::vector<Response> responses;
    for (const auto& record:records) {
        if (record.tag==0x694du) { // Mi: keyed response block.
            matched=Word(record)==message.event.message;
            // An inherited object's later Mi replaces its original block,
            // just as ReadMessages clears the existing response array.
            if (matched) responses.clear();
        } else if (matched && record.tag==0x6952u) responses.push_back({Word(record),0,0,{}});
        else if (matched && !responses.empty()) {
            auto& response=responses.back();
            if (record.tag==0x7552u) response.parameter=Word(record);
            else if (record.tag==0x7452u) response.target=Word(record);
            else if (record.tag==0x7352u) {
                for (auto byte:record.bytes) { if (!byte) break; response.text.push_back(static_cast<char>(byte)); }
            }
        }
    }
    const auto closing=[&](std::size_t index) {
        unsigned depth=1;
        while (++index<responses.size()) {
            const unsigned code=responses[index].code;
            if (code==0x501u) { if (--depth==0) break; }
            else if (code==0x500u && depth==1) break;
            else if (code==0x300u || code==0x301u) ++depth;
        }
        return index;
    };
    for (std::size_t i=0;i<responses.size();++i) {
        const auto& response=responses[i];
        switch (response.code) {
        case 0:
            if (object) object->SelectScript(response.parameter);
            break;
        case 1:
            queue_.push_back({{response.parameter,object?object->guid:0,message.event.second,message.event.third},
                               object?object->guid:0,response.target});
            break;
        case 2: case 3:
            queue_.push_back({{response.parameter,object?object->guid:0,message.event.second,message.event.third},
                               object?object->guid:0,response.code==2?0xffffffffu:0xfffffffbu});
            break;
        case 0x100u:
            // 5BBCFF silently detaches zero and ignores an unknown GUID.
            if (!response.parameter) attached_=0;
            else if (package.FindGuid(response.parameter)) QueueAttachment(response.parameter);
            break;
        case 0x101u: inputEnabled_=response.parameter==1; break;
        case 0x103u: attached_=response.parameter; break;
        case 0x200u: case 0x201u: case 0x202u: case 0x203u: case 0x204u:
            requests_.push_back({response.code,0,response.text}); break;
        case 0x300u:
            if (!object || object->currentScriptHash!=response.parameter) i=closing(i);
            break;
        case 0x301u:
            if (object && object->currentScriptHash==response.parameter) i=closing(i);
            break;
        case 0x500u: i=closing(i); break;
        default: break;
        }
    }
}

void FrontendEvents::Drain(NativePackage& package) {
    unsigned processed=0;
    while (!queue_.empty()) {
        const Message message=queue_.front(); queue_.pop_front();
        if (++processed>4096) {
            LogError("FNG message cycle in %.*s for %08x",static_cast<int>(package.Name().size()),package.Name().data(),message.event.message);
            queue_.clear(); return;
        }
        switch (message.target) {
        case 0xffffffffu: case 0xfffffffbu:
            notifications_.push_back(message.event);
            break;
        case 0xfffffffau:
            if (message.event.message==0x59bed120u) inputEnabled_=true;
            else if (message.event.message==0x5d4ce32du) inputEnabled_=false;
            break;
        case 0xfffffffdu:
            Apply(package,nullptr,package.Messages(),message); break;
        case 0u: case 0xfffffffeu: case 0xfffffffcu:
            Apply(package,nullptr,package.Messages(),message);
            if (message.target!=0xfffffffeu)
                for (auto& object:package.Objects()) Apply(package,&object,object.messages,message);
            break;
        default:
            if (auto* object=package.FindGuid(message.target)) Apply(package,object,object->messages,message);
            break;
        }
    }
}

std::vector<MainMenuEvent> FrontendEvents::TakeNotifications() {
    return std::exchange(notifications_,{});
}
std::vector<FrontendPackageRequest> FrontendEvents::TakePackageRequests() {
    return std::exchange(requests_,{});
}
} // namespace nfs::frontend::native
