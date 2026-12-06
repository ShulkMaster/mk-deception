#ifndef RW_RWSTREAM_H
#define RW_RWSTREAM_H

#include "gameware/babinary.h"
#include "gameware/bastream.h"
#include "rw/rwobject.h"
#include "rw/rwplcore.h"

RWbastreamUnk02* RwStreamWriteInt32(RWbastreamUnk02* stream,
                                    const void* values,
                                    unsigned int numBytes);
RWbastreamUnk02* RwStreamReadInt32(RWbastreamUnk02* stream, void* values,
                                   unsigned int numBytes);

#endif
