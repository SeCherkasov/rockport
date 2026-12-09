#pragma once

namespace nfs::video {
unsigned EstimateDecoderClock(unsigned cycles, unsigned frequency, unsigned counts);
float MadFrameRate(int rate);
float Vp6FrameRate(unsigned rate, unsigned short scale);
unsigned Vp6BudgetLevel(unsigned width, unsigned height, unsigned rate, unsigned percent);
}
