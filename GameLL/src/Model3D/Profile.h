#pragma once
#ifdef GAMELL_TRACY
#include <tracy/Tracy.hpp>
#define MODEL_ZONE(label) ZoneScopedN(label)
#else
#define MODEL_ZONE(label) ((void)0)
#endif
