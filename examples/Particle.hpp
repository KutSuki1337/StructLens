#pragma once
#include <cstdint>

typedef std::uint32_t ObjectId;

template<typename T, int N>
struct Buffer {
    T values[N];
};

struct Base {
    ObjectId id;
};

struct alignas(32) Particle : public Base {
    Buffer<float, 3> position;
    alignas(16) float mass;
    void* owner;
};
