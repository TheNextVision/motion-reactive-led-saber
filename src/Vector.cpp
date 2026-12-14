#include "Vector.h"

// Default constructor, sets all components to 0
Vector::Vector() : x(0.0f), y(0.0f), z(0.0f) {}

// Constructor initializing the components
Vector::Vector(float x, float y, float z) : x(x), y(y), z(z) {}

// Vector addition
Vector Vector::operator+(const Vector &other) const
{
    return Vector(x + other.x, y + other.y, z + other.z);
}

// Vector subtraction
Vector Vector::operator-(const Vector &other) const
{
    return Vector(x - other.x, y - other.y, z - other.z);
}

// Scalar multiplication (from the right)
Vector Vector::operator*(float scalar) const
{
    return Vector(x * scalar, y * scalar, z * scalar);
}

// Scalar multiplication (from the left, as friend function)
Vector operator*(float scalar, const Vector &vec)
{
    return vec * scalar;
}

// Scalar division
Vector Vector::operator/(float scalar) const
{
    return Vector(x / scalar, y / scalar, z / scalar);
}

// Magnitude (length) of the vector
float Vector::magnitude() const
{
    return std::sqrt(x * x + y * y + z * z);
}

// Returns a new, normalized vector
Vector Vector::normalized() const
{
    float mag = magnitude();
    if (mag == 0.0f)
        return Vector(0.0f, 0.0f, 0.0f);
    return *this / mag;
}

// Normalizes the vector in-place
void Vector::normalizeInPlace()
{
    float mag = magnitude();
    if (mag != 0.0f)
    {
        x /= mag;
        y /= mag;
        z /= mag;
    }
}

// Smoothing (linear interpolation with another vector)
// alpha in [0, 1] --> 0 = no influence of other, 1 = completely other
Vector Vector::smoothWith(const Vector &other, float alpha) const
{
    return (*this * (1.0f - alpha)) + (other * alpha);
}

// Returns a vector with the magnitude of each component
Vector Vector::abs() const
{
    return Vector(std::fabs(x), std::fabs(y), std::fabs(z));
}

// Dot product
float Vector::dot(const Vector &other) const
{
    return x * other.x + y * other.y + z * other.z;
}

// Cross product
Vector Vector::cross(const Vector &other) const
{
    return Vector(
        y * other.z - z * other.y,
        z * other.x - x * other.z,
        x * other.y - y * other.x);
}

void Vector::set(float newX, float newY, float newZ)
{
    x = newX;
    y = newY;
    z = newZ;
}
