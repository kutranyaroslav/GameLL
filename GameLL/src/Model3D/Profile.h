#pragma once
#if defined(GAMELL_TRACY) || defined(TRACY_ENABLE)
#include <tracy/Tracy.hpp>
#define MODEL_ZONE(label) ZoneScopedN(label)
#else
#define MODEL_ZONE(label) ((void)0)
#endif
