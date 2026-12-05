#include "watchpoint.h"
#include "expr.h"
#include <stdlib.h>

#define NR_WP 32

static WP wp_pool[NR_WP];
static WP *head;
static WP *free_;

void init_wp_pool(void) {
	for (unsigned int i = 0; i < NR_WP; i++) {
		free(wp_pool[i].expression);
		wp_pool[i] = (WP){
			.id = i,
			.next = i + 1 < NR_WP ? &wp_pool[i + 1] : NULL,
		};
	}
	head = NULL;
	free_ = wp_pool;
}

WatchpointResult watchpoint_add(const char *expression, const WP **created) {
	bool valid;
	uint32_t value = expr(expression, &valid);
	if (!valid) {
		return WATCHPOINT_INVALID_EXPRESSION;
	}
	if (free_ == NULL) {
		return WATCHPOINT_FULL;
	}
	char *copy = strdup(expression);
	if (copy == NULL) {
		return WATCHPOINT_NO_MEMORY;
	}

	WP *point = free_;
	free_ = point->next;
	point->expression = copy;
	point->value = value;
	point->valid = true;
	point->triggered = false;
	point->next = NULL;

	WP **link = &head;
	while (*link != NULL) {
		link = &(*link)->next;
	}
	*link = point;
	*created = point;
	return WATCHPOINT_OK;
}

bool watchpoint_remove(unsigned int id) {
	WP **link = &head;
	while (*link != NULL && (*link)->id != id) {
		link = &(*link)->next;
	}
	if (*link == NULL) {
		return false;
	}

	WP *point = *link;
	*link = point->next;
	free(point->expression);
	point->expression = NULL;
	point->next = free_;
	free_ = point;
	return true;
}

const WP *watchpoint_list(void) {
	return head;
}

void watchpoints_refresh(void) {
	for (WP *point = head; point != NULL; point = point->next) {
		point->value = expr(point->expression, &point->valid);
		point->triggered = false;
	}
}

bool watchpoints_check(void (*report)(const WP *, bool, uint32_t)) {
	bool triggered = false;
	for (WP *point = head; point != NULL; point = point->next) {
		uint32_t previous_value = point->value;
		bool previous_valid = point->valid;
		point->value = expr(point->expression, &point->valid);
		point->triggered = point->valid != previous_valid ||
			(point->valid && point->value != previous_value);
		if (point->triggered) {
			triggered = true;
			if (report != NULL) {
				report(point, previous_valid, previous_value);
			}
		}
	}
	return triggered;
}
