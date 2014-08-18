#ifndef _NS_EVENT_H_
#define _NS_EVENT_H_

void ns_event_loop(int* keepRunning);

void ns_run_in_event_loop(void (*func)());

#endif /* _NS_EVENT_H_ */
