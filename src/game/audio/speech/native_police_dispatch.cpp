#include "game/audio/speech/native_police_dispatch.h"
#include "game/audio/speech/native_speech_request_level.h"
#include "game/math/scalar/random.h"
#include "game/math/vectors/vector_normalization.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hash.h"
#include "platform/game_directory.h"
#include "core/log.h"
#include <bit>
#include <cmath>
#include <fstream>
#include <sstream>

namespace nfs::audio {
namespace {
bool StreetBits(int id, unsigned& word, unsigned& bit) {
    // MapIdToFlagBit7018C0; road IDs come from CARP road+6, not names.
    if (id >= 1 && id <= 30) {
        word = 1;
        bit = 1u << (id - 1);
        return true;
    }
    if (id >= 31 && id <= 61) {
        word = 2;
        bit = 1u << (id - 31);
        return true;
    }
    if (id == 62) {
        word = 4;
        bit = 4;
        return true;
    }
    if (id == 63) {
        word = 4;
        bit = 1;
        return true;
    }
    if (id == 85) {
        word = 4;
        bit = 8;
        return true;
    }
    if (id == 64) {
        word = 8;
        bit = 1;
        return true;
    }
    if (id >= 65 && id <= 82) {
        word = 8;
        bit = 1u << (id - 63);
        return true;
    }
    if (id == 86) {
        word = 8;
        bit = 0x100000;
        return true;
    }
    if (id == 83) {
        word = 1;
        bit = 0x40000000;
        return true;
    }
    return false;
}
unsigned LowerHash(std::string text) {
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z') {
            c += 32;
        }
    }
    return nfs::HashString(text.c_str());
}
}

void NativePoliceDispatch::EnterFrontend() {
    if (initialized_ && !driving_) {
        return;
    }
    CancelDriving();
    // LoadFrontEndResources initializes speech mode2 before reseeding the
    // existing EAX random word from45DA30. The first BSS word is zero.
    random_.EnterSpeechBank();
    random_.AudioWord(math::RandomBelow(0xffffffffu));
    driving_ = false;
    initialized_ = true;
}
void NativePoliceDispatch::CancelDriving() {
    player_.Stop();
    activeId_ = 0;
    queue_.clear();
    statuses_.clear();
}
bool NativePoliceDispatch::EnterDriving(const std::filesystem::path& root,
                                        std::string& error) {
    player_.Stop();
    activeId_ = 0;
    queue_.clear();
    statuses_.clear();
    taskReady_ = reportApplied_ = reportQueued_ = statusRaised_ = false;
    direction_ = lastStreet_ = acceptedStreet_ = 0;
    acceptedDirection_ = 0;
    smoothed_ = {};
    if (!driving_) {
        random_.EnterSpeechBank();
        bank_ = {};
        bankLoaded_ = false;
    }
    root_ = root;
    driving_ = true;
    error.clear();
    return true;
}
bool NativePoliceDispatch::LoadBank(std::string& error) {
    if (bankLoaded_) {
        return true;
    }
    std::ifstream manifest(platform::BundledAssetPath("manifests/police-speech.txt"));
    std::string kind, bank, extra;
    if (!(manifest >> kind >> bank) || kind != "bank" || manifest >> extra) {
        error = "invalid installed police speech manifest";
        return false;
    }
    if (!bank_.Load(root_, bank, error)) {
        return false;
    }
    bankLoaded_ = true;
    return true;
}
bool NativePoliceDispatch::TaskDue(unsigned now) const {
    return driving_ && (!taskReady_ || std::bit_cast<int>(now - nextTask_) >= 0);
}
bool NativePoliceDispatch::Observe(unsigned now, const NativePoliceDispatchInput& input,
                                   std::string& error) {
    if (!driving_) {
        return true;
    }
    if (!taskReady_) {
        nextTask_ = now;
        taskReady_ = true;
    }
    if (std::bit_cast<int>(now - nextTask_) < 0) {
        return true;
    }
    nextTask_ += 400; // SoundAI's actual0.1s simulation task.
    const int nextDirection = std::abs(smoothed_[0]) > std::abs(smoothed_[2])
        ? (smoothed_[0] > 0 ? 4 : 8) : (smoothed_[2] > 0 ? 2 : 1);
    if (nextDirection != direction_) {
        direction_ = nextDirection;
        directionAt_ = now;
    }
    const bool settled = math::WithPrecision([&]<class Real>() {
        return Real(std::bit_cast<int>(now - directionAt_)) * Real(.00025f) > Real(3);
    });
    const unsigned heldDirection = settled ? unsigned(direction_) : 0u;
    // CountActivePursuitVehicles71D0.. remembers street/direction only when
    // a valid street changes; otherwise the prior accepted pair survives.
    if (input.street > 0 && input.street < 0x51 && heldDirection) {
        const bool changed = lastStreet_ != input.street;
        lastStreet_ = input.street;
        if (input.phase == 0 && acceptedDirection_ != heldDirection && changed) {
            acceptedDirection_ = heldDirection;
            acceptedStreet_ = input.street;
        }
    }
    // 71D5E7 calls manager.slot38=430D20: this is countdown, not heat.
    // In the live, fully constructed non-startup owner the two counter
    // branches both reduce to this same calm predicate.
    if (!reportApplied_ && !reportQueued_ && input.phase == 2 && !input.pursuitRace &&
        !input.dday && input.countdown > 0 && input.countdown < 20) {
        unsigned first = 0, second = 0;
        if (!StreetBits(acceptedStreet_, first, second) &&
            !StreetBits(input.street, first, second)) {
            StreetBits(lastStreet_, first, second);
        }
        unsigned bearing = acceptedDirection_ ? acceptedDirection_ : heldDirection;
        if (!bearing) {
            bearing = 1u << math::RandomBelow(4);
        }
        constexpr unsigned source[8]{1, 4, 0x10, 4, 0x10, 0x10, 0x10, 2};
        unsigned reportSource = first >= 1 && first <= 8 ? source[first - 1] : 0x10;
        if (math::RandomBelow(3) == 2) {
            reportSource = 0x10;
        }
        Job report{"AnytimeEvents_Disp911Report",
            {0, 1, input.highIntensity ? 2u : 1u, 1, 1, bearing, second, first, reportSource}};
        queue_.push_back(std::move(report));
        reportQueued_ = true;
        LogInfo("Native police speech requested: countdown=%.9g heat=%.9g street=%d direction=%u",
                input.countdown, input.heat, input.street, bearing);
    }
    // SyncPlayers smooths heading after the above request, not before it.
    float direction[3];
    math::NormaliseIntoGated(input.heading.data(), direction);
    for (unsigned axis = 0; axis < 3; ++axis) {
        smoothed_[axis] = math::WithPrecision([&]<class Real>() {
            return float(Real(direction[axis]) * Real(.1f) + Real(smoothed_[axis]) * Real(.9f));
        });
    }
    error.clear();
    return true;
}
bool NativePoliceDispatch::Begin(Job job, const attrib::NativeAttributeAccess& attributes,
                                 std::string& error) {
    if (!LoadBank(error)) {
        return false;
    }
    NativeSpeechBank::Request request;
    if (!bank_.Prepare(job.event, job.masks,
            [&](unsigned range, int tag) { return random_.Draw(int(range), tag); },
            request, error)) {
        return false;
    }
    const auto* collection = attributes.image.Find(0xc593dd47u, LowerHash(job.event));
    if (!collection) {
        error = "speech event has no authored attribute collection";
        return false;
    }
    requestLevel_=NativeSpeechRequestLevel(attributes,*collection);
    retention_ = std::bit_cast<float>(attributes.Number(*collection, 0xdb3bd2f3u));
    if (!std::isfinite(retention_)) {
        error = "nonfinite authored speech retention";
        return false;
    }
    if (!player_.LoadPlaylist(request.samples, error) || !player_.Start(error)) {
        return false;
    }
    activeId_ = request.id;
    statusRaised_ = false;
    LogInfo("Native police speech started: event=%s id=%x fragments=%zu retention=%.9g",
            job.event.c_str(), activeId_, request.samples.size(), retention_);
    return true;
}
bool NativePoliceDispatch::Pump(unsigned now, bool paused, float gain,
        const attrib::NativeAttributeAccess& attributes, std::string& error) {
    if (!driving_) {
        return true;
    }
    player_.SetVolume(gain);
    if (activeId_ && !player_.Pump(paused, error)) {
        return false;
    }
    if (paused) {
        return true;
    }
    if (activeId_ && !statusRaised_ && player_.Finished()) {
        statusRaised_ = true;
        statusAt_ = now;
        statuses_.push_back(activeId_);
        // Handle71EA00 case66 schedules MoreDetails before Apply70AD40.
        if (activeId_ == 0x66) {
            const unsigned choice = unsigned(math::IntegerConversion::ToInt32(
                math::RandomScaled(4.f) + 3.f));
            queue_.push_back({"Setup_MoreDetails", {0, choice}});
        }
        LogInfo("Native police speech status: id=%x tick=%u", activeId_, now);
    }
    if (activeId_ && statusRaised_) {
        const bool expired = retention_ <= 0 || math::WithPrecision([&]<class Real>() {
            return Real(std::bit_cast<int>(now - statusAt_)) * Real(.00025f) >= Real(retention_);
        });
        if (expired) {
            LogInfo("Native police speech released: id=%x tick=%u", activeId_, now);
            if (activeId_ == 0x66) {
                reportQueued_ = false;
            }
            player_.Stop();
            activeId_ = 0;
        }
    }
    if (!activeId_ && !queue_.empty()) {
        auto job = std::move(queue_.front());
        queue_.pop_front();
        if (!Begin(std::move(job), attributes, error)) {
            return false;
        }
    }
    error.clear();
    return true;
}
unsigned NativePoliceDispatch::TakeStatus() {
    if (statuses_.empty()) {
        return 0;
    }
    unsigned value = statuses_.front();
    statuses_.erase(statuses_.begin());
    return value;
}
void NativePoliceDispatch::Acknowledge(unsigned status, bool applied) {
    if (status == 0x66 && applied) {
        reportApplied_ = true;
    }
}
}
