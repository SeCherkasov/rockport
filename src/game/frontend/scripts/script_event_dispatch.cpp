#include "game/frontend/scripts/script_events.h"
#include "game/frontend/scripts/fescript.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/engine/fengine.h"

#include <bit>

namespace nfs::frontend {
namespace {

using ForwardEvent = void NFS_THISCALL(void* holder, void* message,
                                      void* object, void* unused, void* package);
using AliasWord = unsigned __attribute__((may_alias));

volatile AliasWord& Word(void* pointer, unsigned offset) {
    return *reinterpret_cast<volatile AliasWord*>(
        reinterpret_cast<unsigned>(pointer) + offset);
}

class ScriptEventRange {
public:
    ScriptEventRange(FEPackage* package, ScriptEventPacket& packet)
        : package_(package), packet_(packet) {}

    void Run() {
        auto* const script = reinterpret_cast<volatile FEScript*>(packet_.scriptOrIndex);
        unsigned limit = packet_.limit;
        const unsigned count = script->eventCount;
        const unsigned first = packet_.first;
        auto* const records = static_cast<FEEventRecord*>(script->field_28);
        if (std::bit_cast<int>(limit) < std::bit_cast<int>(first)) {
            return;
        }
        if (limit == static_cast<unsigned>(script->duration)) {
            ++limit;
            packet_.limit = limit;
        }
        packet_.scriptOrIndex = 0u;
        if (std::bit_cast<int>(count) <= 0) {
            return;
        }

        unsigned index = 0;
        while (RecordAt(records, index)->position < first) {
            ++index;
            if (std::bit_cast<int>(index) >= std::bit_cast<int>(count)) {
                packet_.scriptOrIndex = index;
                return;
            }
        }
        packet_.scriptOrIndex = index;
        if (std::bit_cast<int>(index) >= std::bit_cast<int>(count)) {
            return;
        }
        // These two incoming words are read after the search and then held
        // across every event callback, unlike the index and upper-bound cells.
        object_ = reinterpret_cast<FEObject*>(packet_.object);
        engine_ = reinterpret_cast<FEngine*>(packet_.engine);
        record_ = RecordAt(records, index);
        for (;;) {
            if (record_->position >= limit) {
                return;
            }
            DispatchCurrent();
            const unsigned nextIndex = packet_.scriptOrIndex + 1u;
            record_ = reinterpret_cast<volatile FEEventRecord*>(
                reinterpret_cast<unsigned>(record_) + 12u);
            packet_.scriptOrIndex = nextIndex;
            if (std::bit_cast<int>(nextIndex) >= std::bit_cast<int>(count)) {
                return;
            }
            limit = packet_.limit;
        }
    }

private:
    FEPackage* const package_;
    ScriptEventPacket& packet_;
    FEngine* engine_;
    FEObject* object_;
    volatile FEEventRecord* record_;

    static volatile FEEventRecord* RecordAt(FEEventRecord* records, unsigned index) {
        return reinterpret_cast<volatile FEEventRecord*>(
            reinterpret_cast<unsigned>(records) + index * 12u);
    }

    void Queue(unsigned message, void* mapped) {
        engine_->QueueMessage(reinterpret_cast<void*>(message), object_, package_,
                              mapped, nullptr);
    }

    void Attach(unsigned guid) {
        void* const attached = FEPackage::FindObjectByGuid(package_, guid);
        FEPackage::SetAttachedObject(package_, static_cast<FEObject*>(attached), 1u);
    }

    void ForwardToHolder() {
        void* const holder = reinterpret_cast<void*>(Word(engine_, 0x108));
        auto* const slots = reinterpret_cast<ForwardEvent**>(Word(holder, 0));
        slots[6](holder, reinterpret_cast<void*>(record_->message), object_, nullptr,
                 package_);
    }

    void DispatchCurrent() {
        const unsigned kind = record_->kind;
        switch (kind) {
        case 0xfffffffau:
        case 0xfffffffbu:
        case 0xfffffffcu:
            Queue(record_->message, reinterpret_cast<void*>(kind));
            return;
        case 0xffffffffu:
            ForwardToHolder();
            return;
        case 0u: {
            const unsigned message = record_->message;
            if (message == 0x1b3909aau) {
                Attach(0u);
            } else {
                Queue(message, nullptr);
            }
            return;
        }
        default: {
            void* const mapped = FEPackage::FindObjectByGuid(package_, kind);
            const unsigned message = record_->message;
            if (message == 0x1b3909aau) {
                // The first lookup may change the event's kind. Native reads
                // it again and performs a second lookup before attachment.
                Attach(record_->kind);
            } else if (object_ != nullptr) {
                Queue(message, mapped);
            }
            return;
        }
        }
    }
};
}  // namespace

void FEPackage::IssueScriptEventsBorrowed(ScriptEventPacket& packet) {
    ScriptEventRange(this, packet).Run();
}

}  // namespace nfs::frontend
