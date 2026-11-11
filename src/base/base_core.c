#define MEM_IMPLEMENTATION
#include "memfun.h"

#include "base_str.h"
#include "base_core.h"

#define STB_SPRINTF_IMPLEMENTATION
#include "stb_sprintf.h"

#define CGLM_ALL_UNALIGNED
#include <cglm/cglm.h>

///////////////////
// Helper functions

DenseTime	dense_time_from_date_time(DateTime date_time)
{
	DenseTime result = 0;
	result += date_time.year;
	result *= 12;
	result += date_time.month;
	result *= 31;
	result += date_time.day;
	result *= 24;
	result += date_time.hour;
	result *= 60;
	result += date_time.min;
	result *= 61;
	result += date_time.sec;
	result *= 1000;
	result += date_time.ms;
	return(result);
}
