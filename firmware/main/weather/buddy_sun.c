#include "buddy_sun.h"
#include <math.h>

#define RAD (3.14159265358979323846 / 180.0)

/* The Astronomical Almanac's low-precision sun, good to about a hundredth of a degree this century. */
bool buddy_sun_up(double latitude, double longitude, int64_t when)
{
    const double days = (double)(when - 946728000) / 86400.0; /* since noon UTC on 1 January 2000 */
    const double anomaly = fmod(357.528 + 0.9856003 * days, 360.0) * RAD;
    const double ecliptic = fmod(280.460 + 0.9856474 * days + 1.915 * sin(anomaly) + 0.020 * sin(2 * anomaly), 360.0) * RAD;
    const double tilt = (23.439 - 0.0000004 * days) * RAD;
    const double ascension = atan2(cos(tilt) * sin(ecliptic), cos(ecliptic)), declination = asin(sin(tilt) * sin(ecliptic));
    const double sidereal = fmod(280.46062 + 360.98564737 * days + longitude, 360.0) * RAD;
    const double height = sin(latitude * RAD) * sin(declination) + cos(latitude * RAD) * cos(declination) * cos(sidereal - ascension);
    /* Sunrise and sunset are when its upper edge touches the horizon, bent up by the air. */
    return height > sin(-0.833 * RAD);
}
