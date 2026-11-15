#include "base_core.h"
#include "base_file.h"
#include "base_math.h"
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

void	entry_point(int argc, char **argv)
{
	if (argc < 2) print_usage();

	Temp scratch = scratch_begin(0, 0);

	PatternList	*pattern_list = build_pattern_list(scratch.arena, argc - 1, argv + 1);

	for (PatternNode *list_node = pattern_list->first; list_node != 0; list_node = list_node->next) {
		for (u32 i = 0; i < list_node->pattern_count; i++) {
			fprintf(stdout, "%.*s\n", list_node->patterns[i].pattern.size, list_node->patterns[i].pattern.str);
		}
	}

	scratch_end(scratch);
}
