#include "patterns.h"
#include "base_arena.h"
#include "base_str.h"
#include "base_thread_ctx.h"
#include "base_core.h"
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>

typedef u32	UserError;
enum
{
	UserError_PatternStartsWithBrace,
	UserError_PatternEndsWithBrace,
	UserError_PatternHasDoubleBrace,
	UserError_Count,
};

internal void	user_error(UserError uerr)
{
	switch (uerr) {
		case UserError_PatternStartsWithBrace:
			fprintf(stderr, "Error: Pattern must start with \'(\', eg:(\"<pattern>\")\n");
		break;
		case UserError_PatternEndsWithBrace:
			fprintf(stderr, "Error: Pattern must end with \')\', eg:(\"<pattern>\")\n");
		break;
	}
	exit(0);
}

internal void	pattern_node_push(PatternNode *pattern_node, PatternList *pattern_list)
{
	SLLQueuePush(pattern_list->first, pattern_list->last, pattern_node);
	pattern_list->node_count++;
}

internal String8Node	*flatten_from_to(Arena *arena, String8Node *start_node, String8Node *end_node, u64 size)
{
	String8Node *node = push_array(arena, String8Node, 1);
	node->string.str = push_array_no_zero(arena, u8, size);
	node->string.size = size;
	u64	i = 0;
	for (String8Node *cur = start_node; cur != end_node->next; cur = cur->next) {
		MemoryCopy(node->string.str + i, cur->string.str, cur->string.size);
		i += cur->string.size;
		if (cur != end_node) {
			node->string.str[i] = ' ';
			i += 1;
		}
	}
	return node;
}



// Since the pattern is split we have to join nodes when '(' starts in one and
// ends in another, if it doesnt end we just flatten the whole node and let the
// parsing code give the error
//
// TODO: Error when used provides (() wrong braces isnt working
internal String8List	*flatten_pattern(Arena *arena, String8List *cur_pattern)
{
	String8List	*result = push_array(arena, String8List, 1);
	String8Node	*start_node = cur_pattern->first;
	u64		size = 0;
	bool		started = false;
	for (String8Node *node = start_node; node != 0; node = node->next) {
		u8	*opening_brace = str8_find_chr(node->string, 0, '(', 0);
		u8	*closing_brace = str8_find_chr(node->string, 0, ')', 0);

		// This node starts the new node
		if (opening_brace) {
			if (started == true) {
				return (String8List *)UserError_PatternHasDoubleBrace;
			}
			started = true;
			start_node = node;
			size = 0;
		}

		// This node closes out if it has ')' or if it is the last so
		// we can emit an error later
		if (closing_brace || node->next == 0) {
			String8Node *new_node = flatten_from_to(arena, start_node, node, size + node->string.size);
			SLLQueuePush(result->first, result->last, new_node);
			size = 0;
			started = false;
			result->node_count++;
		}

		// The string size and 1 for a space
		if (started) {
			size += node->string.size;
			size += 1;
		}
	}

	return result;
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

	String8Node *cur_node = args->first;
	String8Node *prev_node = {0};
	for (; cur_node != NULL;) {
		if (cur_node->string.str[0] == '-') {
			if (prev_node != 0) {
				prev_node->next = cur_node->next;
				cur_node = prev_node->next;
				continue;
			} else {
				args->first = args->first->next;
				cur_node = args->first;
				continue;
			}
		}
		prev_node = cur_node;
		cur_node = cur_node->next;
	}

	PatternList	*pattern_list = push_array(arena, PatternList, 1);

	for (String8Node *node = args->first; node != NULL; node = node->next) {
		String8List	*cur_pattern = str8_split(scratch.arena, node->string, str8_lit_const(" \n\t\r\v"));

		// screw it we have optionals in C
		cur_pattern = flatten_pattern(scratch.arena, cur_pattern);
		if (cur_pattern < (String8List*)UserError_Count) {
			user_error((UserError) cur_pattern);
		}

		PatternNode	*pattern_node = push_array_no_zero(arena, PatternNode, 1);
		*pattern_node = (PatternNode){
			.next = NULL,
			.patterns = push_array_no_zero(arena, Pattern, cur_pattern->node_count),
			.pattern_count = cur_pattern->node_count,
		};
		u32	real_pattern_count = 0;
		for (String8Node *node = cur_pattern->first; node != 0; node = node->next) {
			String8		pattern_string = node->string;

			// TODO: Better error messages pointing to where the
			// brace should be so the user can see it easily on
			// more complicated patterns
			u8	*open_brace = str8_find_chr(pattern_string, 0, '(', 0);
			if (!open_brace)
				user_error(UserError_PatternStartsWithBrace);
			// closing_brace is the end of the string or else there is a user error
			u8	*closing_brace = str8_find_chr(pattern_string, 0, ')', 0);
			if (!(closing_brace && (u64)(closing_brace - pattern_string.str + 1) == pattern_string.size))
				user_error(UserError_PatternEndsWithBrace);

			String8	options_string = str8_range(pattern_string.str, closing_brace);
			if (open_brace != pattern_string.str) {
				for (u64 i = 0; i < options_string.size; i += 1) {
					if (options_string.str[i] == 'i')
						pattern_node->patterns[real_pattern_count].match_flags |= StringMatchFlags_CaseInsensitive;
				}
			}

			String8	pattern = str8_range(open_brace + 1, closing_brace);
			pattern = str8_copy(arena, pattern);
			pattern_node->patterns[real_pattern_count].pattern = pattern;

			real_pattern_count++;
		}
		pattern_node->pattern_count = real_pattern_count;
		pattern_node_push(pattern_node, pattern_list);
	}

	scratch_end(scratch);
	return pattern_list;
}
