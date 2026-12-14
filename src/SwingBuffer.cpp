#include "SwingBuffer.h"

#include <algorithm> // std::fill

SwingBuffer::SwingBuffer(size_t size) : maxSize(size), buffer(size, Vector()) {}

void SwingBuffer::addVector(const Vector &accel)
{
    if (maxSize == 0 || buffer.empty()) // guard against zero-size buffers (division/modulo by zero)
        return;
    buffer[index] = accel;
    index = (index + 1) % maxSize;
    if (index == 0)
        filled = true;
}

Vector SwingBuffer::getAverage() const
{
    size_t count = filled ? maxSize : index;
    if (count == 0)
        return Vector();

    Vector sum;
    for (size_t i = 0; i < count; ++i)
        sum = sum + buffer[i];

    return sum / static_cast<float>(count);
}

void SwingBuffer::reset()
{
    std::fill(buffer.begin(), buffer.end(), Vector());
    index = 0;
    filled = false;
}

void SwingBuffer::resize(size_t newSize)
{
    buffer.assign(newSize, Vector());
    maxSize = newSize;
    index = 0;
    filled = false;
}
