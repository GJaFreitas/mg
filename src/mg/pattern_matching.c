#include "base_arena.h"
#include "base_file.h"
#include "base_str.h"
#include "mg.h"
#include "patterns.h"

String8List	*process_file(Arena *arena, String8 path, PatternList *pattern_list, ProgramOptions options, ThreadStorage *ts)
{
	Temp	scratch = scratch_begin(&arena, 1);

	String8List	*list = push_array(arena, String8List, 1);
	String8		line;
	String8		data = data_from_file_path(scratch.arena, path);
	ts->files_read++;
	u8		*line_end = data.str;

	u32	line_nr = 0;
	for (;;) {
		u8	*next_line_end = str8_find_chr(data, line_end - data.str, '\n', 0);
		if (next_line_end == 0) break;
		line = str8_range(line_end, next_line_end);
		line_end = next_line_end;
		line_end++;
		if (line.size == 0) continue;

		bool	result = true;
		for (PatternNode *node = pattern_list->first; node != 0; node = node->next) {
			for (u32 i = 0; i < node->pattern_count; i++) {
				Pattern	pat = node->patterns[i];
				if (!str8_match_pattern(line, pat.pattern, pat.match_flags)) {
					result = false;
					break;
				}
			}
		}
		if (result) {
			String8	final_string = str8f(arena, "%u: %S\n", line_nr, line);
			str8_list_push(arena, list, final_string);
			ts->pattern_occurences++;
		}
		line_nr++;
	}
	scratch_end(scratch);
	return list;
}
