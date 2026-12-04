#pragma once
#include "RankInfoQueryTrace.h"
extern volatile LONG fm08_rankinfo_query_trace_install_result;
int __cdecl fm08_rank_query_trace_preflight(const unsigned char *,uint32_t);
/* Fresh suspended-process startup only. Never an attach/hotpatch endpoint. */
int __cdecl fm08_rank_query_trace_install_at_startup(void);
