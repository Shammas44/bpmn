#ifndef _ENGINE_H_INCLUDED
#define _ENGINE_H_INCLUDED
#include "process.h"

ProcessInstance *Engine_Start(ProcessDefinition *def);
int Engine_Advance(ProcessInstance *instance);

#endif
