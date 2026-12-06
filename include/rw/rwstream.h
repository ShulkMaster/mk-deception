#ifndef RW_RWSTREAM_H
#define RW_RWSTREAM_H

#include "gameware/babinary.h"
#include "gameware/bastream.h"
#include "rw/rwobject.h"
#include "rw/rwplcore.h"

RWbastreamUnk02* RwStreamOpen(int type, int accessType, void* data);
int RwStreamClose(RWbastreamUnk02* stream, void* data);
unsigned int RwStreamRead(RWbastreamUnk02* stream, void* buffer,
                          unsigned int length);
RWbastreamUnk02* RwStreamWrite(RWbastreamUnk02* stream, const void* buffer,
                               unsigned int length);
void* RwMemNative32(void* memory, unsigned int size);
void* RwMemLittleEndian32(void* memory, unsigned int size);
void* RwMemLittleEndian16(void* memory, unsigned int size);
void* RwStreamWriteReal(void* stream, const float* values,
                        unsigned int numBytes);
RWbastreamUnk02* RwStreamWriteInt32(RWbastreamUnk02* stream,
                                    const void* values,
                                    unsigned int numBytes);
void* RwStreamReadReal(void* stream, float* values, unsigned int numBytes);
RWbastreamUnk02* RwStreamReadInt32(RWbastreamUnk02* stream, void* values,
                                   unsigned int numBytes);

#endif
