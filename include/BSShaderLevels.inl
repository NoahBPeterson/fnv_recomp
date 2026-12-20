#include "BSShaderLevels.h"

// One owner in bsshadermanager.cpp. Only the noise-map byte is initialized
// outside zero-filled storage in the PC image.
namespace BSShaderLevels
{
    int renderer = 0;
    unsigned int pixel = 0;
    unsigned int shadowMode = 0;
    unsigned int shadowFilter = 0;
    unsigned char useNoiseMap = 1;
}
