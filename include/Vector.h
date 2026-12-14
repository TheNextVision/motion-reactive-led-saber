#pragma once

#include <cmath> // For mathematical functions such as sqrt, fabs

// A simple 3D vector class with basic vector operations
class Vector
{
public:
    float x, y, z; // Components of the vector

    // Default constructor: initializes all components to 0
    Vector();

    // Constructor initializing the components
    Vector(float x, float y, float z);

    // Vector addition: this + other
    Vector operator+(const Vector &other) const;

    // Vector subtraction: this - other
    Vector operator-(const Vector &other) const;

    // Scalar multiplication: this * scalar
    Vector operator*(float scalar) const;

    // Friend function for: scalar * vector (so both orders work)
    friend Vector operator*(float scalar, const Vector &vec);

    // Scalar division: this / scalar
    Vector operator/(float scalar) const;

    // Computes the magnitude (length) of the vector
    float magnitude() const;

    // Returns a normalized vector (same direction, magnitude = 1)
    Vector normalized() const;

    // Normalizes this vector in-place
    void normalizeInPlace();

    // Linear smoothing with another vector (useful e.g. for accel smoothing)
    Vector smoothWith(const Vector &other, float alpha) const;

    // Returns a vector with the magnitude of each component
    Vector abs() const;

    // Dot product
    float dot(const Vector &other) const;

    // Cross product
    Vector cross(const Vector &other) const;

    // Setter
    void set(float newX, float newY, float newZ);
};
