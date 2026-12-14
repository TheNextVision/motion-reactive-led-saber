#include "helper_math.h"
#include "config.h"

#include <Arduino.h>

// Added function wrapRotation to wrap the angle to the range [-PI, PI]
float wrapRotation(float angle)
{
    while (angle > PI)
        angle -= 2 * PI;
    while (angle < -PI)
        angle += 2 * PI;
    return angle;
}

// signedAngleBetween calculates the signed angle between two angles, which means it returns the shortest angle in radians
float signedAngleBetween(float angle1, float angle2)
{
    float diff = wrapRotation(angle2 - angle1);
    if (diff > PI)
        diff -= 2 * PI;
    if (diff < -PI)
        diff += 2 * PI;
    return diff;
}

// randomFloat is a utility function that returns a random float between two values
float randomFloat(float min, float max)
{
    // Generate a random float between min and max
    return min + static_cast<float>(rand()) / (static_cast<float>(RAND_MAX / (max - min)));
}

uint8_t gauss(float x, float mu, float sigma, float minValue, float maxValue)
{
    /*
    The `gauss` function calculates a value based on a Gaussian (normal) distribution.
    It takes an input `x` and maps it to a value between `minValue` and `maxValue` using
    the Gaussian curve defined by the parameters `mu` (mean) and `sigma` (standard deviation).

    Parameters:
    - `x` (float): The input value for which the Gaussian function is evaluated.
    - `mu` (float): The mean (center) of the Gaussian curve. This is the value of `x` at which the Gaussian curve reaches its peak.
    - `sigma` (float): The standard deviation of the Gaussian curve. This controls the "width" of the curve.
                      A smaller `sigma` results in a narrower curve, while a larger `sigma` results in a wider curve.
    - `minValue` (float): The minimum value of the output range. This is the value returned when the Gaussian function evaluates to its lowest point.
    - `maxValue` (float): The maximum value of the output range. This is the value returned when the Gaussian function evaluates to its peak.

    Return Value:
    - The function returns a `uint8_t` (unsigned 8-bit integer) value.
    - The result is the Gaussian value scaled to the range `[minValue, maxValue]` and rounded to the nearest integer.

    How It Works:
    1. Gaussian Calculation:
       - The function calculates the Gaussian value for the input `x` using the formula:
         f(x) = exp(-((x - mu)^2) / (2 * sigma^2))
       - This produces a value between `0` and `1` based on the distance of `x` from `mu`.

    2. Scaling and Shifting:
       - The Gaussian value is scaled to the range `[minValue, maxValue]`:
         result_float = minValue + (maxValue - minValue) * GaussianValue

    3. Rounding and Conversion:
       - The result is rounded to the nearest integer and converted to a `uint8_t`.
    */

    float result_float = minValue + (maxValue - minValue) * exp(-pow(x - mu, 2) / (2 * pow(sigma, 2)));

    // if (outputSerial)
    //     Serial.print("gauss result in float: "), Serial.println(result_float);

    return static_cast<uint8_t>(round(result_float));
}
