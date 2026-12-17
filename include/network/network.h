#ifndef NETWORK_H
#define NETWORK_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include "renderer.h"

void networkInit();
char *resolveURL(const char *base, const char *href);
char *fetchURL(char *url);
char *fetchUrlSync(char* url);
void *fetchUrlAsync(void *arg);

#endif