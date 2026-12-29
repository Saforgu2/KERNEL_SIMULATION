#ifndef CPU_H
#define CPU_H

#include "machine.h"

typedef enum { STEP_OK, STEP_EXIT, STEP_FAULT } StepResult;

StepResult cpu_step (HWThread *hwt);

#endif