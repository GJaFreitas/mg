#include "patterns.h"
#include "base_arena.h"
#include "base_str.h"
#include "base_thread_ctx.h"
#include "base_core.h"
#include <stdint.h>
#include <stdio.h>

internal void	user_error(UserError uerr)
{
	switch (uerr) {
		case UserError_PatternStartsWithBrace:
			fprintf(stderr, "Error: Pattern must start with \'(\', eg:\n(\"<pattern>\")");
		break;
		case UserError_PatternEndsWithBrace:
			fprintf(stderr, "Error: Pattern must end with \'(\', eg:\n(\"<pattern>\")");
		break;
	}
	exit(0);
}

internal void	pattern_node_push(PatternNode *pattern_node, PatternList *pattern_list)
{
	SLLQueuePush(pattern_list->first, pattern_list->last, pattern_node);
	pattern_list->node_count++;
}

PatternList	*build_pattern_list(Arena *arena, int argc, char **argv)
{
	/*
	 * Patterns should be in quotes, their options first and then the
	 * patten in between parenthesis eg:
	 * ./mg "i(pattern)" "i(other) and (pattern again)"
	*/

	Temp		scratch = scratch_begin(&arena, 1);
	String8List	*args = str8_list_from_argv(scratch.arena, argc, argv);

	for (String8Node *node = args->first; node != NULL; node = node->next) {
		if (node->string.str[0] != '-') {
			node->next = node->next->next;
		}
	}

	PatternList	*pattern_list = push_array(arena, PatternList, 1);

	for (String8Node *node = args->first; node != NULL; node = node->next) {
		String8Array	*cur_pattern = str8_split(scratch.arena, node->string, str8_lit_const(" \n\t\r\v"));
		PatternNode	*pattern_node = push_array_no_zero(arena, PatternNode, 1);
		*pattern_node = (PatternNode){
			.next = NULL,
			.patterns = push_array_no_zero(arena, Pattern, cur_pattern->count),
			.pattern_count = cur_pattern->count,
		};
		u32	real_pattern_count = 0;
		for (u64 cur_pat_idx = 0; cur_pat_idx < cur_pattern->count; cur_pat_idx++) {
			String8		pattern_string = cur_pattern->arr[cur_pat_idx];

			if (str8_match(pattern_string, str8_lit_const("and"), StringMatchFlags_CaseInsensitive))
				continue;
			if (str8_match(pattern_string, str8_lit_const("&&"), StringMatchFlags_CaseInsensitive))
				continue;

			if (str8_find_chr(pattern_string, 0, '(', 0))
				user_error(UserError_PatternStartsWithBrace);
			u64	closing_brace_idx = str8_find_chr(pattern_string, 0, ')', 0);
			if (closing_brace_idx == pattern_string.size || pattern_string.str[closing_brace_idx] != ')')
				user_error(UserError_PatternEndsWithBrace);

			u64	open_brace_idx = str8_find_chr(pattern_string, 0, '(', 0);
			String8	options_string = str8_range(pattern_string.str, pattern_string.str + open_brace_idx);
			if (open_brace_idx != 0) {
				for (u64 i = 0; i < options_string.size; i += 1) {
					if (options_string.str[i] == 'i')
						pattern_node->patterns[real_pattern_count].match_flags |= StringMatchFlags_CaseInsensitive;
				}
			}

			String8	pattern = str8_range(pattern_string.str + open_brace_idx,\
				pattern_string.str + closing_brace_idx);
			pattern_node->patterns[real_pattern_count].pattern = str8_copy(arena, pattern);

			real_pattern_count++;
		}
		pattern_node->pattern_count = real_pattern_count;
		pattern_node_push(pattern_node, pattern_list);
	}

	scratch_end(scratch);
	return pattern_list;
}
