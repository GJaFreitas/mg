#ifndef PATTERNS_H
#define PATTERNS_H

#include "base_str.h"

typedef u32	UserError;
enum
{
	UserError_PatternStartsWithBrace,
	UserError_PatternEndsWithBrace,
};

typedef struct PatternNode	PatternNode;
struct PatternNode
{
	PatternNode		*next;
	String8List		pattern_list;
	StringMatchFlags	match_flags;
};

typedef struct
{
	PatternNode	*first;
	PatternNode	*last;
	u32		node_count;
}
PatternList;

#endif // !PATTERNS_H
