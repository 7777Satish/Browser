#ifndef NETWORK_H
#define NETWORK_H

void networkInit(void);
void networkShutdown(void);
char *resolveURL(const char *base, const char *href);
char *fetchUrlSync(const char *url);

#endif
