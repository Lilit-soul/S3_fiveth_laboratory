#ifndef RANDOM_HPP
#define RANDOM_HPP

#include <random>

namespace rnd {

inline std::mt19937& engine() {
    static std::mt19937 e(std::random_device{}());
    return e;
}

inline void seed(unsigned s) { engine().seed(s); }

inline int range(int lo, int hi) {
    std::uniform_int_distribution<int> d(lo, hi);
    return d(engine());
}

}

#endif