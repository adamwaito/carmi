#pragma once
// Small deterministic RNG (xorshift32). Same seed, same sequence, on every
// platform, so tests and RANDOM patterns are repeatable.

#include <cstdint>

namespace carmi {

class Rng {
 public:
  explicit Rng(uint32_t seed = 0) { reseed(seed); }

  void reseed(uint32_t seed) {
    state_ = seed * 2654435761u + 0x9E3779B9u;
    if (state_ == 0) state_ = 0x6D2B79F5u;
  }

  uint32_t next() {
    uint32_t x = state_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return state_ = x;
  }

  // Uniform-ish value in [0, n). Returns 0 when n is 0.
  uint32_t below(uint32_t n) { return n ? uint32_t((uint64_t(next()) * n) >> 32) : 0; }

 private:
  uint32_t state_ = 1;
};

}  // namespace carmi
