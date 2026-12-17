#include "dolphin/types.h"
#include "sofdec/sfd_player.h"
#include "sofdec/mwsfd.h"

int MWSFRNA_GetOutPan(MwsPlayer* player, int channel)
{
    return SFD_GetOutPan(player->sfd, channel);
}

void MWSFRNA_SetOutPan(MwsPlayer* player, int channel, int pan)
{
    SFD_SetOutPan(player->sfd, channel, pan);
}

int MWSFRNA_GetOutVol(MwsPlayer* player)
{
    return SFD_GetOutVol(player->sfd);
}

void MWSFRNA_SetOutVol(MwsPlayer* player, int volume)
{
    SFD_SetOutVol(player->sfd, volume + 1);
}
