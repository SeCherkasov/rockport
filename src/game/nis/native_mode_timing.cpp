#include <vector>

#include "game/math/precision_arithmetic.h"
#include "game/nis/mode_timing.h"

namespace nfs::nis {
namespace {
template <class Real>
math::Calculation Product(float first, float second) {
    return math::RoundCalculation<Real>(math::Calculation(first) *
                                        math::Calculation(second));
}
template <class Real>
math::Calculation Scaled(int elapsed) {
    return math::IntegerFloatProduct<Real>(elapsed, .00025f);
}
int Difference(int a, int b) { return int(unsigned(a) - unsigned(b)); }
void PostMode(ModeTimingState& self, int code) { self.postMode(self.owner, code); }
void Start(ModeTimingState& self, const ModeTimingEnvironment& environment) {
    self.deliverStart(self.owner);
    self.startStamp = environment.clock;
    self.started = 1;
    PostMode(self, 0x14d);
}
bool HighIntensity(const ModeTimingShared& shared) {
    if (shared.intensityCount >= shared.intensityCountLimit) return true;
    return shared.intensity >= shared.intensityThreshold;
}
void Average(ModeTimingState& self, float sample) {
    math::WithPrecision([&]<class Real> {
        const math::Calculation first = Product<Real>(sample, .01f);
        const math::Calculation second = Product<Real>(self.share, .99f);
        const math::Calculation wide = math::RoundCalculation<Real>(first + second);
        volatile float slot = wide;
        float value = slot;
        self.share = value;
        if (!(wide > 0)) {
            self.share = 0;
            return;
        }
        if (1 < value) value = 1;
        self.share = value;
    });
}
}  // namespace

math::Calculation LeastModePursuerValue(const ModeTimingShared& self) {
    std::vector<ModePursuer*> gathered;
    for (auto cursor = self.pursuersBegin; cursor != self.pursuersEnd; ++cursor) {
        ModePursuer* const pursuer = *cursor;
        if (pursuer->active(pursuer->owner) > 0) gathered.push_back(pursuer);
    }
    if (gathered.empty()) return 65535.f;
    volatile float least = gathered[0]->value(gathered[0]->owner);
    for (auto* pursuer : gathered) {
        if (pursuer->value(pursuer->owner) < least)
            least = pursuer->value(pursuer->owner);
    }
    return least;
}

// Original 0x0071B4E0.
void BlendModeTimers(ModeTimingState& self, const ModeTimingEnvironment& environment) {
    math::WithPrecision([&]<class Real> {
        ModeTimingShared* const shared = environment.shared;

        int held = 0;
        if (self.angle < 45.f) {
            held = self.counter;
            self.counter = int(unsigned(held) + 1u);
        }
        self.counter = held;

        if (shared->mode == 2) {
            PostMode(self, 0x3e7);
            return;
        }

        bool opened = false;
        if (Product<Real>(self.nearRate, .125f) > shared->threshold) {
            ModeParticipant* const participant = shared->participant;
            if (participant->share(participant->owner) > .5f) {
                if (HighIntensity(*shared) != 0) {
                    self.share = std::bit_cast<float>(0x3f800000u);
                    opened = true;
                }
            }
        }

        if (!opened) {
            if (self.share >= .93f) {
                self.share = std::bit_cast<float>(0x3f4ccccdu);
            }

            const float first =
                Product<Real>(self.nearRate, .375f) > shared->threshold ? 0.86f : 0.0f;
            Average(self, first);

            const float second =
                Scaled<Real>(Difference(environment.clock, shared->runStamp)) < 2.5f
                    ? 0.86f
                    : self.share;
            Average(self, second);

            const float third =
                LeastModePursuerValue(*shared) < 2.5f ? 0.86f : self.share;
            Average(self, third);
        }

        bool settled = false;
        ModeParticipant* const participant = shared->participant;
        if (participant != nullptr) {
            settled = participant->state(participant->owner) == 2;
        }

        const int clock = environment.clock;

        if (shared->mode == 1 || settled) {
            if (Scaled<Real>(Difference(clock, shared->modeStamp)) > 4.f) {
                if (Product<Real>(self.nearRate, .35f) > shared->threshold) {
                    PostMode(self, 3);
                } else {
                    PostMode(self, 2);
                }
                self.share = std::bit_cast<float>(0x3f800000u);
                return;
            }
        }

        if (self.counter != 0) {
            return;
        }

        if (Product<Real>(self.nearRate, .5f) < self.secondAngle) {
            PostMode(self, 0);
            self.share = std::bit_cast<float>(0x3f266666u);
            return;
        }

        if (Scaled<Real>(Difference(clock, shared->modeStamp)) > 5.f ||
            self.angle > 90.f) {
            PostMode(self, 0);
            self.share = std::bit_cast<float>(0x3f266666u);
        }
    });
}

// Original 0x0071B740.
void ReviewModeTimers(ModeTimingState& self, const ModeTimingEnvironment& environment) {
    math::WithPrecision([&]<class Real> {
        ModeTimingShared* const shared = environment.shared;
        auto Since = [&](int stamp) {
            return Scaled<Real>(Difference(environment.clock, stamp));
        };

        int held = 0;
        if (self.angle < 45.f) {
            held = self.counter;
            self.counter = int(unsigned(held) + 1u);
        }
        self.counter = held;

        if (self.farRate > 600.f) {
            Start(self, environment);
            return;
        }

        const float sample =
            Product<Real>(self.nearRate, .5f) < self.secondAngle ? 1.0f : 0.0f;
        Average(self, sample);

        if (Since(shared->runStamp) < 2.f || LeastModePursuerValue(*shared) < 2.f) {
            self.share = std::bit_cast<float>(0x3e800000u);
        }

        if (Since(shared->runStamp) > 10.f && LeastModePursuerValue(*shared) > 10.f &&
            Product<Real>(self.nearRate, .8f) < self.secondAngle &&
            Since(self.shareStamp) > 10.f) {
            self.share = Product<Real>(self.share, 1.15f);
            self.shareStamp = environment.clock;
        }

        if (shared->mode == 2) {
            PostMode(self, 0x3e7);
            return;
        }

        if (Product<Real>(self.nearRate, .125f) > shared->threshold) {
            ModeParticipant* const participant = shared->participant;
            if (participant->flag(participant->owner)) {
                PostMode(self, 1);
                return;
            }
        }

        bool settled = false;
        ModeParticipant* const participant = shared->participant;
        if (participant != nullptr) {
            settled = participant->state(participant->owner) == 2;
        }

        if (Product<Real>(self.nearRate, .125f) > self.secondAngle) {
            if (shared->mode == 1 || settled) {
                PostMode(self, 3);
                return;
            }
        }

        if (self.counter == 0 && self.angle > 90.f) {
            PostMode(self, 0);
        }
    });
}

// Original 0x0071B1A0.
void WeighModeTimers(ModeTimingState& self, const ModeTimingEnvironment& environment) {
    math::WithPrecision([&]<class Real> {
        ModeTimingShared* const shared = environment.shared;
        auto Since = [&](int stamp) {
            return Scaled<Real>(Difference(environment.clock, stamp));
        };

        bool settled = false;
        {
            ModeParticipant* const participant = shared->participant;
            if (participant != nullptr) {
                settled = participant->state(participant->owner) == 2;
            }
        }

        int held = 0;
        if (!settled) {
            if (self.angle < 30.f || self.holding != 0) {
                held = self.counter;
                self.counter = int(unsigned(held) + 1u);
            }
        }
        self.counter = held;

        if (self.farRate > 600.f) {
            Start(self, environment);
            return;
        }

        {
            const float sample = self.thirdAngle < 32.f ? 1.0f : 0.0f;
            Average(self, sample);
        }

        {
            const float sample = Since(shared->runStamp) < 2.5f ? 1.0f : self.share;
            Average(self, sample);
        }

        {
            const float sample =
                LeastModePursuerValue(*shared) < 2.5f ? 1.0f : self.share;
            Average(self, sample);
        }

        const bool holding = self.holding != 0;
        if (holding) {
            float share = self.share;
            if (!(share > 0.f)) {
                share = 0.f;
            } else if (.5f < share) {
                share = .5f;
            }
            self.share = share;
        }

        if (shared->mode == 2) {
            PostMode(self, 0x3e7);
            return;
        }

        if (holding && !settled) {
            if (self.angle > 30.f || shared->sharedState == 2) {
                self.holding = 0;
                self.share = 1.0f;
                self.heldStamp = environment.clock;
            } else {
                return;
            }
        }

        if (Product<Real>(self.nearRate, .125f) > shared->threshold) {
            ModeParticipant* const participant = shared->participant;
            if (participant->flag(participant->owner)) {
                self.share = 0.86f;
                PostMode(self, 1);
                return;
            }
        }

        volatile float slot = Product<Real>(self.nearRate, .125f);
        const float bounded = slot;

        if (shared->threshold < bounded && shared->mode == 1 &&
            Since(shared->modeStamp) > 4.f && Since(shared->runStamp) > 4.f) {
            PostMode(self, 3);
            return;
        }

        if (self.counter != 0) {
            return;
        }

        const int mode = shared->mode;
        if (mode == 2) {
            return;
        }

        if (settled) {
            if (Product<Real>(self.nearRate, .35f) > shared->threshold) {
                PostMode(self, 3);
            } else {
                PostMode(self, 2);
            }
            return;
        }

        if (self.secondAngle < bounded && mode == 1) {
            PostMode(self, 3);
            return;
        }

        if (Product<Real>(self.nearRate, .5f) < self.secondAngle) {
            PostMode(self, 2);
            return;
        }

        if (self.thirdAngle < 32.f) {
            PostMode(self, 1);
            self.share = 0.35f;
        }
    });
}

}  // namespace nfs::nis
