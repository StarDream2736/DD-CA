#ifndef __WATCHPOINT_H__
#define __WATCHPOINT_H__

#include "common.h"

typedef struct watchpoint {
	unsigned int id;
	char *expression;
	uint32_t value;
	bool valid;
	bool triggered;
	struct watchpoint *next;
} WP;

typedef enum {
	WATCHPOINT_OK,
	WATCHPOINT_INVALID_EXPRESSION,
	WATCHPOINT_FULL,
	WATCHPOINT_NO_MEMORY,
} WatchpointResult;

void init_wp_pool(void);
WatchpointResult watchpoint_add(const char *expression, const WP **created);
bool watchpoint_remove(unsigned int id);
const WP *watchpoint_list(void);
void watchpoints_refresh(void);
bool watchpoints_check(void (*report)(const WP *, bool, uint32_t));

#endif
