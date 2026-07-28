#ifndef TASK_H_
#define TASK_H_

/*
 * task.h — application task entry points  (origin: Lab 6 / Lab 8)
 *
 * These were declared with bare `extern void task_x(void);` lines inside
 * main.c in Labs 6 and 8. Collecting them in a header lets main.c and
 * task.c share one declaration, so a signature change can no longer
 * silently disagree between the two files. Bodies and timing are
 * unchanged.
 *
 * Fixed-priority assignment (see the RMS worksheet in task.c):
 *   task_high    priority 2   C = 1 s   T = 4  s
 *   task_medium  priority 1   C = 2 s   T = 9  s
 *   task_low     priority 0   C = 3 s   T = 15 s
 */

void task_high(void);
void task_medium(void);
void task_low(void);

#endif /* TASK_H_ */
