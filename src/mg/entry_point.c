#include "base_arena.h"
#include "base_file.h"
#include "base_program_ctx.h"
#include "base_str.h"
#include "base_thread_ctx.h"
#include "mg.h"

void	print_usage(void)
{
	const char	usage_string[] = "Usage: mg <search_path> <options> <patterns>\n";
	fprintf(stdout, usage_string);
	exit(0);
}

void	get_program_options(ProgramOptions *options, int argc, char **argv)
{
	for (i32 i = 0; i < argc; i++) {
		if (argv[i][0] != '-') continue;

		if (str8_match(str8_lit_const("-v"), str8_cstring(argv[i]), 0)) {
			options->flags |= ProgramOptionsFlags_AntiPattern;
		} else {
			fprintf(stderr, "Unrecognized option: \'%s\'\n", argv[i]);
		}
	}
}

void	entry_point(int argc, char **argv)
{
	if (argc < 3) print_usage();
	ProgramOptions	options;

	Temp scratch = scratch_begin(0, 0);

	get_program_options(&options, argc, argv);
	PatternList	*pattern_list = build_pattern_list(scratch.arena, argc - 2, argv + 2);

	// NOTE: Not a confusing name, it makes a lot of sense
	String8	full_path_of_given_path = str8f(scratch.arena, "%.*s/%s", getProgramInfo().cwd_size, getProgramInfo().cwd, argv[1]);
	// If the path isnt a folder
	if (!(file_properties_from_file_path(full_path_of_given_path).flags & FilePropertyFlag_IsFolder)) {
		// Do it single threaded
		return ;
	}

	Arena	*work_queue_arena = arena_alloc();
	WorkQueue	*wq = push_array(work_queue_arena, WorkQueue, 1);
	wq->arena = work_queue_arena;
	wq->cv = cond_var_alloc();
	wq->mtx = mutex_alloc();
	Mutex	write_mutex = mutex_alloc();

	// Start threads, single core part is done
	// TODO: Implement command line arg for thread count
	u32	core_count = getSystemInfo().core_count;
	// BUG: This is debug, change this
	u32	thread_count = 2;
	Thread		*threads = push_array(scratch.arena, Thread, thread_count);
	ThreadParams	*params = push_array(scratch.arena, ThreadParams, thread_count);
	Barrier	barriers = barrier_alloc(thread_count);
	u64	broadcast_value = 0;
	for (u32 i = 0; i < thread_count; i++) {
		params[i].lctx.broadcast_memory = &broadcast_value;
		params[i].lctx.lane_count = thread_count;
		params[i].lctx.lane_idx = i;
		params[i].lctx.barrier = barriers;
		params[i].program_params.options = options;
		params[i].program_params.path = str8_copy(scratch.arena, str8_cstring(argv[1]));
		params[i].program_params.pattern_list = pattern_list;
		params[i].program_params.work_queue = wq;
		params[i].write_mutex = write_mutex;
		threads[i] = thread_launch(thread_entry, &params[i]);
	}
	for (u32 i = 0; i < thread_count; i++) {
		thread_join(threads[i]);
	}

	scratch_end(scratch);
}
