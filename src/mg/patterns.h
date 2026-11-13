#ifndef PATTERNS_H
#define PATTERNS_H

#include "base_str.h"

typedef u32	UserError;
enum
{
	UserError_PatternStartsWithBrace,
	UserError_PatternEndsWithBrace,
};

typedef struct
{
	String8			pattern;
	StringMatchFlags	match_flags;
}
Pattern;

typedef struct PatternNode	PatternNode;
struct PatternNode
{
	PatternNode	*next;
	Pattern		*patterns;
	u32		pattern_count;
};

typedef struct
{
	PatternNode	*first;
	PatternNode	*last;
	u32		node_count;
}
PatternList;

PatternList	*build_pattern_list(Arena *arena, int argc, char **argv);

#endif // !PATTERNS_H
