#include "runtime/light.h"
#include "runtime/mk_obj.h"
#include "runtime/mk_pdata.h"
#include "runtime/mk_proc.h"
#include "runtime/mk_struct.h"
#include "platform/display.h"
#include "rw/rplight.h"
#include "rw/rwframe.h"

MkxRpLight* light_pdata;
MkObj* light_obj;

static int main_plyr_light_created;

static struct LightDefDirectional default_specular_light_def = {
    {3, 0, 1, {0.75f, 0.75f, 0.75f, 1.0f}}, {0.9f, 2.87f, 0.0f},
};

static struct LightDefDirectional default_bgnd_specular_light_def = {
    {3, 0, 2, {0.75f, 0.75f, 0.75f, 1.0f}}, {0.1f, 0.27f, 0.8f},
};

static void pre_light(void);
static void post_light(void);
static MkxRpLight* fetch_light(MkPtr** list, unsigned int type, unsigned int index);

static inline MkxRpLight* probe_mkx(MkHdr* hdr) {
    int ok;

    ok = 0;
    if (hdr != 0) {
        if (hdr->vtbl->destroy == vdestroy_mkx_rplight) {
            ok = 1;
        }
    }
    if (ok != 0) {
        return MKX_RPLIGHT_FROM_HDR(hdr);
    }
    return 0;
}

static MkxRpLight* fetch_light_associated_with_obj(MkObj* obj)
{
    unsigned int index;
    for (index = 0; index < 2; ++index) {
        MkxRpLight* entry = fetch_light(&point_light_list, 2, index);
        if (entry != 0 && MK_LIVE(entry->object.obj, entry->object.instance) == obj) {
            return entry;
        }
    }
    return 0;
}

int adjust_point_light_associated_with_obj_radius(MkObj* obj, float delta) {
    MkxRpLight* found;
    RpLight* light;
    float radius;

    found = fetch_light_associated_with_obj(obj);
    if (found != 0) {
        light = found->light;
        if (light != 0) {
            radius = light->radius + delta;
            if (radius < 0.0f) {
                radius = 0.01f;
            }
            RpLightSetRadius(light, radius);
            light = found->light;
            if (light->radius < 0.05f) {
                return 1;
            }
        } else {
            return 1;
        }
    } else {
        return 1;
    }
    return 0;
}

void obj_add_to_skinned_obj_light_list_with_ambient(MkObj* obj, LightDef* def) {
    first_mkhdr(&skinned_obj_light_list);
    load_light(def, &skinned_obj_light_list, 0);
    if (obj != 0) {
        obj->light_flags = 0x400;
    }
}

void obj_change_to_bgnd_obj_light_list(MkObj* obj, LightDef* def) {
    if (first_mkhdr(&bgnd_light_list) == 0) {
        load_light(def, &bgnd_light_list, 0);
    }
    if (obj != 0) {
        obj->light_flags = 1;
    }
}

void obj_change_to_skinned_obj_light_list(MkObj* obj, LightDef* def) {
    if (first_mkhdr(&skinned_obj_light_list) == 0) {
        load_light(def, &skinned_obj_light_list, 0);
    }
    if (obj != 0) {
        obj->light_flags = 0x400;
    }
}

RpLight* create_soft_spot_light(MkObj* parent, struct LightDefSpot* def) {
    RpLight* light;
    RwFrame* frame;
    MkObj* mkobj;

    light = RpLightCreate(0x82);
    if (light == 0) {
        return 0;
    }
    RpLightSetColor(light, &def->def.color);
    RpLightSetConeAngle(light, def->cone_angle);
    RpLightSetRadius(light, def->radius);

    if (parent != 0) {
        frame = parent->frame;
        mkobj = parent;
    } else {
        frame = RwFrameCreate();
        if (frame == 0) {
            RpLightDestroy(light);
            return 0;
        }
        mkobj = get_mkobj_frame(0x200A, frame);
    }

    _rwObjectHasFrameSetFrame(light, frame);
    mkobj->flags.transform_dirty = 1;
    mkobj->flags.bit08_7 = 1;
    mkobj->light_flags = def->def.flags;
    mkobj->pos.value.x = def->position.x;
    mkobj->pos.value.y = def->position.y;
    mkobj->pos.value.z = def->position.z;
    mkobj->ang.value.x = def->angles.x;
    mkobj->ang.value.y = def->angles.y;
    mkobj->ang.value.z = def->angles.z;
    insert_fgnd_mkobj(mkobj);
    update_mkobj(mkobj);
    RpWorldAddLight(World, light);
    return light;
}

RpLight* create_spot_light(MkObj* parent, struct LightDefSpot* def) {
    RpLight* light;
    RwFrame* frame;
    MkObj* mkobj;

    light = RpLightCreate(0x81);
    if (light == 0) {
        return 0;
    }
    RpLightSetColor(light, &def->def.color);
    RpLightSetConeAngle(light, def->cone_angle);
    RpLightSetRadius(light, def->radius);

    if (parent != 0) {
        frame = parent->frame;
        bind_rplight_to_obj(light, parent);
        mkobj = parent;
    } else {
        frame = RwFrameCreate();
        mkobj = get_mkobj_frame(0x2009, frame);
    }

    if (frame != 0) {
        _rwObjectHasFrameSetFrame(light, frame);
        mkobj->flags.transform_dirty = 1;
        mkobj->flags.bit08_7 = 1;
        mkobj->light_flags = def->def.flags;
        mkobj->pos.value.x = def->position.x;
        mkobj->pos.value.y = def->position.y;
        mkobj->pos.value.z = def->position.z;
        mkobj->ang.value.x = def->angles.x;
        mkobj->ang.value.y = def->angles.y;
        mkobj->ang.value.z = def->angles.z;
        insert_fgnd_mkobj(mkobj);
        update_mkobj(mkobj);
        RpWorldAddLight(World, light);
    } else {
        RpLightDestroy(light);
        return 0;
    }
    return light;
}

static inline RpLight* find_specular_light(MkPtr* node) {
    MkxRpLight* mkx;
    RpLight* light;

    while (node != 0) {
        mkx = probe_mkx(node->hdr);
        if (mkx != 0) {
            light = mkx->light;
            if ((int)light->object.object.subType == 1) {
                return light;
            }
        }
        node = next_mkptr(node);
    }
    return 0;
}

RpLight* create_default_bgnd_specular_light(void) {
    if (load_light(&default_bgnd_specular_light_def.def, &bgnd_spec_light_list, 0) != 0) {
        return find_specular_light(bgnd_spec_light_list);
    }
    return 0;
}

RpLight* create_default_specular_light(void) {
    if (load_light(&default_specular_light_def.def, &plyr_light_list, 0) != 0) {
        return find_specular_light(plyr_light_list);
    }
    return 0;
}

RpLight* get_bgnd_specular_light(void) {
    MkPtr* node = bgnd_spec_light_list;
    MkxRpLight* mkx;
    RpLight* light;
    MkHdr* hdr;

    while (node != 0) {
        hdr = node->hdr;
        mkx = probe_mkx(hdr);
        if (mkx != 0) {
            light = mkx->light;
            if ((int)light->object.object.subType == 1) {
                return light;
            }
        }
        node = next_mkptr(node);
    }
    return 0;
}

RpLight* get_specular_light(void) {
    MkPtr* node = plyr_light_list;
    MkxRpLight* mkx;
    RpLight* light;
    MkHdr* hdr;

    while (node != 0) {
        hdr = node->hdr;
        mkx = probe_mkx(hdr);
        if (mkx != 0) {
            light = mkx->light;
            if ((int)light->object.object.subType == 1) {
                return light;
            }
        }
        node = next_mkptr(node);
    }
    return 0;
}

static inline void restore_light_world(RpLight* light, const LightDef* def) {
    RpLightSetColor(light, &def->color);
    if (RpLightGetWorld(light) == 0) {
        RpWorldAddLight(World, light);
    }
}

void load_back_in_lights(LightDef** defs, MkPtr** list) {
    const LightDef* def;
    const struct LightDefDirectional* directional;
    MkxRpLight* entry;
    RpLight* spot_light;
    MkObj* obj;
    RpLight* ambient_light;
    LightDef** cursor;
    unsigned int spotIndex;
    int index;

    cursor = defs;
    spotIndex = 0;
    for (index = 0; index < 3; index++) {
        def = *cursor;
        if (def != 0) {
            switch (def->type) {
            case 0:
                break;
            case 2:
            case 4:
            case 5:
                continue;
            case 1:
                ambient_light = fetch_light(list, 1, 0)->light;
                if (ambient_light == 0) {
                    continue;
                }
                restore_light_world(ambient_light, def);
                break;
            case 3:
                entry = fetch_light(list, 3, spotIndex);
                spot_light = entry->light;
                if (spot_light == 0) {
                    continue;
                }
                spotIndex++;
                restore_light_world(spot_light, def);
                obj = MK_LIVE(entry->object.obj, entry->object.instance);
                if (obj != 0) {
                    directional = (const struct LightDefDirectional*)def;
                    obj->ang.value.x = directional->angles.x;
                    obj->ang.value.y = directional->angles.y;
                    obj->ang.value.z = directional->angles.z;
                    update_mkobj(obj);
                }
                break;
            }
        }
        cursor++;
    }
}

static MkxRpLight* fetch_light(MkPtr** list, unsigned int type, unsigned int index) {
    MkPtr* node;
    MkPtr* next;
    MkxRpLight* mkx;
    MkHdr* hdr;
    int lightType;

    if (list != 0) {
        node = *list;
        while (node != 0) {
            hdr = node->hdr;
            if (node->instance != hdr->instance) {
                next = node->next;
                discard_stale_mkptr(node);
                node = next;
            } else {
                mkx = probe_mkx(hdr);
                if (mkx != 0) {
                    lightType = mkx->light->object.object.subType;
                    switch (lightType) {
                    case 1:
                        if (type == 3) {
                            if (index-- == 0) {
                                return mkx;
                            }
                        }
                        break;
                    case 2:
                        if (type == 1) {
                            if (index-- == 0) {
                                return mkx;
                            }
                        }
                        break;
                    case 0x80:
                        if (type == 2) {
                            if (index-- == 0) {
                                return mkx;
                            }
                        }
                        break;
                    case 0x81:
                        if (type == 4) {
                            if (index-- == 0) {
                                return mkx;
                            }
                        }
                        break;
                    case 0x82:
                        if (type == 5) {
                            if (index-- == 0) {
                                return mkx;
                            }
                        }
                        break;
                    }
                }
                node = node->next;
            }
        }
    }
    return 0;
}

void clear_all_lights_in(MkPtr** list) {
    MkPtr* next;
    MkPtr* node;

    RpLight* light;
    MkxRpLight* mkx;

    if (list == 0) {
        return;
    }
    node = *list;
    while (node != 0) {
        if (node->instance != node->hdr->instance) {
            next = node->next;
            discard_stale_mkptr(node);
            node = next;
            continue;
        }
        mkx = probe_mkx(node->hdr);
        if (mkx != 0) {
            light = mkx->light;
            if (light != 0 && RpLightGetWorld(light) != 0) {
                RpWorldRemoveLight(World, light);
            }
        }
        node = node->next;
    }
}

void load_lights(LightDef** defs, MkPtr** list) {
    LightDef** cur;
    int index;

    main_plyr_light_created = 0;
    cur = defs;
    index = 0;
    while (index < 3) {
        if (cur[0] != 0) {
            load_light(cur[0], list, 0);
        }
        index += 1;
        cur += 1;
    }
}

#pragma push
#pragma opt_common_subs off
MkObj* load_light(LightDef* def, MkPtr** list, MkObj* parent) {
    struct LightDefPoint* point;
    struct LightDefDirectional* directional;
    RpLight* light;
    RwFrame* frame;
    MkObj* mkobj;
    MkxRpLight* mkx;
    MkPtr* node;
    MkxRpLight* headMkx;
    MkHdr* lp;
    MkProc* mkproc;
    int count;
    int procId;

    frame = 0;
    mkobj = parent;

    switch (def->type) {
    case 1:
        light = RpLightCreate(2);
        if (light == 0) {
            goto failed;
        }
        RpLightSetColor(light, &def->color);
        RpWorldAddLight(World, light);
        goto created;

    case 2:
        count = 0;
        if (list != 0) {
            node = *list;
            while (node != 0) {
                if (node->instance != node->hdr->instance) {
                    MkPtr* next = node->next;
                    discard_stale_mkptr(node);
                    node = next;
                } else {
                    node = node->next;
                    count++;
                }
            }
        }
        if (count > 1) {
            headMkx = MKX_RPLIGHT_FROM_HDR(point_light_list->hdr);
            if (MK_LIVE(headMkx->object.obj, headMkx->object.instance) != 0) {
                MkObj* owner = headMkx->object.obj;
                if (owner->hdr.instance != 0) {
                    owner->hdr.vtbl->destroy(&owner->hdr);
                }
                headMkx->object.obj = 0;
                headMkx->object.instance = 0;
            }
        }
        if (parent == 0) {
            frame = RwFrameCreate();
            if (frame == 0) {
                goto failed;
            }
            mkobj = get_mkobj_frame(0x2001, frame);
            if (mkobj == 0) {
                goto failed;
            }
        } else {
            frame = parent->frame;
        }
        light = RpLightCreate(0x80);
        if (light == 0) {
            goto failed;
        }
        _rwObjectHasFrameSetFrame(light, frame);
        RpLightSetColor(light, &def->color);
        point = (struct LightDefPoint*)def;
        RpLightSetRadius(light, point->radius);
        RpWorldAddLight(World, light);
        mkobj->light_flags = def->flags;
        mkobj->flags.airborne = 1;
        if (parent == 0) {
            mkobj->pos.value.x = point->position.x;
            mkobj->pos.value.y = point->position.y;
            mkobj->pos.value.z = point->position.z;
            insert_fgnd_mkobj(mkobj);
            update_mkobj(mkobj);
        }
        goto created;

    case 3:
        if (list == &bgnd_spec_light_list) {
            procId = 0x2008;
        } else if (list == &plyr_light_list) {
            if (main_plyr_light_created != 0) {
                procId = 0x2006;
            } else {
                procId = 0x2005;
                main_plyr_light_created = 1;
            }
        } else if (list == &bgnd_light_list) {
            procId = 0x2007;
        } else {
            procId = 0x2002;
        }
        if (parent == 0) {
            frame = RwFrameCreate();
            if (frame == 0) {
                goto failed;
            }
            mkobj = get_mkobj_frame(procId, frame);
            if (mkobj == 0) {
                goto failed;
            }
        } else {
            frame = parent->frame;
        }
        light = RpLightCreate(1);
        if (light == 0) {
            goto failed;
        }
        _rwObjectHasFrameSetFrame(light, frame);
        RpLightSetColor(light, &def->color);
        RpWorldAddLight(World, light);
        mkobj->light_flags = def->flags;
        mkobj->flags.airborne = 1;
        mkobj->flags.angular_velocity_enabled = 1;
        if (parent == 0) {
            directional = (struct LightDefDirectional*)def;
            mkobj->ang.value.x = directional->angles.x;
            mkobj->ang.value.y = directional->angles.y;
            mkobj->ang.value.z = directional->angles.z;
            insert_fgnd_mkobj(mkobj);
            update_mkobj(mkobj);
        }
        goto created;

    case 4:
        light = create_spot_light(parent, (struct LightDefSpot*)def);
        if (light != 0) {
            goto created;
        }
        goto failed;

    case 5:
        light = create_soft_spot_light(parent, (struct LightDefSpot*)def);
        if (light == 0) {
            goto failed;
        }
        goto created;

    default:
        goto failed;
    }

failed:
    if (mkobj != 0 && parent == 0) {
        if (mkobj->hdr.instance != 0) {
            mkobj->hdr.vtbl->destroy(&mkobj->hdr);
        }
        mkobj = 0;
    }
    if (frame != 0) {
        RwFrameDestroy(frame);
    }
    goto done;

created:
    light->object.object.flags = light->object.object.flags & 0xFC;
    if (def->procFn != 0) {
        mkproc = _create_mkproc_generic_tinystack(
            0x5009, 0x28, def->procFn, sizeof(MkxRpLight), &lp);
        if (mkproc != 0) {
            ((MkxRpLight*)lp)->light = light;
            mkproc->pre_destroy = pre_light;
            mkproc->destroy_cb = post_light;
            if (mkobj == 0) {
                mkobj = get_mkobj_frame(0x2003, 0);
                if (mkobj == 0) {
                    goto failed;
                }
                ((MkxRpLight*)lp)->object.obj = 0;
                ((MkxRpLight*)lp)->object.instance = 0;
            }
            ((MkxRpLight*)lp)->object.obj = mkobj;
            ((MkxRpLight*)lp)->object.instance = mkobj->hdr.instance;
        }
    }

    mkx = get_mkx_rplight(light);
    mk_append(&mkx->hdr, list);
    if (mkobj != 0) {
        if (mkx != 0) {
            mk_insert(&mkx->hdr, &mkobj->child_list);
            mkx->object.obj = mkobj;
            mkx->object.instance = mkobj->hdr.instance;
        } else {
            bind_rplight_to_obj(light, mkobj);
        }
    } else if (mkx != 0) {
        mk_insert(&mkx->hdr, &master_clean_up_list);
    }
done:
    return mkobj;
}
#pragma pop

static void post_light(void) {
    light_pdata = 0;
    light_obj = 0;
}

static void pre_light(void) {
    light_pdata = MKX_RPLIGHT_FROM_HDR(apdata);
    light_obj = MK_LIVE(light_pdata->object.obj, light_pdata->object.instance);
}
