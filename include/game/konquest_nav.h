#ifndef GAME_KONQUEST_NAV_H
#define GAME_KONQUEST_NAV_H

#include "math/gxVect.h"

void nav_get_unit_vector_to_nav_portal(
    Vec* out, Vec* pos, int areaIndex, int portalId);
int nav_which_area_is_next(int fromArea, int toArea);
void nav_get_unit_vector_to_closest_area(Vec* out, Vec* pos);
void nav_get_unit_vector_to_area(int areaIndex, Vec* out, Vec* pos);
int nav_what_area_is_point_in(Vec* pos, int hintArea);
void konquest_nav_init(void);

#endif
