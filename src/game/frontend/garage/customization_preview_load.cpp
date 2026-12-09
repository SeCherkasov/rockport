#include "game/attrib/collections/collection_handle.h"
#include "game/frontend/garage/customization_state_detail.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/protect/mixblock.h"

namespace nfs::protect {
struct W_7c3430;
struct W_7c33c0;
struct W_7c32e0;
struct W_666400;
struct W_666390;
struct P_7c3010;
template<class T> unsigned ApplyHooked(unsigned, unsigned);
template<class T> unsigned Apply(unsigned, unsigned);
}

namespace nfs::attrib {

}

namespace nfs::frontend {
namespace customization_preview {
using namespace customization_state;
using Hook = unsigned(unsigned, unsigned, long long);

class PreviewLoadSession {
public:
    PreviewLoadSession(CarCustomizeManager* owner, const volatile unsigned* arguments)
        : owner_(owner), arguments_(arguments) {}

    void Run() {
        token_ = BeginSession();
        SelectCar();
        platform::RunWithRuntimeCleanup(BuildAndPublish, ReleaseVehicle, this);
    }

private:
    static constexpr unsigned kInitialState = 0x9b35fe3a;
    static constexpr unsigned kResetOperand = 0xeff164cb;
    static constexpr unsigned kAdvanceOperand = 0x1974ff09;

    unsigned BeginSession() {
        volatile unsigned pair[2]{NFS_AT(data_00905E38, 8), NFS_AT(data_00905EA0)};
        const unsigned address = reinterpret_cast<unsigned>(&pair[0]);
        const unsigned encoded = protect::ApplyHooked<protect::W_7c3430>(address, address);
        protect::ApplyHooked<protect::W_7c33c0>(0xcda340f8, encoded);
        void* const player = Global<void*>(NFS_AT(bss_0091CF90));
        At<unsigned>(player, 0x12c) |= 0x20u;
        Global<unsigned char>(NFS_AT(bss_009B9E8C)) = 1;

        unsigned state = kInitialState;
        unsigned second = kResetOperand;
        for (;;) {
            unsigned first = state;
            Hook* const hook = Global<Hook*>(NFS_AT(data_008FBC8C, 4));
            unsigned answer;
            if (hook == nullptr && Global<void*>(NFS_AT(data_008FBC94)) == nullptr) {
                answer = protect::Apply<protect::P_7c3010>(state, kResetOperand);
            } else {
                const unsigned right = Global<unsigned>(NFS_AT(data_008FBD1C));
                const unsigned left = Global<unsigned>(NFS_AT(data_008FBD18));
                protect::MixBlock block;
                protect::MixConstruct<protect::M_7becc0>(&block, &first, &second);
                const long long blockAddress = static_cast<long long>(reinterpret_cast<int>(&block));
                answer = hook(left, right, blockAddress);
            }
            if (answer == kInitialState) {
                break;
            }
            const unsigned index = protect::ApplyHooked<protect::W_666400>(state, state);
            Global<unsigned>(NFS_AT(bss_009B9E3C) + index * 4u) = 0;
            state = protect::ApplyHooked<protect::W_666390>(state, kAdvanceOperand);
        }
        const unsigned limit = protect::ApplyHooked<protect::W_7c3430>(0x21, 0x21);
        protect::ApplyHooked<protect::W_7c33c0>(0x6fe3e0fc, limit);
        return protect::ApplyHooked<protect::W_7c32e0>(state, kAdvanceOperand);
    }

    void SelectCar() {
        auto* const fields = View(owner_);
        // Native 7C37BE/7C37C8 read the actual two words after protection callbacks.
        fields->field_0 = arguments_[0];
        void* const car = reinterpret_cast<void*>(arguments_[1]);
        fields->field_1c0 = nullptr;
        fields->field_4 = car;
        database_ = CurrentDatabase();
        void* const customization = RecordAt_56f100(database_, At<unsigned char>(car, 0x10));
        void* const heldCar = fields->field_4;
        CopyWords(Record(owner_), customization, 0x66);
        const unsigned vehicleKey = At<unsigned>(heldCar, 8);
        ::nfs::attrib::CollectionHandle::BindPhysicsVehicle(&vehicle_, vehicleKey);
        vehicleArmed_ = true;
    }

    static void BuildAndPublish(void* payload) {
        auto& session = *static_cast<PreviewLoadSession*>(payload);
        session.BuildRide();
        PublishRide(session.ride_);
        View(session.owner_)->field_1bc = 0;
        protect::ApplyHooked<protect::W_666390>(session.token_, 0x6fe3e0fc);
        const unsigned finalValue = protect::ApplyHooked<protect::W_7c3430>(3, 3);
        protect::ApplyHooked<protect::W_7c33c0>(0x98667b3e, finalValue);
    }

    void BuildRide() {
        const unsigned key = CurrentCarKey(owner_);
        static_cast<FEPlayerCarDB*>(database_)->ReadCustomization(key, &vehicle_);
        Vehicle(owner_)->AssignFrom(vehicle_);
        RideInfo::Initialize(&ride_, 0xffffffffu, 0, 0, 0);
        const unsigned freshKey = CurrentCarKey(owner_);
        ::nfs::frontend::FEPlayerCarDB::BuildRideForPlayer(
            reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(database_), freshKey,
            0, &ride_);
    }

    static void ReleaseVehicle(void* payload) {
        auto& session = *static_cast<PreviewLoadSession*>(payload);
        if (session.vehicleArmed_) {
            session.vehicleArmed_ = false;
            session.vehicle_.Release();
        }
    }

    CarCustomizeManager* owner_;
    const volatile unsigned* arguments_;
    void* database_;
    unsigned token_;
    attrib::CollectionHandle vehicle_;
    RideInfo ride_;
    volatile bool vehicleArmed_ = false;
};
} // namespace customization_preview

void CarCustomizeManager::LoadPreview(unsigned mode, void* car) {
    const unsigned arguments[2]{mode, reinterpret_cast<unsigned>(car)};
    LoadPreviewIncoming(arguments);
}

void CarCustomizeManager::LoadPreviewIncoming(const volatile unsigned* arguments) {
    if (customization_state::Global<unsigned char>(NFS_AT(bss_009B9E8C)) != 0) {
        return;
    }
    customization_preview::PreviewLoadSession session(this, arguments);
    session.Run();
}
} // namespace nfs::frontend
