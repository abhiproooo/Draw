#include "PlaybackEngine.h"
#include <algorithm>
#include <cmath>

namespace utdraw {

int PlaybackEngine::frameIndexAtTime(double seconds, bool loop) const {
    int total = totalFrames();
    if (total <= 0 || fps() <= 0 || seconds <= 0.0) return 0;
    long long f = static_cast<long long>(std::floor(seconds * fps()));
    if (loop) return int(f % total);
    return int(std::min<long long>(f, total - 1));
}

} // namespace utdraw
