#include "sofdec/mwsfd.h"

void mwPlySetSubtitleCh(MwsPlayer* player, int channel) {
    player->subtitle_channel = channel;
}
