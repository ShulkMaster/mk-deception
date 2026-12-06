#ifndef SOFDEC_SUD_H
#define SOFDEC_SUD_H

#include "dolphin/types.h"

#ifdef __cplusplus
extern "C" {
#endif

int SUD_AnalyTypeCcs(const char* data, int size);
int SUD_AnalyTypeDivField(const char* data, int size);
void SUD_Finish(void);
void SUD_Init(void);

#ifdef __cplusplus
}
#endif

#endif
