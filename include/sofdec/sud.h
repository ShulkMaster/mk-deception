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
void SUD_SearchSudDat(const char* data, int size, const char** header,
                      int* header_size);

#ifdef __cplusplus
}
#endif

#endif
