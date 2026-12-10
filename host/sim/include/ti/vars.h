/* PC stand-in for the CE <ti/vars.h> AppVar calls picoLLM uses. */
#ifndef SIM_TI_VARS_H
#define SIM_TI_VARS_H
#include <stdint.h>
typedef struct var_t { uint16_t size; uint8_t data[1]; } var_t;
var_t *os_GetAppVarData(const char *name, int *archived);
var_t *os_CreateAppVar(const char *name, uint16_t size);
#endif
