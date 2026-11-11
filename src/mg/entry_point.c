#include "base_core.h"
#include "base_file.h"
#include "base_math.h"
#include <stdio.h>

void	print_usage(void)
{
	const char	usage_string[] = "Usage: mg <search_path> <options> <patterns>\n";
	fprintf(stdout, usage_string);
	exit(0);
}

void	entry_point(int argc, char **argv)
{
	if (argc < 2) print_usage();
}
