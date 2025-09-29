#include "altitude_utils.h"
#include <cstdlib>
#include <ctime>
#include <cmath>

namespace AltitudeUtils {

    void simulateAltitude(std::vector<int>& altitudes, int duration_sec) {
        int altitude = 1000;
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        for (int i = 0; i < duration_sec; ++i) {
            int change = 1 + std::rand() % 5;       // smooth increase
            int turbulence = std::rand() % 21 - 10; // ±10 ft random
            altitude += change + turbulence;
            altitudes.push_back(altitude);
        }
    }

    bool validateAltitude(int prev, int current) {
        return std::abs(current - prev) <= 100; // max realistic jump
    }

}
