#include "base_core.h"
#include "base_thread_ctx.h"
#include "mg.h"
#include <unistd.h>

void	process_file(String8 path, PatternList *pattern_list, ProgramOptions options, ThreadStorage *ts, Mutex write_mutex)
{
	// Batch writes before this
	DeferLoop(mutex_take(write_mutex), mutex_drop(write_mutex)) {
		write(STDOUT_FILENO, path.str, path.size);
		write(STDOUT_FILENO, "\n", 1);
	}
}
