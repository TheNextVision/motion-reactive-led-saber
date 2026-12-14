#pragma once

#include <vector>

class FloatBuffer {
public:
    FloatBuffer(size_t size);

    void addValue(float value);
    float getAverage() const;
    void reset();
    void resize(size_t newSize);

private:
    std::vector<float> buffer;
    size_t maxSize;
    size_t index = 0;
    bool filled = false;
};

