#ifndef MG_H
#define MG_H

#include "base_thread.h"
#include "base_thread_ctx.h"
#include "base_log.h"
#include "base_file.h"
#include "patterns.h"

typedef u32	ProgramOptionsFlags;
enum ProgramOptionsFlags
{
	ProgramOptionsFlags_AntiPattern = (1 << 0),	// -v
};

typedef struct
{
	ProgramOptionsFlags	flags;
	// TODO: Implement this
	u32			thread_count;
}	ProgramOptions;

typedef struct FileTask	FileTask;
struct FileTask
{
	FileTask	*next;
	String8		path;
};

typedef struct
{
	Arena		*arena;
	FileTask	*first;
	FileTask	*last;
	bool		done_producing;
	Mutex		mtx;
	CondVar		cv;
}	WorkQueue;

typedef struct
{
	ProgramOptions	options;
	String8		path;
	u64		file_count;
	PatternList	*pattern_list;
	WorkQueue	*work_queue;
}	ProgramParams;

typedef struct
{
	ProgramParams	program_params;
	LaneCtx		lctx;
}	ThreadParams;

void	thread_entry(void *p);

#endif // !MG_H
