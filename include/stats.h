#ifndef STATS_H
#define STATS_H

#include <stdatomic.h>
#include <stddef.h>

void stats_inc_accepted(void);
void stats_inc_rejected(void);
void stats_inc_active(void);
void stats_dec_active(void);
void stats_inc_accept_errors(void);

unsigned long stats_accepted(void);
unsigned long stats_rejected(void);
unsigned long stats_active(void);
unsigned long stats_accept_errors(void);

void stats_log_summary(void);

#endif
