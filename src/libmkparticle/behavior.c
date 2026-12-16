#include "libmkparticle/behavior.h"
#include "libmkparticle/fields.h"
#include "libmkparticle/particle.h"
#include "libmkparticle/table.h"
#include "libmkparticle/vm.h"
#include "libmkparticle/update.h"
#include "runtime/cstring.h"

int pfx_num_behaviors(PfxVm* pfx)
{
    return pfx->behavior_count;
}

PfxBehavior* pfx_behavior(PfxVm* pfx, int index)
{
    if (index < 0 || index >= pfx->behavior_count) {
        return 0;
    }
    return pfx->behavior_list[index];
}

void bind_behavior_to_effect(PfxBehavior* behavior, PfxVm* pfx)
{
    int index;

    behavior->effect = pfx;
    if (pfx->is_parametric != 0) {
        behavior->auxiliary_stream_100 = pfx->parametric;
        behavior->auxiliary_stream_100_stride = sizeof(PfxParametricParticle);
        behavior->auxiliary_stream_300 = pfx->parametric;
        behavior->auxiliary_stream_300_stride = sizeof(PfxParametricParticle);
    } else {
        behavior->auxiliary_stream_100 = 0;
        behavior->auxiliary_stream_100_stride = 0;
        behavior->auxiliary_stream_300 = 0;
        behavior->auxiliary_stream_300_stride = 0;
    }

    for (index = 0; index < behavior->update.count; index++) {
        PfxUpdateInstruction* instruction;

        instruction = &behavior->update.instructions[index];
        instruction->field.offset =
            get_field_offset(pfx, instruction->field.description);
        switch (instruction->opcode) {
        case 10: {
            int table_index = instruction->arguments.field.description;

            if (table_index < 0 || table_index >= 2) {
                return;
            }
            instruction->arguments.table.table = pfx->tables[table_index];
            if (instruction->arguments.table.table == 0) {
                return;
            }
            break;
        }
        case 2:
        case 11:
            instruction->arguments.field.offset =
                get_field_offset(pfx, instruction->arguments.field.description);
            break;
        case 12:
            instruction->arguments.field.offset =
                get_field_offset(pfx, instruction->arguments.field.description);
            break;
        case 13:
            instruction->arguments.field.offset =
                get_field_offset(pfx, instruction->arguments.field.description);
            break;
        case 14:
            instruction->arguments.field.offset =
                get_field_offset(pfx, instruction->arguments.field.description);
            break;
        }
    }

    if ((pfx->particles.flags & 2) != 0) {
        behavior->has_age_field = 1;
        behavior->age_field_offset =
            get_field_offset(pfx, 0x301);
        behavior->age_field = 0x301;
    }

    for (index = 0; index < behavior->kill.count; index++) {
        PfxKillInstruction* instruction;

        instruction = &behavior->kill.instructions[index];
        instruction->field.offset =
            get_field_offset(pfx, instruction->field.description);
    }

    for (index = 0; index < behavior->init.count; index++) {
        PfxInitInstruction* instruction;

        instruction = &behavior->init.instructions[index];
        instruction->field.offset =
            get_field_offset(pfx, instruction->field.description);
    }
    behavior->effect = pfx;
}

void behavior_adjust_streams(PfxBehavior* source, PfxBehavior* destination)
{
    unsigned char* stream;
    unsigned char* previous_stream;
    int stride;

    stride = source->current_streams[0].stride;
    previous_stream = destination->current_streams[0].data;
    stream = source->current_streams[0].data + stride * source->particle_count;
    if (destination->active_particle_count != 0) {
        memmove(stream, previous_stream,
                stride * destination->active_particle_count);
    }
    destination->current_streams[0].data = stream;

    stride = source->current_streams[1].stride;
    previous_stream = destination->current_streams[1].data;
    stream = source->current_streams[1].data + stride * source->particle_count;
    if (destination->active_particle_count != 0) {
        memmove(stream, previous_stream,
                stride * destination->active_particle_count);
    }
    destination->current_streams[1].data = stream;
}

PfxKillInstruction* add_kill_insn(PfxBehavior* behavior, int opcode,
                                  unsigned int field)
{
    PfxKillInstruction* instruction;

    instruction = &behavior->kill.instructions[behavior->kill.count];
    instruction->opcode = opcode;
    set_vm_field(&instruction->field, field);
    instruction->component_offset = 0;
    instruction->target = 0;
    instruction->use_reference_field = 0;
    behavior->kill.count++;
    return instruction;
}

void pfx_behaviors_frame_begin(PfxVm* pfx)
{
    int index;
    int stream_100_stride;
    int stream_300_stride;
    int particle_offset;

    if (pfx != 0 && pfx->behavior_list != 0) {
        if (pfx->behavior_list[0]->previous_streams[0].stride == 0) {
            stream_100_stride = pfx_get_struct_size(pfx, 0x100);
            stream_300_stride = pfx_get_struct_size(pfx, 0x300);
            for (index = 0; index < pfx->behavior_count; index++) {
                pfx->behavior_list[index]->previous_streams[0].stride = stream_100_stride;
                pfx->behavior_list[index]->current_streams[0].stride =
                    stream_100_stride;
                pfx->behavior_list[index]->previous_streams[1].stride = stream_300_stride;
                pfx->behavior_list[index]->current_streams[1].stride =
                    stream_300_stride;
            }
        }

        for (index = 0; index < pfx->behavior_count; index++) {
            pfx->behavior_list[index]->previous_streams[0].data =
                pfx->behavior_list[index]->current_streams[0].data;
            pfx->behavior_list[index]->previous_streams[1].data =
                pfx->behavior_list[index]->current_streams[1].data;
        }

        pfx->behavior_list[0]->current_streams[1].data =
            pfx->runtime_buffer_b->streams[1].data;
        pfx->behavior_list[0]->current_streams[0].data =
            pfx->runtime_buffer_b->streams[0].data;
        particle_offset = pfx->behavior_list[0]->particle_count;
        for (index = 1; index < pfx->behavior_count; index++) {
            pfx->behavior_list[index]->current_streams[1].data =
                pfx->behavior_list[0]->current_streams[1].data +
                particle_offset *
                    pfx->behavior_list[0]->current_streams[1].stride;
            pfx->behavior_list[index]->current_streams[0].data =
                pfx->behavior_list[0]->current_streams[0].data +
                particle_offset *
                    pfx->behavior_list[0]->current_streams[0].stride;
            particle_offset += pfx->behavior_list[index]->particle_count;
        }
    }
}

void pfx_behaviors_frame_end(PfxVm* pfx)
{
    if (pfx == 0) {
        return;
    }
    if (pfx->behavior_list == 0) {
        return;
    }
}

void behavior_fixup_targets(PfxBehavior* behavior,
                            PfxBehavior* const* old_targets,
                            PfxBehavior* const* new_targets, int target_count)
{
    int instruction_index;

    for (instruction_index = 0;
         instruction_index < behavior->kill.count;
         instruction_index++) {
        int target_index;

        for (target_index = 0; target_index < target_count; target_index++) {
            if (behavior->kill.instructions[instruction_index].target ==
                old_targets[target_index]) {
                behavior->kill.instructions[instruction_index].target =
                    new_targets[target_index];
                break;
            }
        }
    }
}

void pfx_behaviors_fixup_targets(PfxBehavior** behaviors,
                                 PfxBehavior** old_targets, int count)
{
    int index;

    for (index = 0; index < count; index++) {
        behavior_fixup_targets(behaviors[index], old_targets, behaviors, count);
    }
}

PfxInitInstruction* add_init_insn(PfxBehavior* behavior, int opcode,
                                  unsigned int field)
{
    PfxInitInstruction* instruction;

    instruction = &behavior->init.instructions[behavior->init.count++];
    instruction->opcode = opcode;
    set_vm_field(&instruction->field, field);
    return instruction;
}

void pfx_behavior_scan_fields(PfxBehavior* behavior,
                              PfxFieldSet* particle_fields,
                              PfxFieldSet* render_fields)
{
    int index;

    if (behavior == 0 || particle_fields == 0 || render_fields == 0) {
        return;
    }

    for (index = 0; index < behavior->update.count; index++) {
        int storage;

        add_field(render_fields, behavior->update.instructions[index].field.description);
        switch (behavior->update.instructions[index].opcode) {
        case 2:
        case 9:
        case 11:
        case 15:
            storage =
                behavior->update.instructions[index].arguments.field.description & 0xF00;
            if (storage == 0x300 || storage == 0x100) {
                add_field(particle_fields,
                          behavior->update.instructions[index].arguments.field.description);
            }
            break;
        case 10:
            storage = behavior->update.instructions[index].field.description & 0xF00;
            if (storage == 0x300 || storage == 0x100) {
                add_field(particle_fields, behavior->update.instructions[index].field.description);
            }
            storage = behavior->update.instructions[index].arguments.field.stream &
                      0xF00;
            if (storage == 0x300 || storage == 0x100) {
                add_field(particle_fields,
                          behavior->update.instructions[index].arguments.field.stream);
            }
            break;
        case 1:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            add_field(particle_fields, behavior->update.instructions[index].field.description);
            break;
        case 12:
            add_field(particle_fields,
                      behavior->update.instructions[index].arguments.field.description);
            break;
        case 13:
            add_field(particle_fields,
                      behavior->update.instructions[index].arguments.field.description);
            break;
        case 14:
            add_field(particle_fields,
                      behavior->update.instructions[index].arguments.field.description);
            break;
        case 17:
            storage = behavior->update.instructions[index].field.description & 0xF00;
            if (storage == 0x300 || storage == 0x100) {
                add_field(particle_fields, behavior->update.instructions[index].field.description);
            }
            break;
        case 16:
            add_field(particle_fields, behavior->update.instructions[index].field.description);
            break;
        }
    }

    for (index = 0; index < behavior->kill.count; index++) {
        unsigned int description;
        int storage;

        description = behavior->kill.instructions[index].field.description;
        storage = description & 0xF00;
        if (storage == 0x300 || storage == 0x100) {
            add_field(particle_fields, description);
        }
    }
}

void pfxvm_update_make_last_insn_first(PfxBehavior* behavior)
{
    PfxUpdateInstruction instruction;

    if (behavior == 0) {
        return;
    }
    if (behavior->update.count < 1) {
        return;
    }

    memcpy(&instruction,
           &behavior->update.instructions[behavior->update.count - 1],
           sizeof(instruction));
    memmove(&behavior->update.instructions[1],
            &behavior->update.instructions[0],
            (behavior->update.count - 1) * sizeof(instruction));
    memcpy(&behavior->update.instructions[0], &instruction,
           sizeof(instruction));
}
