#ifndef _ENGINE_H_INCLUDED
#define _ENGINE_H_INCLUDED
#include "proins.h"

Proins *engine_start(Prodef *def, size_t process_id);
int engine_advance(Proins *instance);

#endif
