// Load_Video_Library_Riff, video.c -- open
//
// All 518 instructions of the original are here, in the same order and with the same registers. The build has 4 nops more, before the jump back that
// belongs to `Video_out_of_memory_Reason = 2` (0x40C). They are not in the compiler's output: the assembler adds them, as it does for a
// very short loop of the R5900. The loop is not short (20 instructions); the assembler counts wrongly, depending on where its buffer for the text
// ends. With a listing switched on (-aln), with an alignment before the jump's target, or with 961 to 963 instructions more before it, there are none.
// So the source is probably right, and the original's text was cut up differently.

#include "common.h"

/*
================
Load_Video_Library_Riff

Loads a riff of the library: type 0 a movie, 1 an effect. With index -1000 there is no message if the memory is full.
Returns the riff's number, or -1
================
*/
int Load_Video_Library_Riff(char *fullpath, char *name, int index)
{
    VID_SAVE_DATA vid_riff_save;
    char *buffer;
    int riff_nr;
    VID_LOAD_SORT vid_loader;
    EFFECT_SAVE_DATA vidfx_save;

    riff_nr = -1;

    buffer = WadReadAlloc(0, fullpath);
    if (buffer == NULL) {
        scePrintf("OUT OF MEMORY %s %d\n", "video.c", 1524);
        Video_out_of_memory_Reason = 1;
        out_of_mem_riff = riff_nr;
        if (index != -1000) {
            Create_Message2(0, 21, 1, 1, 0, out_of_video_memory, NULL);
        } else {
            cleanup_riff_data();
        }
        return -1;
    }

    memcpy(&vid_loader, buffer, sizeof(vid_loader));

    riff_nr = New_video_Riff(vid_loader.type);
    if (riff_nr == -1) {
        Video_out_of_memory_Reason = 1;
        out_of_mem_riff = riff_nr;
        scePrintf("FAILED TO ALLOCATE RIFF - VIDEO %s %d \n", "video.c", 1548);
        if (index != -1000) {
            Create_Message2(0, 21, 1, 1, 0, out_of_video_memory, NULL);
        } else {
            cleanup_riff_data();
        }
        return riff_nr;
    }

    if (vid_loader.type == 0) {
        memcpy(&vid_riff_save, buffer, sizeof(vid_riff_save));
        vid_riff_ptr[riff_nr]->video_index = New_Video_data(riff_nr);

        vid_riff_ptr[riff_nr]->track_id = riff_nr;
        vid_riff_ptr[riff_nr]->type = vid_riff_save.type;
        vid_riff_ptr[riff_nr]->colour_index = VR_colours++;
        VR_colours &= 7;
        vid_riff_ptr[riff_nr]->length = vid_riff_save.length;
        strcpy(vid_riff_ptr[riff_nr]->riff_name, vid_riff_save.riff_name);
        strcpy(vid_riff_ptr[riff_nr]->filename, vid_riff_save.filename);

        vid_riff_ptr[riff_nr]->alpha_mapped = vid_riff_save.alpha_mapped;
        vid_riff_ptr[riff_nr]->start_frame = vid_riff_save.start_frame;
        vid_riff_ptr[riff_nr]->finish_frame = vid_riff_save.finish_frame;
        vid_riff_ptr[riff_nr]->frame_kick = vid_riff_save.frame_kick;
        vid_riff_ptr[riff_nr]->play_style = vid_riff_save.play_style;
        vid_riff_ptr[riff_nr]->curr_play_method = vid_riff_save.curr_play_method;
        vid_riff_ptr[riff_nr]->nr_frames = vid_riff_save.nr_frames;
        vid_riff_ptr[riff_nr]->cur_frame = vid_riff_save.cur_frame;
        vid_riff_ptr[riff_nr]->play_kick = vid_riff_save.play_kick;
        vid_riff_ptr[riff_nr]->play_mode = vid_riff_save.play_mode;

        if (vid_riff_ptr[riff_nr]->video_index == -1) {
            Video_out_of_memory_Reason = 1;
            out_of_mem_riff = riff_nr;
            if (index != -1000) {
                Create_Message2(0, 21, 1, 1, 0, out_of_video_memory, NULL);
            } else {
                cleanup_riff_data();
            }
            free(buffer);
            return -1;
        }

        if (Load_Video_to_mem(vid_riff_ptr[riff_nr], &movies[vid_riff_ptr[riff_nr]->video_index]->video, 0,
                vid_riff_ptr[riff_nr]->filename) == -1) {
            Video_out_of_memory_Reason = 2;
            out_of_mem_riff = riff_nr;
            if (index != -1000) {
                Create_Message2(0, 21, 1, 1, 0, out_of_video_memory, NULL);
            } else {
                cleanup_riff_data();
            }
            free(buffer);
            return -1;
        }
        if (Load_Video_to_mem(vid_riff_ptr[riff_nr], &movies[vid_riff_ptr[riff_nr]->video_index]->Alpha_video, 1,
                vid_riff_ptr[riff_nr]->filename) == -1) {
            out_of_mem_riff = riff_nr;
            Video_out_of_memory_Reason = 3;
            if (index != -1000) {
                Create_Message2(0, 21, 1, 1, 0, out_of_video_memory, NULL);
            } else {
                cleanup_riff_data();
            }
            free(buffer);
            return -1;
        }

        vid_riff_ptr[riff_nr]->alpha_mapped = vid_riff_save.alpha_mapped;
        if (vid_riff_ptr[riff_nr]->nr_frames == 1) {
            vid_riff_ptr[riff_nr]->start_frame = 0;
            vid_riff_ptr[riff_nr]->finish_frame = 0;
        } else {
            vid_riff_ptr[riff_nr]->start_frame = vid_riff_save.start_frame;
            vid_riff_ptr[riff_nr]->finish_frame = vid_riff_save.finish_frame;
        }

        vid_riff_ptr[riff_nr]->frame_kick = vid_riff_save.frame_kick;
        vid_riff_ptr[riff_nr]->play_style = vid_riff_save.play_style;
        vid_riff_ptr[riff_nr]->curr_play_method = vid_riff_save.curr_play_method;
        vid_riff_ptr[riff_nr]->nr_frames = vid_riff_save.nr_frames;
        vid_riff_ptr[riff_nr]->play_kick = vid_riff_save.play_kick;
        vid_riff_ptr[riff_nr]->play_mode = vid_riff_save.play_mode;

        if (name) {
            strcpy(vid_riff_ptr[riff_nr]->name, name);
            add_item_to_palette(video_palette, vid_riff_ptr[riff_nr]->riff_name,
                    (void *) vid_riff_ptr[riff_nr]->video_index);
            VS_trim_video(riff_nr, 1);
        }
    } else if (vid_loader.type == 1) {
        memcpy(&vidfx_save, buffer, sizeof(vidfx_save));

        vid_riff_ptr[riff_nr]->track_id = riff_nr;
        vid_riff_ptr[riff_nr]->type = vidfx_save.type;
        vid_riff_ptr[riff_nr]->colour_index = vidfx_save.colour_index;
        vid_riff_ptr[riff_nr]->length = vidfx_save.length;

        strcpy(vid_riff_ptr[riff_nr]->riff_name, vidfx_save.riff_name);
        strcpy(vid_riff_ptr[riff_nr]->filename, vidfx_save.filename);
        *effects_ptr[vid_riff_ptr[riff_nr]->effects_nr] = vidfx_save.effects;
        strcpy(vid_riff_ptr[riff_nr]->name, name);
        add_item_to_palette(Video_riff_palette, vid_riff_ptr[riff_nr]->riff_name, (void *) riff_nr);
    }

    if (name) {
        video_paste_riff = riff_nr;
        add_item_to_palette(Video_riff_palette, vid_riff_ptr[riff_nr]->riff_name, (void *) riff_nr);
    }
    free(buffer);
    return riff_nr;
}
