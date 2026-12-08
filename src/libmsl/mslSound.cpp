#include "msl/mslBank.h"

#include "msl/mslsupport.h"
#include "msl/mslWave.h"
#include "msl/mslgcn.h"
#include "msl/mslSound_internal.h"
#include "msl/mslPlayable.h"
#include "mw/mwMemHeap.h"
static void mslSoundDeactivate(_mslSound* sound, int immediate);


/* TODO: [provisional] linker-stripped (MAP UNUSED 0x50); mslSoundNew allocation without the init, compiles to 0x50. */
extern "C" _ListNode* mslSoundGet(void) {
    _ListNode* node = ListNodeAlloc(&g_listPoolSound);

    if (node == 0) {
        mslDebugPrintf(
            "Error!  Out of sound resources (MSL_MAX_SOUNDS=%d).\n",
            0x708);
    }
    return node;
}

extern "C" int mslSoundIsValid(u32 handle) {
    _ListNode* node = ListNodeFind(&g_listPoolSound, handle);

    if (node == 0) {
        return 0;
    }

    _mslSound* sound =
        (_mslSound*)ListNodeData(0, node);

    if (sound == 0 || sound->definition == 0 ||
        sound->definition->command_count == 0) {
        return 0;
    }
    return 1;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x58); name read from the first command's source inferred, compiles to 0x58. */
const char* _mslSoundGetName(_mslSound* sound) {
    if (sound->definition == 0 || sound->definition->commands == 0) {
        mslDebugPrintf("mslSoundGetName %x has no cmd list!\n", sound);
        return 0;
    }
    return (const char*)sound->definition->commands->source.pointer;
}

int _mslSoundIsPlaying(_mslSound* sound) {
    if (sound == 0) {
        mslDebugPrintf("mslSoundIsPlaying: NULL sound\n");
        return 0;
    }
    if ((sound->flags & 0x8000) != 0) {
        return 1;
    }
    return 0;
}

extern "C" void mslUpdateTracks(_mslSystem* system) {
    u32 track_index;
    int saved_guard;
    int priority;

    priority = 0;
    saved_guard = system->sound_list_guard;
    system->sound_list_guard = 0;
    for (track_index = 0; track_index < system->track_count;
         track_index++) {
        _mslSound* sound = system->tracks[track_index].sound;

        if (sound != 0) {
            if (_mslSoundIsPlaying(sound) != 0) {
                continue;
            }
            priority = sound->priority;
            mslSoundDeactivate(sound, sound->flags & 1);
        }

        mslBankSoundEntry* bank_sound =
            mslQueueGet(system->tracks[track_index].queue);

        if (bank_sound != 0) {
            _ListNode* node =
                mslBankSoundUse(bank_sound, system);

            if (node != 0) {
                _mslSound* next_sound =
                    (_mslSound*)ListNodeData(0, node);

                next_sound->flags |= 1;
                next_sound->priority = priority;
                next_sound->track = track_index;
                asyncLoadSound(
                    system, bank_sound->owner_bank,
                    bank_sound, callbackPlay, node);
            } else {
                mslDebugPrintf(
                    "Track %d failed to play next in Q; "
                    "skipping\n",
                    track_index);
            }
        }
    }
    system->sound_list_guard = saved_guard;
}

extern "C" int mslSoundEnd(_mslSound* sound) {

    mslSoundDeactivate(sound, sound->flags & 1);
    return 0;
}

void _mslSoundStop(_mslSound* sound) {
    mslSoundDeactivate(sound, 1);
}

static inline void mslSoundUnCopyInline(_ListNode* node) {
    int i;
    _mslCmdItem* command;
    _mslSound* sound;

    sound = (_mslSound*)ListNodeData(0, node);

    if (sound == currentUpdateSound) {
        currentUpdateSound = 0;
    }

    if (sound->definition != 0) {
        if (sound->definition->commands != 0) {
            command = sound->definition->commands;
            for (i = 0; i < sound->definition->command_count;
                 i++, command++) {
                if (command->type == 1 &&
                    command->attached_wave != 0) {
                    mslWaveUnCopy(
                        sound->system, command->attached_wave);
                    command->attached_wave = 0;
                }
            }
            _mwMemFree(sound->definition->commands, 0, 0);
            sound->definition->commands = 0;
        }
        _mwMemFree(sound->definition, 0, 0);
        sound->definition = 0;
    }

    sound->bank_sound_entry = 0;
    _ListNode* list = node;
    ListNodeFree(
        &g_listPoolSound, ListRemove(&list));
}

static void mslSoundDeactivate(_mslSound* sound, int immediate) {
    _ListNode* sound_node = 0;
    mslRuntimeWave* wave = sound->waves;
    _ListNode* adjustment;

    while (wave != 0) {
        mslRuntimeWave* next = wave->next;

        mslWaveStop(sound->system, wave);
        wave = next;
    }
    sound->waves = 0;

    adjustment = sound->adjustments;
    while (adjustment != 0) {
        ListNodeFree(
            &g_listPoolAdjust, ListRemove(&adjustment));
    }
    sound->adjustments = 0;

    if (immediate != 0) {
        if (sound->track >= 0) {
            sound->system->tracks[sound->track].sound = 0;
            sound->track = -1;
        }

        ListPool* pool = &g_listPoolSound;
        int index = sound - (_mslSound*)pool->elements;

        sound_node = &pool->nodes[index];
        sound_node = ListRemove(&sound_node);
    }

    sound->flags &= ~0x8000;
    if (sound->system->sound_list_guard != 0) {
        mslUpdate(sound->system);
    }

    if (immediate != 0) {
        mslBankSoundEntry* bank_sound =
            sound->bank_sound_entry;
        mslSoundUnCopyInline(sound_node);

        if (bank_sound != 0) {
            mslBankSoundUnUse(bank_sound);
        } else {
            mslDebugPrintf("WARNING: Not unusing mbs in mslSoundDeactivate.\n");
        }
    }
}


void _mslSoundUnPause(_mslSound* sound) {
    if (_mslSoundIsPlaying(sound) != 0 &&
        sound->update_time != 0.0f) {
        float current_time = mslGetTime();
        mslRuntimeWave* wave = sound->waves;
        _ListNode* adjustment;

        while (wave != 0) {
            mslWaveUnPause(sound->system, wave);
            wave = wave->next;
        }

        sound->end_time +=
            current_time - sound->update_time;

        adjustment = sound->adjustments;
        while (adjustment != 0) {
            mslAdjustment* adjust =
                (mslAdjustment*)ListNodeData(0, adjustment);

            adjust->start_time +=
                current_time - sound->update_time;
            adjust->end_time +=
                current_time - sound->update_time;
            ListNext(&adjustment);
        }

        sound->update_time = 0.0f;
    }
}


void _mslSoundPause(_mslSound* sound) {
    if (_mslSoundIsPlaying(sound) != 0) {
        float update_time = sound->update_time;

        if (!update_time) {
            mslRuntimeWave* wave;

            sound->update_time = mslGetTime();
            wave = sound->waves;
            while (wave != 0) {
                mslWavePause(sound->system, wave);
                wave = wave->next;
            }
        }
    }
}

static void fn_stub1(u32 handle) {
    mslDebugPrintf("PlayUnPrep: NULL sound pointer.\n");
    mslDebugPrintf("PlayUnPrep: INVALID sound ID %08x.\n", handle);
}

static void fn_stub2(u32 handle, int track, int track_count) {
    mslDebugPrintf("PlayAfterPrep: NULL sound pointer.\n");
    mslDebugPrintf("PlayAfterPrep: INVALID sound ID %08x.\n", handle);
    mslDebugPrintf("Can't find any free MSL tracks\n");
    mslDebugPrintf("sound->track larger than number of tracks in mslInit: %d > %d\n",
        track, track_count);
}

static void fn_stub3(u32 handle, int track) {
    mslDebugPrintf("SoundKick error: invalid sound pointer\n");
    mslDebugPrintf("SoundKick error: invalid sound ID %08x.\n", handle);
    mslDebugPrintf("Kick'd on invalid track %d\n", track);
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x94); mslSoundPlayNow's inlined activation, compiles to 0x94; int return of 1 inferred from the size. */
extern "C" int mslSoundActivate(_ListNode* node) {
    _ListNode* active_node = node;
    _mslSound* active_sound =
        (_mslSound*)ListNodeData(0, node);

    active_sound->end_time =
        active_sound->current_command->value + mslGetTime();
    active_sound->update_time = 0.0f;
    active_node = ListRemove(&active_node);
    ListInsert(
        &active_sound->system->active_sounds, active_node);
    active_sound->system->tracks[active_sound->track].sound = active_sound;
    active_sound->flags |= 0x8000;
    return 1;
}

void mslSoundResetCmds(_mslSound* sound) {
    sound->current_command = sound->definition->commands;
    while (sound->current_command->type != 7) {
        if (sound->current_command->type == 6) {
            sound->current_command->command_state = 0;
        }
        sound->current_command++;
    }
    sound->current_command = sound->definition->commands;
}

int mslTrackPrioritySteal(_mslSound* sound) {
    int result;
    _mslSound* current = sound->system->tracks[sound->track].sound;

    if (current != 0) {
        if (current->priority > sound->priority) {
            result = -1;
        } else {
            mslSoundDeactivate(current, current->flags & 1);
            sound->system->tracks[sound->track].sound = 0;
            result = 1;
        }
    } else {
        result = 0;
    }
    return result;
}

int mslTrackAcquire(_mslSound* sound, u32 play_flags) {
    if (sound->track == -1) {
        int track;

        for (track = sound->system->track_count; track < 0x40; track++) {
            if (sound->system->tracks[track].sound == 0) {
                sound->track = track;
                break;
            }
        }
        if (sound->track == -1) {
            mslDebugPrintf("Can't find any free MSL tracks\n");
            return -1;
        }
    } else {
        if (sound->system->track_count <= (u32)sound->track) {
            mslDebugPrintf("sound->track larger than number of tracks in mslInit: %d > %d\n",
                sound->track, sound->system->track_count);
            return -1;
        }
        if ((play_flags & 8) == 0) {
            if (mslTrackPrioritySteal(sound) < 0) {
                return -1;
            }
        }
    }
    return sound->track;
}

extern "C" int mslSoundPlayNow(_ListNode* node) {
    _mslSound* sound =
        (_mslSound*)ListNodeData(0, node);

    if (mslTrackAcquire(sound, sound->flags & ~8) < 0) {
        return 0;
    }

    mslSoundResetCmds(sound);

    if ((sound->flags & 8) == 0) {
        mslSoundActivate(node);
    } else {
        mslWavePlay(
            sound->system, sound,
            sound->current_command->attached_wave, 0);
    }

    if (sound->system->sound_list_guard == 1) {
        mslUpdate(sound->system);
    }
    return 1;
}

extern "C" int mslSoundAttach(
    _mslSound* sound, mslBankSoundEntry* bank_sound) {
    _mslCmdItem* wave_command;
    const _mslSound* base_sound;
    mslBankSoundDefinition* definition;
    _mslCmdItem* source_command;
    int i;

    if (sound->bank_sound_entry == bank_sound) {
        return 0;
    }

    base_sound = bank_sound->sound;
    sound->end_time = 0.0f;
    sound->bank_sound_entry = bank_sound;
    sound->adjustments = 0;
    sound->waves = 0;
    sound->update_time = 0.0f;
    sound->bank_ref_count = 0;
    sound->callback_data = 1;

    definition = (mslBankSoundDefinition*)_mwMemMalloc(
        MWSOUND_HEAP, sizeof(mslBankSoundDefinition), 3, 0, 0, 0);
    sound->definition = definition;
    if (definition == 0) {
        return 1;
    }

    definition->command_count =
        base_sound->definition->command_count;
    definition->commands = (_mslCmdItem*)_mwMemMalloc(
        MWSOUND_HEAP,
        definition->command_count * sizeof(_mslCmdItem),
        3, 0, 0, 0);
    if (definition->commands != 0) {
        _mslCmdItem* command;
        source_command = base_sound->definition->commands;
        command = definition->commands;
        for (i = 0; i < definition->command_count;
             i++, command++, source_command++) {
            command->source.offset = source_command->source.offset;
            command->target.offset = source_command->target.offset;
            command->type = source_command->type;
            command->pad09 = source_command->pad09;
            command->wave_value = source_command->wave_value;
            command->unknown0C = source_command->unknown0C;
            command->command_state = source_command->command_state;
            command->attached_wave = source_command->attached_wave;
            command->value = source_command->value;
            command->duration = source_command->duration;
            command->volume = source_command->volume;
            command->pan = source_command->pan;
            command->pitch = source_command->pitch;
            command->unknown2C = source_command->unknown2C;
            if (command->source.pointer != 0) {
                command->source.pointer =
                    source_command->source.pointer;
            } else {
                command->source.pointer = 0;
            }
            if (command->target.pointer != 0) {
                command->target.pointer =
                    source_command->target.pointer;
            } else {
                command->target.pointer = 0;
            }
        }

        sound->current_command = definition->commands;
        wave_command = sound->current_command;
        for (i = 0; i < definition->command_count; i++, wave_command++) {
            if (wave_command->type == 1) {
                wave_command->attached_wave = mslWaveCopy(
                    sound->system, wave_command->attached_wave,
                    bank_sound->owner_bank,
                    (const char*)wave_command->source.pointer, 1);
                if (wave_command->attached_wave == 0) {
                    int j;
                    _mslCmdItem* rollback = sound->current_command;

                    for (j = 0; j < i; j++, rollback++) {
                        if (rollback->type == 1) {
                            mslWaveUnCopy(
                                sound->system,
                                rollback->attached_wave);
                        }
                        rollback->attached_wave = 0;
                    }
                    goto failure_cleanup;
                }
            }
        }

        return 0;
    }

failure_cleanup:
    definition = sound->definition;
    if (definition != 0) {
        _mwMemFree(definition->commands, 0, 0);
        definition->commands = 0;
        _mwMemFree(definition, 0, 0);
        sound->definition = 0;
    }
    sound->bank_sound_entry = 0;
    return 1;
}


extern "C" int mslSoundIsReady(_mslSound* sound) {
    mslBankSoundDefinition* definition;
    int command_count;
    _mslCmdItem* command;

    if (sound == 0 ||
        sound->bank_sound_entry == 0 ||
        (definition = sound->definition) == 0 ||
        definition->commands == 0) {
        return 0;
    }

    command_count = definition->command_count;
    command = definition->commands;
    while (command_count != 0) {
        if (command->type == 1) {
            mslRuntimeWave* wave = command->attached_wave;

            if (wave == 0) {
                return 0;
            }
            if ((wave->flags & 2) != 0) {
                mslPlayable* playable = wave->playable;

                if (playable == 0) {
                    return 0;
                }
                if (playable->IsReadyToPlay() == 0) {
                    return 0;
                }
            }
        }
        command++;
        command_count--;
    }
    return 1;
}

extern "C" void mslSoundUnCopy(_ListNode* node) {
    int i;
    _mslCmdItem* command;
    _mslSound* sound;

    sound = (_mslSound*)ListNodeData(0, node);

    if (sound == currentUpdateSound) {
        currentUpdateSound = 0;
    }

    if (sound->definition != 0) {
        if (sound->definition->commands != 0) {
            command = sound->definition->commands;
            for (i = 0; i < sound->definition->command_count;
                 i++, command++) {
                if (command->type == 1 &&
                    command->attached_wave != 0) {
                    mslWaveUnCopy(
                        sound->system, command->attached_wave);
                    command->attached_wave = 0;
                }
            }
            _mwMemFree(sound->definition->commands, 0, 0);
            sound->definition->commands = 0;
        }
        _mwMemFree(sound->definition, 0, 0);
        sound->definition = 0;
    }

    sound->bank_sound_entry = 0;
    _ListNode* list = node;
    ListNodeFree(
        &g_listPoolSound, ListRemove(&list));
}

extern "C" void mslSoundUncommit(_mslSound* sound) {
    int i;
    _mslCmdItem* command = sound->definition->commands;

    for (i = 0; i < sound->definition->command_count;
         i++, command++) {
        if (command->type == 1 && command->attached_wave != 0) {
            command->attached_wave->flags &= ~0x40;
        }
    }
}

extern "C" void mslCmdsUnLoad(
    _mslSystem* system, _mslBank* bank,
    mslBankSoundDefinition* definition) {
    int i;
    _mslCmdItem* command = definition->commands;

    for (i = 0; i < definition->command_count; i++, command++) {
        if (command->type == 1 && command->attached_wave != 0) {
            unsigned char release_base =
                command->attached_wave != 0 &&
                (command->attached_wave->flags & 0x40) == 0;

            mslWaveUnCopy(system, command->attached_wave);
            command->attached_wave = 0;
            if (release_base) {
                mslBankWaveEntry* bank_wave =
                    mslBankWavesFind(
                        bank, (const char*)command->source.pointer);

                if (bank_wave == 0) {
                    mslDebugPrintf(
                        "MSL: wave %s not found in sound unload\n",
                        command->source.pointer);
                } else if (bank_wave->wave != 0) {
                    bank_wave->wave->use_count--;
                    if (bank_wave->wave->use_count == 0) {
                        mslWaveUnLoad(system, bank_wave->wave);
                        bank_wave->wave = 0;
                    } else if (bank_wave->wave->use_count < 0) {
                        mslDebugPrintf(
                            "Problem!  wave use count < 0\n");
                    }
                }
            }
        }
    }
}

extern "C" int mslSoundUnLoad(_mslSound* sound) {
    mslCmdsUnLoad(sound->system, sound->owner_bank, sound->definition);

    ListPool* pool = &g_listPoolSound;
    int index = sound - (_mslSound*)pool->elements;
    _ListNode* node = &pool->nodes[index];

    ListNodeFree(
        &g_listPoolSound, ListRemove(&node));
    return 0;
}

static inline void mslSoundInit(_ListNode* node, _mslSystem* system) {
    if (node != 0) {
        _mslSound* sound =
            (_mslSound*)ListNodeData(0, node);

        sound->system = system;
        sound->definition = 0;
        sound->volume = 1.0f;
        sound->pan = 0.0f;
        sound->pitch = 1.0f;
        sound->volume_scale = 1.0f;
        sound->pan_offset = 0.0f;
        sound->pitch_scale = 1.0f;
        sound->bank_ref_count = 0;
        sound->callback_data = 0;
    }
}


extern "C" _ListNode* mslSoundNew(_mslSystem* system, int unused) {
    _ListNode* node = ListNodeAlloc(&g_listPoolSound);

    if (node == 0) {
        mslDebugPrintf(
            "Error!  Out of sound resources (MSL_MAX_SOUNDS=%d).\n",
            0x708);
    }
    mslSoundInit(node, system);
    return node;
}


extern "C" int mslCmdsLoad(
    _mslSystem* system, _mslBank* bank,
    mslBankSoundDefinition* definition, u32 flags) {
    int lod_flags = flags & 2;
    int i;
    _mslCmdItem* command = definition->commands;

    for (i = 0; i < definition->command_count; i++, command++) {
        if (command->type == 1) {
            mslBankWaveEntry* bank_wave =
                mslBankWavesFind(
                    bank, (const char*)command->source.pointer);

            if (bank_wave == 0) {
                mslDebugPrintf(
                    "Can't find wave %s!\n", command->source.pointer);
                _MSL_GCN_BREAK();
                mslCmdsUnLoad(system, bank, definition);
                _MSL_GCN_BREAK();
                return 0;
            }

            if (bank_wave->wave == 0) {
                u32 wave_flags = 0;

                if ((bank_wave->flags & 1) != 0) {
                    wave_flags |= 2;
                }
                if (lod_flags == 0) {
                    wave_flags |= 0x40;
                }

                bank_wave->wave = mslWaveLoad(
                    system, bank, bank_wave->name.pointer, wave_flags);
                if (bank_wave->wave != 0) {
                    bank_wave->owner_bank = bank;
                    bank_wave->wave->use_count = 1;
                } else {
                    if (mslNameIsToken(bank_wave->name.offset)) {
                        mslDebugPrintf(
                            "Unable to load wave: [%08x]\n",
                            bank_wave->name.offset);
                    } else {
                        mslDebugPrintf(
                            "Unable to load wave: [%s]\n",
                            bank_wave->name.pointer);
                    }
                    _MSL_GCN_BREAK();
                    mslCmdsUnLoad(system, bank, definition);
                    _MSL_GCN_BREAK();
                    return 0;
                }
            } else {
                if (lod_flags == 0) {
                    bank_wave->wave->flags |= 0x40;
                }
                bank_wave->wave->use_count++;
            }

            command->attached_wave = mslWaveCopy(
                system, bank_wave->wave, bank, bank_wave->name.pointer, 0);
            if (command->attached_wave == 0) {
                _MSL_GCN_BREAK();
                mslCmdsUnLoad(system, bank, definition);
                _MSL_GCN_BREAK();
                mslDebugPrintf("mslSoundLoad: Wave Copy Failed\n");
                return 0;
            }
            command->attached_wave->command_value =
                command->wave_value;
        }
    }
    return 1;
}


extern "C" _mslSound* mslSoundLoad(
    _mslSystem* system, _mslBank* bank,
    mslBankSoundDefinition* definition, u32 flags) {
    _mslSound* result = 0;

    if (mslCmdsLoad(system, bank, definition, flags) == 0) {
        return 0;
    }

    _ListNode* node = mslSoundNew(system, 0);

    if (node != 0) {
        result = (_mslSound*)ListNodeData(0, node);
        result->definition = definition;
        result->current_command = result->definition->commands;
        result->flags = flags;
    }
    return result;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x80); mslSoundSetPan body on pitch_scale, compiles to 0x80; field choice inferred. */
extern "C" void mslSoundSetDuckPitch(u32 handle, float value) {
    _ListNode* node = ListNodeFind(&g_listPoolSound, handle);

    if (node == 0) {
        mslDebugPrintf(
            "%s failed (%s == %08x).\n", "mslSoundSetDuckPitch",
            "WRAPPED_ARG", handle);
    } else {
        ((_mslSound*)ListNodeData(0, node))->pitch_scale = value;
    }
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x80); mslSoundSetPan body on pan_offset, compiles to 0x80; field choice inferred. */
extern "C" void mslSoundSetDuckPan(u32 handle, float value) {
    _ListNode* node = ListNodeFind(&g_listPoolSound, handle);

    if (node == 0) {
        mslDebugPrintf(
            "%s failed (%s == %08x).\n", "mslSoundSetDuckPan",
            "WRAPPED_ARG", handle);
    } else {
        ((_mslSound*)ListNodeData(0, node))->pan_offset = value;
    }
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x80); mslSoundSetPan body on volume_scale, compiles to 0x80; field choice inferred. */
extern "C" void mslSoundSetDuckVol(u32 handle, float value) {
    _ListNode* node = ListNodeFind(&g_listPoolSound, handle);

    if (node == 0) {
        mslDebugPrintf(
            "%s failed (%s == %08x).\n", "mslSoundSetDuckVol",
            "WRAPPED_ARG", handle);
    } else {
        ((_mslSound*)ListNodeData(0, node))->volume_scale = value;
    }
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x80); mslSoundSetPan body on pitch, compiles to 0x80; field choice inferred. */
extern "C" void mslSoundSetPitch(u32 handle, float value) {
    _ListNode* node = ListNodeFind(&g_listPoolSound, handle);

    if (node == 0) {
        mslDebugPrintf(
            "%s failed (%s == %08x).\n", "mslSoundSetPitch",
            "WRAPPED_ARG", handle);
    } else {
        ((_mslSound*)ListNodeData(0, node))->pitch = value;
    }
}

extern "C" void mslSoundSetPan(u32 handle, float pan) {
    _ListNode* node = ListNodeFind(&g_listPoolSound, handle);

    if (node == 0) {
        mslDebugPrintf(
            "%s failed (%s == %08x).\n", "mslSoundSetPan",
            "WRAPPED_ARG", handle);
    } else {
        ((_mslSound*)ListNodeData(0, node))->pan = pan;
    }
}

extern "C" void mslSoundSetVol(u32 handle, float volume) {
    _ListNode* node = ListNodeFind(&g_listPoolSound, handle);

    if (node == 0) {
        mslDebugPrintf(
            "%s failed (%s == %08x).\n", "mslSoundSetVol",
            "WRAPPED_ARG", handle);
    } else {
        ((_mslSound*)ListNodeData(0, node))->volume = volume;
    }
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x78); mslSoundStop lookup with a field read, compiles to 0x78; field choice and 0.0f failure value inferred. */
extern "C" float mslSoundGetDuckPitch(u32 handle) {
    _ListNode* node = ListNodeFind(&g_listPoolSound, handle);

    if (node == 0) {
        mslDebugPrintf(
            "%s failed (%s == %08x).\n", "mslSoundGetDuckPitch",
            "WRAPPED_ARG", handle);
        return 0.0f;
    }
    return ((_mslSound*)ListNodeData(0, node))->pitch_scale;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x78); mslSoundStop lookup with a field read, compiles to 0x78; field choice and 0.0f failure value inferred. */
extern "C" float mslSoundGetDuckPan(u32 handle) {
    _ListNode* node = ListNodeFind(&g_listPoolSound, handle);

    if (node == 0) {
        mslDebugPrintf(
            "%s failed (%s == %08x).\n", "mslSoundGetDuckPan",
            "WRAPPED_ARG", handle);
        return 0.0f;
    }
    return ((_mslSound*)ListNodeData(0, node))->pan_offset;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x78); mslSoundStop lookup with a field read, compiles to 0x78; field choice and 0.0f failure value inferred. */
extern "C" float mslSoundGetDuckVol(u32 handle) {
    _ListNode* node = ListNodeFind(&g_listPoolSound, handle);

    if (node == 0) {
        mslDebugPrintf(
            "%s failed (%s == %08x).\n", "mslSoundGetDuckVol",
            "WRAPPED_ARG", handle);
        return 0.0f;
    }
    return ((_mslSound*)ListNodeData(0, node))->volume_scale;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x78); mslSoundStop lookup with a field read, compiles to 0x78; field choice and 0.0f failure value inferred. */
extern "C" float mslSoundGetPitch(u32 handle) {
    _ListNode* node = ListNodeFind(&g_listPoolSound, handle);

    if (node == 0) {
        mslDebugPrintf(
            "%s failed (%s == %08x).\n", "mslSoundGetPitch",
            "WRAPPED_ARG", handle);
        return 0.0f;
    }
    return ((_mslSound*)ListNodeData(0, node))->pitch;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x78); mslSoundStop lookup with a field read, compiles to 0x78; field choice and 0.0f failure value inferred. */
extern "C" float mslSoundGetPan(u32 handle) {
    _ListNode* node = ListNodeFind(&g_listPoolSound, handle);

    if (node == 0) {
        mslDebugPrintf(
            "%s failed (%s == %08x).\n", "mslSoundGetPan",
            "WRAPPED_ARG", handle);
        return 0.0f;
    }
    return ((_mslSound*)ListNodeData(0, node))->pan;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x78); mslSoundStop lookup with a field read, compiles to 0x78; field choice and 0.0f failure value inferred. */
extern "C" float mslSoundGetVol(u32 handle) {
    _ListNode* node = ListNodeFind(&g_listPoolSound, handle);

    if (node == 0) {
        mslDebugPrintf(
            "%s failed (%s == %08x).\n", "mslSoundGetVol",
            "WRAPPED_ARG", handle);
        return 0.0f;
    }
    return ((_mslSound*)ListNodeData(0, node))->volume;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0xB0); mslSoundIsPlaying wrapper shape around _mslSoundGetName, compiles to 0xB0. */
extern "C" const char* mslSoundGetName(u32 handle) {
    _ListNode* node = ListNodeFind(&g_listPoolSound, handle);

    if (node == 0) {
        mslDebugPrintf(
            "%s failed (%s == %08x).\n", "mslSoundGetName",
            "WRAPPED_ARG", handle);
        return 0;
    }
    return _mslSoundGetName((_mslSound*)ListNodeData(0, node));
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x170); mslSoundStop lookup around _mslSoundUnPause, compiles to 0x170. */
extern "C" void mslSoundUnPause(u32 handle) {
    _ListNode* node = ListNodeFind(&g_listPoolSound, handle);

    if (node == 0) {
        mslDebugPrintf(
            "%s failed (%s == %08x).\n", "mslSoundUnPause",
            "WRAPPED_ARG", handle);
    } else {
        _mslSoundUnPause((_mslSound*)ListNodeData(0, node));
    }
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0xF4); mslSoundStop lookup around _mslSoundPause, compiles to 0xF4. */
extern "C" void mslSoundPause(u32 handle) {
    _ListNode* node = ListNodeFind(&g_listPoolSound, handle);

    if (node == 0) {
        mslDebugPrintf(
            "%s failed (%s == %08x).\n", "mslSoundPause",
            "WRAPPED_ARG", handle);
    } else {
        _mslSoundPause((_mslSound*)ListNodeData(0, node));
    }
}

extern "C" void mslSoundStop(u32 handle) {
    _ListNode* node = ListNodeFind(&g_listPoolSound, handle);

    if (node == 0) {
        mslDebugPrintf(
            "%s failed (%s == %08x).\n", "mslSoundStop",
            "WRAPPED_ARG", handle);
    } else {
        mslSoundDeactivate(
            (_mslSound*)ListNodeData(0, node), 1);
    }
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0xB0); mslSoundStop lookup around _mslSoundIsPlaying, compiles to 0xB0. */
extern "C" int mslSoundIsPlaying(u32 handle) {
    _ListNode* node = ListNodeFind(&g_listPoolSound, handle);

    if (node == 0) {
        mslDebugPrintf(
            "%s failed (%s == %08x).\n", "mslSoundIsPlaying",
            "WRAPPED_ARG", handle);
        return 0;
    }
    return _mslSoundIsPlaying((_mslSound*)ListNodeData(0, node));
}
