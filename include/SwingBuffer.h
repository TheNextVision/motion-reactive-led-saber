#pragma once

#include "config.h"
#include "Vector.h"

#include <vector>

// This class implements a simple ring buffer to store the last N swing accelerations
class SwingBuffer
{
private:
    std::vector<Vector> buffer;
    size_t maxSize;
    size_t index = 0;
    bool filled = false;

public:
    SwingBuffer(size_t size);

    void addVector(const Vector &accel);
    Vector getAverage() const;
    void reset();
    void resize(size_t newSize);
};