#include "sofdec/sfd_header.h"
#include "sofdec/sfd_player.h"
#include "sofdec/sfd_transport.h"
#include "sofdec/uty_mem.h"
#include "sofdec/sfh.h"

#include "runtime/asm_sequences.inc"

typedef void (*SfhdsHeaderCallback)(SfdCallbackObject object,
                                    const void* data, int size);

static unsigned char sfhds_sfhlib_work[0x204];

static SfdHeaderState* sfhds_GetProcessedHeader(SfdHeaderState* state)
{
    return state;
}

static SfdHeaderState* sfhds_GetHeaderBlock(SfdHandle* handle)
{
    return &handle->header_state;
}

static SfdHeaderState* sfhds_GetHd(SfdHandle* handle)
{
    unsigned char* source;

    if (handle->seek_state.work == 0) {
        return 0;
    }
    if (SFMPS_GetConcatCnt(handle) > 0) {
        return 0;
    }
    source = (unsigned char*)handle->seek_state.work;
    return (SfdHeaderState*)(source + 0x0C);
}

static inline int sfhds_SearchStmId(SFHHandle* decoder, int first, int last,
                                    int* exists)
{
    int stream_id;

    for (stream_id = first; stream_id <= last; stream_id++) {
        if (SFH_IsExistStmId(decoder, stream_id, exists) != 0 &&
            *exists != 0) {
            return stream_id;
        }
    }
    return 0;
}

static void sfhds_SetMvInf(SfdHandle* handle)
{
    SfdHeaderState* header =
        sfhds_GetProcessedHeader(&handle->header_state);

    handle->playback_settings.values_18[3] = header->audio_element_count;
    handle->playback_settings.values_18[4] = header->video_element_count;
    handle->playback_settings.values_18[5] = header->private_element_count;
}

int SFHDS_GetColType(SfdHandle* handle)
{
    SfdHeaderState* header =
        sfhds_GetProcessedHeader(&handle->header_state);
    SfdHeaderVideoInfo* video = &header->video;

    if (header->processed == 0) {
        return -1;
    }
    if (video->has_effective_features != 0) {
        return video->color_type;
    }
    return -1;
}

int SFHDS_GetMuxVerNum(SfdHandle* handle)
{
    SfdHeaderState* header =
        sfhds_GetProcessedHeader(&handle->header_state);

    if (header->processed != 0) {
        return header->mux_version_major * 100 + header->mux_version_minor;
    }
    return 0;
}

static int sfhds_CallS(int (*function)(SFHHandle*, unsigned char, int*),
                       SFHHandle* decoder, int stream_id)
{
    int value;

    if (function(decoder, stream_id, &value) == 0) {
        return -1;
    }
    return value;
}

static int sfhds_CallN(int (*function)(SFHHandle*, int*), SFHHandle* decoder)
{
    int value;

    if (function(decoder, &value) == 0) {
        return -1;
    }
    return value;
}

static void sfhds_AnlyVideo(SFHHandle* decoder, SfdHeaderState* header)
{
    int stream_id = header->video_stream;
    int effective_features;

    header->video.codec = sfhds_CallS(SFH_AnlyElemCodecVid, decoder, stream_id);
    header->video.bit_rate = sfhds_CallS(SFH_AnlyElemBitRate, decoder, stream_id);
    if (SFH_AnlyElemPicSz(decoder, stream_id,
                          &header->video.width, &header->video.height) == 0) {
        header->video.width = -1;
        header->video.height = -1;
    }
    header->video.picture_rate =
        sfhds_CallS(SFH_AnlyElemPicRate, decoder, stream_id);
    if (SFH_IsEffFtrInf(decoder, stream_id, &effective_features) == 0) {
        effective_features = 0;
    }
    header->video.has_effective_features = effective_features != 0;
    if (effective_features != 0) {
        header->video.color_type =
            sfhds_CallS(SFH_AnlyFtrColType, decoder, stream_id);
        header->video.picture_type =
            sfhds_CallS(SFH_AnlyFtrPicType, decoder, stream_id);
        header->video.fixed_flag =
            sfhds_CallS(SFH_AnlyFtrFixFlg, decoder, stream_id);
        header->video.sequence_header_fixed_flag =
            sfhds_CallS(SFH_AnlyFtrShcFixFlg, decoder, stream_id);
        header->video.expand = sfhds_CallS(SFH_AnlyFtrExpand, decoder, stream_id);
        header->video.gop_n = sfhds_CallS(SFH_AnlyFtrGopN, decoder, stream_id);
        header->video.gop_m = sfhds_CallS(SFH_AnlyFtrGopM, decoder, stream_id);
    }
}

static void sfhds_AnlyAudio(SFHHandle* decoder, SfdHeaderState* header)
{
    int stream_id = header->audio_stream;

    if (stream_id != 0) {
        header->audio.codec =
            sfhds_CallS(SFH_AnlyElemCodecAud, decoder, stream_id);
        header->audio.layer = sfhds_CallS(SFH_AnlyElemLayer, decoder, stream_id);
        header->audio.channel_count =
            sfhds_CallS(SFH_AnlyElemChNum, decoder, stream_id);
        header->audio.sample_rate =
            sfhds_CallS(SFH_AnlyElemSmpHz, decoder, stream_id);
    }
}

static void sfhds_AnlyUsedStmid(SFHHandle* decoder, SfdHeaderState* header)
{
    int video_stream_exists;
    int audio_stream_exists;
    int private_stream_2_exists;
    int private_stream_1_exists;
    int private_stream;

    if (SFH_IsExistStmId(decoder, 0xBD, &private_stream_1_exists) != 0 &&
        private_stream_1_exists != 0) {
        private_stream = 0xBD;
    } else {
        private_stream = 0;
    }
    header->private_stream_1 = private_stream;
    if (SFH_IsExistStmId(decoder, 0xBF, &private_stream_2_exists) != 0 &&
        private_stream_2_exists != 0) {
        private_stream = 0xBF;
    } else {
        private_stream = 0;
    }
    header->private_stream_2 = private_stream;

    header->audio_stream =
        sfhds_SearchStmId(decoder, 0xC0, 0xDF, &audio_stream_exists);
    header->video_stream =
        sfhds_SearchStmId(decoder, 0xE0, 0xEF, &video_stream_exists);
}

static void sfhds_AnlySys(SFHHandle* decoder, SfdHeaderState* header)
{
    header->header_size = sfhds_CallN(SFH_AnlyHdrSiz, decoder);
    header->pack_type = sfhds_CallN(SFH_AnlyPackType, decoder);
    header->packet_size_length = sfhds_CallN(SFH_AnlyPketSizLen, decoder);
    if (header->packet_size_length == -1) {
        header->packet_size_length = 2;
    }
    header->pack_size = sfhds_CallN(SFH_AnlyPackSiz, decoder);
    header->element_count = sfhds_CallN(SFH_AnlyNumElemTot, decoder);
    header->audio_element_count = sfhds_CallN(SFH_AnlyNumElemAud, decoder);
    header->video_element_count = sfhds_CallN(SFH_AnlyNumElemVid, decoder);
    header->private_element_count = sfhds_CallN(SFH_AnlyNumElemPrv, decoder);
    header->maximum_audio_length = sfhds_CallN(SFH_AnlyMaxPlyLenAud, decoder);
    header->maximum_video_length = sfhds_CallN(SFH_AnlyMaxPlyLenVid, decoder);
    header->maximum_frame_count = sfhds_CallN(SFH_AnlyMaxFrmNum, decoder);
}

static void sfhds_AnlyHead(SFHHandle* decoder, SfdHeaderState* header)
{
    int version_minor;
    int version_major;
    int version;
    int byte_rate;

    if (SFH_AnlyHdrToolVer(decoder, &version_major, &version_minor) == 0) {
        version_major = 0;
        version_minor = 0;
    }
    header->mux_version_major = version_major;
    header->mux_version_minor = version_minor;
    version = header->mux_version_major * 100 + header->mux_version_minor;
    if (SFH_AnlyByteRate(decoder, &byte_rate) == 0) {
        byte_rate = 0;
    }
    if (version < 110) {
        byte_rate = -byte_rate;
    }
    header->byte_rate = byte_rate;
}

static void sfhds_DoProcessHdr(SFHHandle* decoder, SfdHeaderState* header)
{
    int is_sfd_header;

    if (SFH_IsSfdHeader(decoder, &is_sfd_header) == 0) {
        is_sfd_header = 0;
    }
    if (is_sfd_header == 0) {
        return;
    }
    sfhds_AnlyHead(decoder, header);
    sfhds_AnlySys(decoder, header);
    sfhds_AnlyUsedStmid(decoder, header);
    sfhds_AnlyAudio(decoder, header);
    sfhds_AnlyVideo(decoder, header);
    header->processed = 1;
}

void SFHDS_ProcessHdr(SfdHeaderState* state)
{
    SFHHandle* decoder;
    SfdHeaderState* block;

    block = state;
    decoder = SFH_Create(block->raw_header, block->raw_header_size);

    if (decoder != 0) {
        sfhds_DoProcessHdr(decoder, block);
        SFH_Destroy(decoder);
    }
}

void SFHDS_ReprocessHdr(SfdHandle* handle)
{
    SfdHeaderState* seek_header = sfhds_GetHd(handle);

    if (seek_header != 0) {
        *sfhds_GetHeaderBlock(handle) = *seek_header;
        SFHDS_ProcessHdr(&handle->header_state);
        sfhds_SetMvInf(handle);
    }
}

static int sfhds_SetHdrRaw(SfdHandle* handle, const unsigned char* data,
                           int size)
{
    SfhdsHeaderCallback callback =
        (SfhdsHeaderCallback)SFSET_GetCond(handle, 0x4B);
    SfdCallbackObject callback_object =
        (SfdCallbackObject)SFSET_GetCond(handle, 0x4C);
    SfdHeaderState* block;
    SfdHeaderState* seek_header;
    int copy_size;

    if (callback != 0) {
        callback(callback_object, data, size);
    }
    block = sfhds_GetHeaderBlock(handle);
    if (block->processed != 0) {
        return 0;
    }
    copy_size = sizeof(block->raw_header);
    if (size < copy_size) {
        copy_size = size;
    }
    MEM_Copy(block->raw_header, data, copy_size);
    block->raw_header_size = copy_size;
    SFHDS_ProcessHdr(&handle->header_state);
    sfhds_SetMvInf(handle);
    seek_header = sfhds_GetHd(handle);
    if (seek_header != 0) {
        *seek_header = *block;
    }
    return 1;
}

asm int SFHDS_SetHdr(SfdHandle* handle, int stream_index,
                     const unsigned char* data, int size, int* header_flag)
{
    SEQ_SFHDS_SetHdr();
}

void SFHDS_FinishFhd(SfdHeaderState* state)
{
    SfdHeaderState* header = sfhds_GetProcessedHeader(state);

    header->processed = 0;
    header->byte_rate = 0;
    header->raw_header_size = 0;
}

void SFHDS_InitFhd(SfdHeaderState* state)
{
    SfdHeaderState* header = sfhds_GetProcessedHeader(state);

    header->processed = 0;
    header->mux_version_major = 0;
    header->mux_version_minor = 0;
    header->byte_rate = 0;
    header->raw_header_size = 0;
}

void SFHDS_Finish(void)
{
    SFH_Finish();
}

void SFHDS_Init(void)
{
    SFH_Init(32, (SFHHandle*)sfhds_sfhlib_work);
}
