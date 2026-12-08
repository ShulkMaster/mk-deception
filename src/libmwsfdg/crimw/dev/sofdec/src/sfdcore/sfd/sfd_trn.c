#include "sofdec/sfd_transport.h"

typedef int (*SfdTransportRawCallback)(SfdHandle* handle, int parameter,
                                       int value, int reserved);

int SFTRN_IsSetup(SfdHandle* handle, int transport_index)
{
    return handle->transports[transport_index].interface != 0;
}

int SFTRN_GetTermFlg(SfdHandle* handle, int transport_index)
{
    return handle->transports[transport_index].terminated;
}

void SFTRN_SetTermFlg(SfdHandle* handle, int transport_index, int terminated)
{
    handle->transports[transport_index].terminated = terminated;
}

int SFTRN_GetPrepFlg(SfdHandle* handle, int transport_index)
{
    return handle->transports[transport_index].prepared;
}

void SFTRN_SetPrepFlg(SfdHandle* handle, int transport_index, int prepared)
{
    handle->transports[transport_index].prepared = prepared;
}

int SFTRN_CallTrtTrif(SfdHandle* handle, int transport_index,
                      int callback_index, SfdTransportValue parameter,
                      int value)
{
    const SfdTransportInterface* interface;
    SfdTransportRawCallback callback;

    interface = handle->transports[transport_index].interface;
    if (interface == 0) {
        return 0;
    }

    callback = ((const SfdTransportRawCallback*)interface)[callback_index];
    return callback(handle, parameter, value, 0);
}

int SFTRN_CallTrSetup(SfdHandle* handle, int callback_index)
{
    int i;
    SfdTransportState* transport;
    SfdTransportRawCallback callback;
    int result;

    transport = handle->transports;
    result = 0;
    for (i = 0; i < 9; i++, transport++) {
        if (transport->interface != 0) {
            callback = ((const SfdTransportRawCallback*)transport->interface)
                [callback_index];
            result = callback(handle, 0, 0, 0);
            if (result != 0) {
                break;
            }
        }
    }
    return result;
}

static void sftrn_ConnBufTrn(SfdHandle* handle, int buffer_index,
                             int transport_index)
{
    handle->buffers[buffer_index].output_transport = transport_index;
    handle->transports[transport_index].input_buffer = buffer_index;
}

static void sftrn_ConnTrnBufU(SfdHandle* handle, int transport_index,
                              int buffer_index)
{
    handle->transports[transport_index].output_buffer3 = buffer_index;
    handle->buffers[buffer_index].input_transport = transport_index;
}

static void sftrn_ConnTrnBufA(SfdHandle* handle, int transport_index,
                              int buffer_index)
{
    handle->transports[transport_index].output_buffer2 = buffer_index;
    handle->buffers[buffer_index].input_transport = transport_index;
}

static void sftrn_ConnTrnBufV(SfdHandle* handle, int transport_index,
                              int buffer_index)
{
    handle->transports[transport_index].output_buffer = buffer_index;
    handle->buffers[buffer_index].input_transport = transport_index;
}

static void sftrn_ConnTrnBuf0(SfdHandle* handle, int transport_index,
                              int buffer_index)
{
    handle->transports[transport_index].output_buffer = buffer_index;
    handle->buffers[buffer_index].input_transport = transport_index;
}

static void sftrn_BuildUsr(SfdHandle* handle)
{
    sftrn_ConnBufTrn(handle, 7, 8);
}

static void sftrn_BuildAudio(SfdHandle* handle,
                             const SfdTransportInterface** table)
{
    sftrn_ConnBufTrn(handle, 2, 3);
    sftrn_ConnTrnBuf0(handle, 3, 4);
    if (table[5] != 0) {
        sftrn_ConnBufTrn(handle, 4, 5);
        sftrn_ConnTrnBuf0(handle, 5, 6);
        sftrn_ConnBufTrn(handle, 6, 7);
    } else {
        sftrn_ConnBufTrn(handle, 4, 7);
    }
}

static void sftrn_BuildVideo(SfdHandle* handle,
                             const SfdTransportInterface** table)
{
    sftrn_ConnBufTrn(handle, 1, 2);
    sftrn_ConnTrnBuf0(handle, 2, 3);
    if (table[4] != 0) {
        sftrn_ConnBufTrn(handle, 3, 4);
        sftrn_ConnTrnBuf0(handle, 4, 5);
        sftrn_ConnBufTrn(handle, 5, 6);
    } else {
        sftrn_ConnBufTrn(handle, 3, 6);
    }
}

static void sftrn_BuildSystem(SfdHandle* handle,
                              const SfdTransportInterface** table)
{
    sftrn_ConnBufTrn(handle, 0, 1);

    if (table[2] != 0) {
        sftrn_ConnTrnBufV(handle, 1, 1);
        sftrn_BuildVideo(handle, table);
    } else {
        SFSET_SetCond(handle, 5, 0);
        handle->conditions_secondary[5] = 0;
    }

    if (table[3] != 0) {
        sftrn_ConnTrnBufA(handle, 1, 2);
        sftrn_BuildAudio(handle, table);
    } else {
        SFSET_SetCond(handle, 6, 0);
        handle->conditions_secondary[6] = 0;
    }

    if (table[8] != 0) {
        sftrn_ConnTrnBufU(handle, 1, 7);
        sftrn_BuildUsr(handle);
    }
}

static int sftrn_BuildAll(SfdHandle* handle,
                          const SfdTransportInterface** table)
{
    if (table[1] != 0) {
        sftrn_ConnTrnBuf0(handle, 0, 0);
        sftrn_BuildSystem(handle, table);
    } else if (table[2] != 0) {
        sftrn_ConnTrnBuf0(handle, 0, 1);
        sftrn_BuildVideo(handle, table);
        SFSET_SetCond(handle, 6, 0);
        handle->conditions_secondary[6] = 0;
    } else if (table[3] != 0) {
        sftrn_ConnTrnBuf0(handle, 0, 2);
        sftrn_BuildAudio(handle, table);
        SFSET_SetCond(handle, 5, 0);
        handle->conditions_secondary[5] = 0;
    } else if (table[8] != 0) {
        sftrn_ConnTrnBuf0(handle, 0, 7);
        sftrn_BuildUsr(handle);
        SFSET_SetCond(handle, 6, 0);
        SFSET_SetCond(handle, 5, 0);
        handle->conditions_secondary[6] = 0;
        handle->conditions_secondary[5] = 0;
    } else {
        return -1;
    }

    return 0;
}

static void sftrn_InitTrData(SfdTransportState* transport,
                             const SfdTransportInterface* interface)
{
    transport->terminated = 0;
    transport->prepared = 0;
    transport->interface = interface;
    transport->input_buffer = 8;
    transport->output_buffer = 8;
    transport->output_buffer2 = 8;
    transport->output_buffer3 = 8;
    transport->state = -1;
}

int SFTRN_InitHn(SfdHandle* handle, SfdTransportState* transports,
                 SfdBufferCreateConfig* create,
                 const void* buffer_setup)
{
    const SfdTransportInterface* const* interface_cursor;
    const SfdTransportSetup* setup;
    SfdTransportState* transport;
    int i;

    setup = create->transport_setup;
    interface_cursor = setup->entries;
    transport = transports;
    for (i = 0; i < 9; i++, transport++, interface_cursor++) {
        transport->context = 0;
        sftrn_InitTrData(transport, *interface_cursor);
    }

    if (sftrn_BuildAll(handle,
                       (const SfdTransportInterface**)setup->entries) != 0) {
        return SFLIB_SetErr(handle, 0xFF000302);
    }
    return 0;
}

static int sftrn_CallTrEntry(const SfdTransportInterface* const* entry,
                             int callback_index, int result)
{
    int i;
    const SfdTransportInterface* interface;
    SfdTransportRawCallback callback;

    for (i = 0; i < 15; i++, entry++) {
        interface = *entry;
        if (interface == 0) {
            break;
        }
        callback = ((const SfdTransportRawCallback*)interface)[callback_index];
        result = callback(0, 0, 0, 0);
        if (result != 0) {
            break;
        }
    }
    return result;
}

int SFTRN_Finish(SfdTransportRegistry* registry)
{
    return sftrn_CallTrEntry(registry->entries, 1, 0);
}

int SFTRN_Init(SfdTransportRegistry* registry,
               SfdTransportRegistry* source)
{
    int result;

    result = 0;
    *registry = *source;
    result = sftrn_CallTrEntry(source->entries, 0, result);
    return result;
}
