#include "game/konquest_nav.h"
#include "game/konquest_pdata.h"
#include "math/mk_float_limits.h"
#include "math/mk_math.h"
#include "math/gxMath.h"
#include "platform/io.h"
#include "runtime/asset.h"
#include "runtime/mk_mem.h"


struct KonquestNavData {
    int areaCount;
    float* areas[1];
};

enum {
    NAV_BOUNDARY_VALUE_COUNT = 3,
    NAV_PORTAL_VALUE_COUNT = 6
};

static float* nav_get_area(int areaIndex) {
    int areaCount = konquest_pdata->nav_data->areaCount;

    if (areaIndex < 0 || areaIndex >= areaCount) {
        return 0;
    }
    return konquest_pdata->nav_data->areas[areaIndex];
}

static float* calculate_vertices_of_nav_area(
    float* area, Vec* intersections, int* boundaryCount) {
    Vec previous;
    Vec first;
    float previousOffset;
    float firstOffset;
    int boundaryIndex;
    Vec current;
    float currentOffset;
    int outputIndex = 1;

    *boundaryCount = *(int*)area++;
    if (*boundaryCount > 15) {
        return 0;
    }

    previous.x = *area++;
    previous.y = 0.0f;
    previous.z = *area++;
    previousOffset = *area++;
    first.x = previous.x;
    first.y = previous.y;
    first.z = previous.z;
    firstOffset = previousOffset;
    for (boundaryIndex = 1; boundaryIndex < *boundaryCount; boundaryIndex++) {
        current.x = *area++;
        current.y = 0.0f;
        current.z = *area++;
        currentOffset = *area++;
        intersect_xz_lines(&previous, previousOffset, &current, currentOffset,
                           &intersections[outputIndex++]);
        previous.x = current.x;
        previous.y = current.y;
        previous.z = current.z;
        previousOffset = currentOffset;
    }
    intersect_xz_lines(&previous, previousOffset, &first, firstOffset,
                       intersections);
    return area;
}

static void add_nav_area_to_tile(
    KonquestTileRecord* tile, int areaIndex) {
    static int most_navigation_per_tile;

    if (tile->navigation_count < 70) {
        tile->navigation_areas[tile->navigation_count] = areaIndex;
        tile->navigation_count++;
        if (tile->navigation_count > most_navigation_per_tile) {
            most_navigation_per_tile = tile->navigation_count;
        }
    }
}

static void calc_tile_points(Vec* corners, KonquestTileRecord* tile) {
    float minZ;
    float minX;
    float maxZ;
    float maxX;

    minX = tile->position.x - 30.6f;
    maxX = tile->position.x + 30.6f;
    minZ = tile->position.z - 30.6f;
    maxZ = tile->position.z + 30.6f;

    corners[0].x = minX;
    corners[0].y = 0.0f;
    corners[0].z = minZ;
    corners[1].x = minX;
    corners[1].y = 0.0f;
    corners[1].z = maxZ;
    corners[2].x = maxX;
    corners[2].y = 0.0f;
    corners[2].z = maxZ;
    corners[3].x = maxX;
    corners[3].y = 0.0f;
    corners[3].z = minZ;
}

static void setup_per_tile_navigations(void) {
    int cornerIndex;
    Vec intersections[15];
    Vec tileCorners[4];
    int cornerOutside[4];
    int tileCount;
    int areaCount;
    int areaIndex;
    int boundaryCount;
    float* boundary;
    int tileIndex;

    tileCount = konquest_pdata->tile_width * konquest_pdata->tile_height;
    areaCount = konquest_pdata->nav_data->areaCount;
    for (areaIndex = 0; areaIndex < areaCount; areaIndex++) {
        float* area = nav_get_area(areaIndex);

        calculate_vertices_of_nav_area(area, intersections, &boundaryCount);

        for (tileIndex = 0; tileIndex < tileCount; tileIndex++) {
            float minX;
            float maxX;
            float minZ;
            float maxZ;
            int allVerticesInsideTile = 1;
            int allLeft = 1;
            int allRight = 1;
            int allBelow = 1;
            int allAbove = 1;
            int allTileCornersInsideArea = 1;
            int boundaryIndex;
            int vertexIndex;
            KonquestTileRecord* tile;

            tile = &konquest_pdata->tile_structs[tileIndex];
            minX = tile->position.x - 30.6f;
            maxX = tile->position.x + 30.6f;
            minZ = tile->position.z - 30.6f;
            maxZ = tile->position.z + 30.6f;
            calc_tile_points(tileCorners, tile);

            for (vertexIndex = 0; vertexIndex < boundaryCount; vertexIndex++) {
                Vec* vertex = &intersections[vertexIndex];

                if (vertex->x < minX) {
                    allRight = 0;
                    allVerticesInsideTile = 0;
                } else if (vertex->x > maxX) {
                    allLeft = 0;
                    allVerticesInsideTile = 0;
                } else {
                    allLeft = 0;
                    allRight = 0;
                }
                if (vertex->z < minZ) {
                    allAbove = 0;
                    allVerticesInsideTile = 0;
                } else if (vertex->z > maxZ) {
                    allBelow = 0;
                    allVerticesInsideTile = 0;
                } else {
                    allAbove = 0;
                    allBelow = 0;
                }
            }

            if (allLeft || allRight || allBelow || allAbove) {
                continue;
            }
            if (allVerticesInsideTile) {
                add_nav_area_to_tile(tile, areaIndex);
                continue;
            }
            boundary = area + 1;
            for (boundaryIndex = 0; boundaryIndex < boundaryCount;
                 boundaryIndex++) {
                Vec boundaryNormal;
                float boundaryOffset;
                int allCornersOutside = 1;
                int allCornersInside = 1;
                int tileCorner;
                int previousCorner;

                boundaryNormal.x = *boundary++;
                boundaryNormal.y = 0.0f;
                boundaryNormal.z = *boundary++;
                boundaryOffset = *boundary++;
                for (tileCorner = 0; tileCorner < 4; tileCorner++) {
                    float planeDistance = boundaryNormal.x * tileCorners[tileCorner].x +
                                          boundaryNormal.z * tileCorners[tileCorner].z;

                    if (planeDistance > boundaryOffset) {
                        cornerOutside[tileCorner] = 1;
                        allCornersInside = 0;
                        allTileCornersInsideArea = 0;
                    } else {
                        cornerOutside[tileCorner] = 0;
                        allCornersOutside = 0;
                    }
                }
                if (allCornersOutside) {
                    goto next_tile;
                }
                if (allCornersInside) {
                    continue;
                }
                previousCorner = 3;
                for (cornerIndex = 0; cornerIndex < 4;
                     cornerIndex++) {
                    if (cornerOutside[previousCorner] !=
                        cornerOutside[cornerIndex]) {
                        float threshold;
                        float currentComponent;
                        float nextComponent;
                        int crosses;

                        if (cornerIndex == 0) {
                            threshold = minZ;
                            currentComponent =
                                intersections[boundaryIndex].z;
                            nextComponent =
                                intersections[(boundaryIndex + 1) %
                                              boundaryCount].z;
                        } else if (cornerIndex == 1) {
                            threshold = minX;
                            currentComponent =
                                intersections[boundaryIndex].x;
                            nextComponent =
                                intersections[(boundaryIndex + 1) %
                                              boundaryCount].x;
                        } else if (cornerIndex == 2) {
                            threshold = maxZ;
                            currentComponent =
                                intersections[boundaryIndex].z;
                            nextComponent =
                                intersections[(boundaryIndex + 1) %
                                              boundaryCount].z;
                        } else {
                            threshold = maxX;
                            currentComponent =
                                intersections[boundaryIndex].x;
                            nextComponent =
                                intersections[(boundaryIndex + 1) %
                                              boundaryCount].x;
                        }
                        crosses = 0;
                        if (currentComponent > threshold) {
                            crosses = 1;
                        }
                        if (nextComponent > threshold) {
                            crosses ^= 1;
                        }
                        if (crosses) {
                            add_nav_area_to_tile(tile, areaIndex);
                            goto next_tile;
                        }
                    }
                    previousCorner = cornerIndex;
                }
            }

            if (allTileCornersInsideArea) {
                add_nav_area_to_tile(tile, areaIndex);
            }
        next_tile:;
        }
    }
}

void konquest_nav_init(void) {
    unsigned int artId;
    struct KonquestNavData* nav;
    int areaCount;

    artId = get_artid_of_named_item_in_slot(0x60029, "NAV", 0);
    if (artId == 0) {
        return;
    }
    nav = get_nav_data(0x60029, artId);
    if (nav != 0) {
        konquest_pdata->nav_data = nav;
        areaCount = nav->areaCount;
        konquest_pdata->area_queue = get_mem(areaCount * sizeof(int));
        if (konquest_pdata->area_queue == 0) {
            return;
        }
        konquest_pdata->area_predecessors = get_mem(areaCount * sizeof(int));
        if (konquest_pdata->area_predecessors == 0) {
            return;
        }
        setup_per_tile_navigations();
    } else {
        debug_print_message("No navigation data for this konquest level");
    }
}

static int init_nav_visited_array(int startArea) {
    int areaCount;
    int i;

    if (konquest_pdata->nav_data == 0) {
        return -1;
    }
    areaCount = konquest_pdata->nav_data->areaCount;
    if (konquest_pdata->area_queue == 0 ||
        konquest_pdata->area_predecessors == 0) {
        return -1;
    }
    if (startArea < 0 || startArea >= areaCount) {
        return -1;
    }
    for (i = 0; i < areaCount; i++) {
        konquest_pdata->area_predecessors[i] = -1;
    }
    konquest_pdata->area_predecessors[startArea] = startArea;
    return areaCount;
}

static int is_point_in_this_area(float* area, Vec* position) {
    int count = *(int*)area++;
    int i;

    for (i = 0; i < count; i++) {
        Vec normal;
        float offset;
        float distance;

        normal.x = *area++;
        normal.z = *area++;
        offset = *area++;
        distance = normal.x * position->x + normal.z * position->z;
        if (distance > offset + 0.35f) {
            return 0;
        }
    }
    return 1;
}

static int nav_find_area_for_point(Vec* position) {
    int tileIndex = get_tile_from_position(position);
    KonquestTileRecord* tile;
    int i;

    if (tileIndex < 0) {
        return -1;
    }
    tile = &konquest_pdata->tile_structs[tileIndex];
    for (i = 0; i < tile->navigation_count; i++) {
        int areaIndex = tile->navigation_areas[i];
        float* area = nav_get_area(areaIndex);

        if (is_point_in_this_area(area, position)) {
            return areaIndex;
        }
    }
    return -1;
}

int nav_what_area_is_point_in(Vec* pos, int hintArea) {
    int i;
    float* area;
    int count;
    int boundaryCount;

    if (konquest_pdata->nav_data == 0) {
        return -1;
    }
    if (hintArea < 0) {
        return nav_find_area_for_point(pos);
    }
    area = nav_get_area(hintArea);
    if (is_point_in_this_area(area, pos)) {
        return hintArea;
    }
    if (init_nav_visited_array(hintArea) < 0) {
        return -1;
    }
    boundaryCount = *(int*)area++;
    area += boundaryCount * NAV_BOUNDARY_VALUE_COUNT;
    count = *(int*)area++;
    for (i = 0; i < count; i++) {
        int adjacentIndex = *(int*)area;
        float* adjacentArea = nav_get_area(adjacentIndex);

        if (is_point_in_this_area(adjacentArea, pos)) {
            return adjacentIndex;
        }
        area += NAV_PORTAL_VALUE_COUNT;
    }
    return nav_find_area_for_point(pos);
}

static float* unit_vector_to_area(float* area, Vec* nearestNormal,
                                  float* nearestDistance,
                                  Vec* farthestNormal,
                                  float* farthestDistance,
                                  Vec* position) {
    int i;
    int inside;
    int count;

    inside = 1;
    *farthestDistance = 0.0f;
    *nearestDistance = MK_FLT_MAX;
    nearestNormal->x = nearestNormal->y = nearestNormal->z = 0.0f;
    farthestNormal->x = farthestNormal->y = farthestNormal->z = 0.0f;
    count = *(int*)area;
    area++;
    for (i = 0; i < count; i++) {
        Vec normal;
        float offset;
        float distance;

        normal.x = *area;
        area++;
        normal.y = 0.0f;
        normal.z = *area;
        area++;
        offset = *area;
        area++;
        distance = normal.x * position->x + normal.z * position->z - (offset + 0.35f);

        if (distance > 0.0f) {
            inside = 0;
            if (distance > *farthestDistance) {
                farthestNormal->x = normal.x;
                farthestNormal->z = normal.z;
                *farthestDistance = distance;
            }
            if (distance < *nearestDistance) {
                nearestNormal->x = normal.x;
                nearestNormal->z = normal.z;
                *nearestDistance = distance;
            }
        }
    }
    count = *(int*)area;
    area++;
    area += count * NAV_PORTAL_VALUE_COUNT;
    if (inside != 0) {
        return 0;
    }
    return area;
}

void nav_get_unit_vector_to_area(int areaIndex, Vec* out, Vec* pos) {
    float* area;
    float nearestDistance;
    float farthestDistance;
    Vec farthestNormal;
    Vec nearestNormal;
    float ratio;
    float inverseLength;
    float lengthSquared;

    area = nav_get_area(areaIndex);
    if (area == 0) {
        out->x = out->y = out->z = 0.0f;
        return;
    }
    if (unit_vector_to_area(area, &nearestNormal, &nearestDistance,
                            &farthestNormal, &farthestDistance, pos) == 0) {
        out->x = out->y = out->z = 0.0f;
        return;
    }
    ratio = nearestDistance / farthestDistance;
    nearestNormal.x *= ratio;
    nearestNormal.z *= ratio;
    nearestNormal.x += farthestNormal.x * (1.0f - ratio);
    nearestNormal.z += farthestNormal.z * (1.0f - ratio);
    lengthSquared = nearestNormal.x * nearestNormal.x +
                    nearestNormal.z * nearestNormal.z;
    inverseLength = gxMathFastInvSqrt(lengthSquared);
    out->x = nearestNormal.x * inverseLength;
    out->z = nearestNormal.z * inverseLength;
    out->x = -out->x;
    out->z = -out->z;
    out->y = 0.0f;
}

void nav_get_unit_vector_to_closest_area(Vec* out, Vec* pos) {
    struct KonquestNavData* nav = konquest_pdata->nav_data;
    float selectedNearest = MK_FLT_MAX;
    float selectedFarthest = MK_FLT_MAX;
    Vec selectedNearNormal;
    Vec selectedFarNormal;
    float inverseLength;
    int count;
    int areaIndex;
    float* area;

    selectedNearNormal.x = selectedNearNormal.y = selectedNearNormal.z = 0.0f;
    selectedFarNormal.x = selectedFarNormal.y = selectedFarNormal.z = 0.0f;
    if (nav == 0) {
        out->x = out->y = out->z = 0.0f;
        return;
    }
    count = nav->areaCount;
    area = (float*)&nav->areas[count];
    for (areaIndex = 0; areaIndex < count; areaIndex++) {
        Vec nearestNormal;
        Vec farthestNormal;
        float farthestDistance;
        float nearestDistance;

        area = unit_vector_to_area(area, &nearestNormal, &nearestDistance,
                                   &farthestNormal, &farthestDistance, pos);
        if (area == 0) {
            out->x = out->y = out->z = 0.0f;
            return;
        }
        if (farthestDistance < selectedFarthest) {
            selectedFarthest = farthestDistance;
            selectedNearest = nearestDistance;
            selectedNearNormal.x = nearestNormal.x;
            selectedNearNormal.z = nearestNormal.z;
            selectedFarNormal.x = farthestNormal.x;
            selectedFarNormal.z = farthestNormal.z;
        }
    }
    selectedNearNormal.x *= selectedNearest / selectedFarthest;
    selectedNearNormal.z *= selectedNearest / selectedFarthest;
    selectedNearNormal.x += selectedFarNormal.x * (1.0f - selectedNearest / selectedFarthest);
    selectedNearNormal.z += selectedFarNormal.z * (1.0f - selectedNearest / selectedFarthest);
    inverseLength = gxMathFastInvSqrt(
        selectedNearNormal.x * selectedNearNormal.x +
        selectedNearNormal.z * selectedNearNormal.z);
    out->x = selectedNearNormal.x * inverseLength;
    out->z = selectedNearNormal.z * inverseLength;
    out->x = -out->x;
    out->z = -out->z;
    out->y = 0.0f;
}

int nav_which_area_is_next(int fromArea, int toArea) {
    int areaCount;
    float* cursor;
    int head;
    int tail;
    int found;
    int result;
    int nextArea;

    found = 0;
    areaCount = init_nav_visited_array(fromArea);
    if (toArea < 0 || toArea >= areaCount) {
        return -1;
    }
    if (fromArea == toArea) {
        return fromArea;
    }

    head = 0;
    tail = 0;
    konquest_pdata->area_queue[tail++] = fromArea;
    while (tail != head && found == 0) {
        float* area;
        int count;
        int i;
        int currentArea;

        currentArea = konquest_pdata->area_queue[head++];
        area = nav_get_area(currentArea);
        cursor = area + 1;
        cursor += *(int*)area * NAV_BOUNDARY_VALUE_COUNT;
        count = *(int*)cursor++;
        for (i = 0; i < count; i++) {
            nextArea = *(int*)cursor;

            if (konquest_pdata->area_predecessors[nextArea] == -1) {
                konquest_pdata->area_queue[tail++] = nextArea;
                konquest_pdata->area_predecessors[nextArea] = currentArea;
            }
            if (nextArea == toArea) {
                found = 1;
                break;
            }
            cursor += NAV_PORTAL_VALUE_COUNT;
        }
    }
    if (found == 0) {
        return -1;
    }
    do {
        result = toArea;
        toArea = konquest_pdata->area_predecessors[toArea];
    } while (toArea != fromArea);
    return result;
}

void nav_get_unit_vector_to_nav_portal(Vec* out, Vec* pos, int areaIndex, int portalId) {
    int areaCount = konquest_pdata->nav_data->areaCount;
    float* area;
    int count;
    int i;

    if (konquest_pdata->area_queue == 0 || konquest_pdata->area_predecessors == 0) {
        return;
    }
    if (areaIndex < 0 || areaIndex >= areaCount) {
        return;
    }
    if (portalId < 0 || portalId >= areaCount) {
        return;
    }
    area = nav_get_area(areaIndex);
    count = *(int*)area++;
    area += count * NAV_BOUNDARY_VALUE_COUNT;
    count = *(int*)area++;
    for (i = 0; i < count; i++) {
        int adjacentIndex = *(int*)area;

        if (adjacentIndex == portalId) {
            Vec midpoint;
            Vec direction;
            Vec delta;
            float length;
            float side;

            area++;
            midpoint.x = *area++;
            midpoint.y = 0.0f;
            midpoint.z = *area++;
            length = *area++;
            direction.x = *area++;
            direction.y = 0.0f;
            direction.z = *area++;
            midpoint.x += direction.x * (length * 0.5f);
            midpoint.y += direction.y * (length * 0.5f);
            midpoint.z += direction.z * (length * 0.5f);
            delta.x = midpoint.x - pos->x;
            delta.z = midpoint.z - pos->z;
            delta.y = 0.0f;
            side = direction.x * delta.x + direction.z * delta.z;
            if (side >= length * 0.25f || side <= length * -0.25f) {
                out->x = delta.x;
                out->z = delta.z;
                normalize_xz(out);
                out->y = 0.0f;
            } else {
                Vec tangent;

                tangent.x = direction.z;
                tangent.z = -direction.x;
                tangent.y = 0.0f;
                out->x = tangent.x;
                out->y = tangent.y;
                out->z = tangent.z;
            }
            return;
        }
        area += NAV_PORTAL_VALUE_COUNT;
    }
}
