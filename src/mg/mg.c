#include "mg.h"
#include "base_core.h"
#include <unistd.h>

void	consume_loop(ProgramParams params, LaneCtx lctx)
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
		}

	}
}

typedef struct
{
	FileTask	*first;
	FileTask	*last;
}	TraversalQueue;

internal FileTask	*create_file_task(Arena *arena, String8 path)
{
	Temp	scratch = scratch_begin(&arena, 1);
	FileTask	*ft = push_array_no_zero(arena, FileTask, 1);
	ft->next = 0;
	ft->path = str8_copy(arena, full_path_from_path(scratch.arena, path));
	scratch_end(scratch);
	return ft;
}

void	produce_loop(Arena *arena, ProgramParams params, LaneCtx lctx)
{
	Temp		scratch = scratch_begin(0, 0);
	WorkQueue	*queue = params.work_queue;
	TraversalQueue	*tq = push_array(scratch.arena, TraversalQueue, 1);
	SLLQueuePush(tq->first, tq->last, create_file_task(scratch.arena, params.path));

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
				SLLQueuePop(tq->first, tq->last);
				file_iter = file_iter_begin(scratch.arena, ft->path, 0);
			}
			FileInfo file_info = {0};
			bool has_next = file_iter_next(scratch.arena, file_iter, &file_info);
			if (has_next) {
				// If its a folder add it to the traversal queue
				if (file_info.props.flags & FilePropertyFlag_IsFolder) {
					SLLQueuePush(tq->first, tq->last, create_file_task(scratch.arena, file_info.name));
				} else { // Else add it to the consumer queue
					// TODO: Maybe add some matching to filenames here
					SLLQueuePush(batch_first, batch_last, create_file_task(arena, file_info.name));
					print("File: %S\n", file_info.name);
					batch_count++;
					if (batch_count == task_count_per_batch) break;
				}
			} else {
				file_iter_end(file_iter);
				file_iter = 0;
				continue;
			}
		}

		DeferLoop(mutex_take(queue->mtx), mutex_drop(queue->mtx)) {
			if (batch_first) {
				SLLQueuePush(queue->first, queue->last, batch_first);
				queue->last = batch_last;
				cond_var_broadcast(queue->cv);
			}

			// If no more files then set done_producing
			if (finished) {
				queue->done_producing = true;
				cond_var_broadcast(queue->cv);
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
	Log	*log = log_start();
	log_select(log);
	log_scope_begin();

	if (lctx.lane_idx == 0) {
		produce_loop(arena, params->program_params, lctx);
		consume_loop(params->program_params, lctx);
	} else {
		consume_loop(params->program_params, lctx);
	}

	lane_sync();
	LogScopeResult scope_result = log_scope_end(arena);
}
