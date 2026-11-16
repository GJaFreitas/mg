#include "base_core.h"
#include "base_file.h"
#include "base_math.h"
#include "base_str.h"
#include "base_thread_ctx.h"
#include "src/mg/patterns.h"
#include <stdio.h>
#include <stdlib.h>

void	print_usage(void)
{
	const char	usage_string[] = "Usage: mg <search_path> <options> <patterns>\n";
	fprintf(stdout, usage_string);
	exit(0);
}

typedef u32	ProgramOptionsFlags;
enum ProgramOptionsFlags
{
	ProgramOptionsFlags_AntiPattern = (1 << 0),	// -v
};

typedef struct
{
	ProgramOptionsFlags	flags;
}	ProgramOptions;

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
	PatternList	*pattern_list = build_pattern_list(scratch.arena, argc - 1, argv + 1);
	// Get dir

	scratch_end(scratch);
}
