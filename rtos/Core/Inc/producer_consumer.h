#ifndef PRODUCER_CONSUMER_H_
#define PRODUCER_CONSUMER_H_

#include "sem.h"

/*
 * producer_consumer.h
 *
 * Lab 9 producer-consumer demonstration.
 * producer_task signals data_sem after producing.
 * consumer_task blocks on data_sem until signalled.
 */

extern sem_t          data_sem;
extern volatile uint32_t shared_data;

void producer_task(void);
void consumer_task(void);

#endif /* PRODUCER_CONSUMER_H_ */
