#include "FloatBuffer.h"

#include <numeric>   // std::accumulate
#include <algorithm> // std::fill

FloatBuffer::FloatBuffer(size_t size) : maxSize(size), buffer(size, 0.0f) {}

void FloatBuffer::addValue(float value)
{
    if (maxSize == 0 || buffer.empty()) // guard against zero-size buffers (division/modulo by zero)
        return;
    buffer[index] = value;
    index = (index + 1) % maxSize;
    if (index == 0)
        filled = true;
}

float FloatBuffer::getAverage() const
{
    size_t count = filled ? maxSize : index;
    if (count == 0)
        return 0.0f;
    float sum = std::accumulate(buffer.begin(), buffer.begin() + count, 0.0f);
    return sum / count;
}

void FloatBuffer::reset()
{
    std::fill(buffer.begin(), buffer.end(), 0.0f);
    index = 0;
    filled = false;
}

void FloatBuffer::resize(size_t newSize)
{
    buffer.assign(newSize, 0.0f);
    maxSize = newSize;
    index = 0;
    filled = false;
}
