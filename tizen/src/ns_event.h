#ifndef _NS_EVENT_H_
#define _NS_EVENT_H_

#ifdef __cplusplus
extern "C" {
#endif
void ns_event_loop(int* keepRunning);

void ns_run_in_event_loop(void (*func)());

void ns_run_in_event_loop_with_bool(void (*func)(bool bArg), bool isTrue);

void set_application_icon(char *path);
#ifdef __cplusplus
}
#endif
#endif /* _NS_EVENT_H_ */
