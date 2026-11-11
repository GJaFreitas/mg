#include "patterns.h"
#include "base_str.h"
#include "base_thread_ctx.h"
#include "base_core.h"
#include <stdio.h>

internal void	user_error(UserError uerr)
{
	switch (uerr) {
		case UserError_PatternStartsWithBrace:
			fprintf(stderr, "Error: Pattern must start with \'(\', eg:\n(\"pattern\")");
		break;
		case UserError_PatternEndsWithBrace:
			fprintf(stderr, "Error: Pattern must end with \'(\', eg:\n(\"pattern\")");
		break;
	}
	exit(0);
}

PatternList	build_pattern_list(Arena *arena, int argc, char **argv)
{
	/*
	 * Patterns should be enclosed in parenthesis with their options
	 * and then the pattern eg:
	 * (i "pattern") is a match for the word pattern and case insensitive
	 * ("main(*, char \*\*argv)") is a match for main(<wildcard>, char **argv)
	 *
	 * To have multiple patterns use 'or':
	 * (i "funny") or ("hilarious") matches case insensitive funny and case
	 * sensite hilarious
	 *
	 * Using 'and' makes it so only lines with all patterns match:
	 * (i "main") and ("argc") and ("{")
	*/
	Temp	scratch = scratch_begin(0, 0);
	String8List	*args = str8_list_from_argv(scratch.arena, argc, argv);

	scratch_end(scratch);
}
