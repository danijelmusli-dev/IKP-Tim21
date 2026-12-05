#pragma once

// Jedino mesto gde platform uključuje windows.h (bez min/max makroa i retko korišćenih API-ja).
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
