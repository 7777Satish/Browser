#ifndef NETWORK_H
#define NETWORK_H

#include <stdatomic.h>

void networkInit(void);
void networkShutdown(void);
char *resolveURL(const char *base, const char *href);
char *fetchUrlSync(const char *url, const atomic_bool *cancelled);

#endif
