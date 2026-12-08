#include "sofdec/sfd_error.h"
#include "sofdec/sfd_transport.h"

int SFCON_ReadTotSmplQue(SfdHandle* handle, int* samples, int* sample_rate)
{
    SfdTimerState* timer = &handle->timer_state;
    int token;
    int result;

    SFLIB_LockCs(&token);
    if (timer->sample_window.write_index -
            timer->sample_window.read_index <= 0) {
        result = 0;
        *samples = -1;
    } else {
        result = 1;
        *sample_rate = timer->sample_window.sample_rate;
        *samples = timer->sample_window.samples[
            timer->sample_window.read_index % 32];
        timer->sample_window.read_index++;
    }
    SFLIB_UnlockCs(&token);
    return result;
}

int SFCON_WriteTotSmplQue(SfdHandle* handle, int samples, int sample_rate)
{
    SfdTimerState* timer = &handle->timer_state;
    int token;
    int result;

    SFLIB_LockCs(&token);
    if (timer->sample_window.write_index -
            timer->sample_window.read_index >= 32) {
        result = 0;
    } else {
        timer->sample_window.sample_rate = sample_rate;
        result = 1;
        timer->sample_window.samples[
            timer->sample_window.write_index % 32] = samples;
        timer->sample_window.write_index++;
    }
    SFLIB_UnlockCs(&token);
    return result;
}

void SFCON_UpdateConcatTime(SfdHandle* handle, int concat_time)
{
    SfdTimerState* timer = &handle->timer_state;
    int token;
    int write_index;

    SFLIB_LockCs(&token);
    timer->sample_history.concat_time += concat_time;
    write_index = timer->sample_history.concat_index;
    write_index++;
    timer->sample_history.samples[write_index % 32] =
        timer->sample_history.concat_time;
    timer->sample_history.concat_index = write_index;
    SFLIB_UnlockCs(&token);
}

int SFCON_IsVideoEndcodeSkip(SfdHandle* handle)
{
    if (SFSET_GetCond(handle, 49) != 0 ||
        SFSET_GetCond(handle, 57) != 0) {
        return 1;
    }
    return 0;
}

int SFCON_IsSystemEndcodeSkip(SfdHandle* handle)
{
    if (SFSET_GetCond(handle, 49) != 0 ||
        SFSET_GetCond(handle, 56) != 0) {
        return 1;
    }
    return 0;
}

int SFCON_IsEndcodeSkip(SfdHandle* handle)
{
    return SFSET_GetCond(handle, 49) != 0;
}

int SFD_SetConcatPlay(SfdHandle* handle)
{
    if (SFLIB_CheckHn(handle) != 0) {
        return SFLIB_SetErr(0, 0xFF000161);
    }
    SFSET_SetCond(handle, 49, 1);
    return 0;
}
