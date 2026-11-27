#include "mg.h"
#include "base_arena.h"
#include "base_core.h"
#include "base_file.h"
#include "base_str.h"
#include "base_thread_ctx.h"
#include <unistd.h>

String8	write_file_output(Arena *arena, String8 filename, String8List *list)
{
	u64	total_size = 2 + filename.size + list->combined_size; // <filename>:\n
	String8	final_string;
	final_string.str = push_array_no_zero(arena, u8, total_size);
	final_string.size = total_size;
	u64 written = str8fsn(final_string.str, total_size, "%S:\n", filename);
	for (String8Node *n = list->first; n != 0; n = n->next) {
		MemoryCopy(final_string.str + written, n->string.str, n->string.size);
		written += n->string.size;
	}
	return final_string;
}

void	consume_loop(ProgramParams params, LaneCtx lctx, ThreadStorage *ts, Mutex write_mutex)
{
	WorkQueue	*queue = params.work_queue;

	for (;;) {
		FileTask	*file_task = 0;

		DeferLoop(mutex_take(queue->mtx), mutex_drop(queue->mtx)) {
			while (queue->first == 0 && !queue->done_producing) {
				cond_var_wait(queue->cv, queue->mtx, UINT64_MAX);
			}
			if (queue->first != 0) {
				file_task = queue->first;
				SLLQueuePop(queue->first, queue->last);
			}
		}

		if (queue->done_producing && file_task == 0) {
			break ;
		} else {
			Temp	scratch = scratch_begin(0, 0);
			String8List *list = process_file(scratch.arena, file_task->path, params.pattern_list, params.options, ts);
			if (list->node_count == 0) {
				scratch_end(scratch);
				continue;
			}
			String8 final_string = write_file_output(scratch.arena, file_task->path, list);
			DeferLoop(mutex_take(write_mutex), mutex_drop(write_mutex)) {
				write(STDOUT_FILENO, final_string.str, final_string.size);
				write(STDOUT_FILENO, "\n", 1);
			}
			scratch_end(scratch);
		}

	}
}

typedef struct
{
	FileTask	*first;
	FileTask	*last;
}	TraversalQueue;

internal FileTask	*create_file_task(Arena *arena, String8 cur_path, String8 path)
{
	Temp	scratch = scratch_begin(&arena, 1);
	FileTask	*ft = push_array_no_zero(arena, FileTask, 1);
	String8		full_path = cur_path;
	if (path.size) {
		full_path = str8_cat(scratch.arena, cur_path, str8_lit_const("/"));
		full_path = str8_cat(scratch.arena, full_path, path);
	}
	ft->next = 0;
	ft->path = str8_copy(arena, full_path);
	scratch_end(scratch);
	return ft;
}

void	produce_loop(Arena *arena, ProgramParams params, LaneCtx lctx)
{
	Temp		scratch = scratch_begin(0, 0);
	WorkQueue	*work_queue = params.work_queue;
	TraversalQueue	*tq = push_array(scratch.arena, TraversalQueue, 1);

	String8		cur_path = full_path_from_path(scratch.arena, params.path);
	SLLQueuePush(tq->first, tq->last, create_file_task(scratch.arena, cur_path, (String8){0}));

	const u32	task_count_per_batch = lctx.lane_count * 2;
	bool		finished = false;
	FileIter	*file_iter = 0;
	for (;;) {
		FileTask	*batch_first = 0;
		FileTask	*batch_last = 0;

		u64	batch_count = 0;
		for (;;) {
			if (file_iter == 0) {
				FileTask	*ft = tq->first;
				if (ft == 0) {
					finished = 1;
					break;
				}
				cur_path = ft->path;
				SLLQueuePop(tq->first, tq->last);
				file_iter = file_iter_begin(scratch.arena, ft->path, 0);
			}
			FileInfo file_info = {0};
			bool has_next = file_iter_next(scratch.arena, file_iter, &file_info);
			if (has_next) {
				// If its a folder add it to the traversal queue
				if (file_info.props.flags & FilePropertyFlag_IsFolder) {
					SLLQueuePush(tq->first, tq->last, create_file_task(scratch.arena, cur_path, file_info.name));
				} else { // Else add it to the consumer queue
					// TODO: Maybe add some matching to filenames here
					FileTask	*file_task = create_file_task(arena, cur_path, file_info.name);
					if (batch_first == 0) {
						batch_first = file_task;
						batch_last = batch_first;
					} else {
						batch_last->next = file_task;
						batch_last = batch_last->next;
					}
					batch_count++;
					if (batch_count == task_count_per_batch) break;
				}
			} else {
				file_iter_end(file_iter);
				file_iter = 0;
				continue;
			}
		}

		DeferLoop(mutex_take(work_queue->mtx), mutex_drop(work_queue->mtx)) {
			if (batch_first) {
				SLLQueuePush(work_queue->first, work_queue->last, batch_first);
				work_queue->last = batch_last;
				cond_var_broadcast(work_queue->cv);
			}

			// If no more files then set done_producing
			if (finished) {
				work_queue->done_producing = true;
				cond_var_broadcast(work_queue->cv);
			}
		}

		if (finished) break;
	}
	scratch_end(scratch);
}

void	thread_entry(void *p)
{
	Temp	scratch = scratch_begin(0, 0);
	ThreadParams	*params = (ThreadParams *)p;
	LaneCtx	lctx = params->lctx;
	tctx_set_thread_name(str8f(scratch.arena, "thread_%u", lctx.lane_idx));
	lane_ctx(lctx);
	Arena	*arena = arena_alloc();
	ThreadStorage	ts;

	if (lctx.lane_idx == 0) {
		produce_loop(arena, params->program_params, lctx);
		// BUG: This is debug, change this
		// consume_loop(params->program_params, lctx, &ts, params->write_mutex);
	} else {
		consume_loop(params->program_params, lctx, &ts, params->write_mutex);
	}

	lane_sync();
}
