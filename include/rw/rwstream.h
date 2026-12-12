#ifndef RW_RWSTREAM_H
#define RW_RWSTREAM_H

#include "gameware/babinary.h"
#include "gameware/bastream.h"
#include "rw/rwobject.h"
#include "rw/rwplcore.h"

void* RwStreamWriteInt32(void* stream, const void* values,
                         unsigned int numBytes);
void* RwStreamReadInt32(void* stream, void* values, unsigned int numBytes);

#endif
