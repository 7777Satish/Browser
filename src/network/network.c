#include "network/network.h"
#include <curl/curl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void networkInit(void)
{
    curl_global_init(CURL_GLOBAL_DEFAULT);
}

void networkShutdown(void)
{
    curl_global_cleanup();
}

typedef struct
{
    char *data;
    size_t size;
    size_t capacity;
} Response;

static size_t writeResponse(void *contents, size_t size, size_t nmemb, void *userp)
{
    Response *response = userp;
    if (size && nmemb > SIZE_MAX / size)
        return 0;
    size_t total = size * nmemb;
    if (total > SIZE_MAX - response->size - 1)
        return 0;

    size_t needed = response->size + total + 1;
    if (needed > response->capacity)
    {
        size_t capacity = response->capacity <= SIZE_MAX / 2 ? response->capacity * 2 : needed;
        if (capacity < needed)
            capacity = needed;

        char *data = realloc(response->data, capacity);
        if (!data)
            return 0;
        response->data = data;
        response->capacity = capacity;
    }

    memcpy(response->data + response->size, contents, total);

    response->size += total;
    response->data[response->size] = '\0';

    return total;
}

static int checkCancellation(void *context, curl_off_t downloadTotal, curl_off_t downloaded,
                             curl_off_t uploadTotal, curl_off_t uploaded)
{
    (void)downloadTotal;
    (void)downloaded;
    (void)uploadTotal;
    (void)uploaded;
    const atomic_bool *cancelled = context;
    return atomic_load(cancelled);
}

static char *fetchSite(const char *url, const atomic_bool *cancelled)
{
    CURL *curl = curl_easy_init();

    if (!curl)
        return NULL;

    Response response = {
        .data = NULL,
        .size = 0
    };

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeResponse);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    if (cancelled)
    {
        curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
        curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, checkCancellation);
        curl_easy_setopt(curl, CURLOPT_XFERINFODATA, cancelled);
    }

    /* Follow redirects */
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);

    CURLcode result = curl_easy_perform(curl);

    curl_easy_cleanup(curl);

    if (result != CURLE_OK)
    {
        free(response.data);
        return NULL;
    }

    return response.data;
}

char *resolveURL(const char *base, const char *href)
{
    if (strstr(href, "://"))
        return strdup(href);

    CURLU *u = curl_url();
    char *out = NULL, *result = NULL;

    if (u &&
        curl_url_set(u, CURLUPART_URL, base, CURLU_GUESS_SCHEME) == CURLUE_OK &&
        curl_url_set(u, CURLUPART_URL, href, 0) == CURLUE_OK &&
        curl_url_get(u, CURLUPART_URL, &out, 0) == CURLUE_OK)
        result = strdup(out);

    curl_free(out);
    curl_url_cleanup(u);
    return result;
}

static char *readLocalFile(const char *path)
{
    FILE *file = fopen(path, "r");
    if (!file)
        return NULL;

    long length = -1;
    if (fseek(file, 0, SEEK_END) == 0)
        length = ftell(file);

    char *content = NULL;
    if (length >= 0 && fseek(file, 0, SEEK_SET) == 0)
    {
        content = malloc((size_t)length + 1);
        if (content)
        {
            size_t count = fread(content, 1, (size_t)length, file);
            content[count] = '\0';
        }
    }
    fclose(file);
    return content;
}

char *fetchUrlSync(const char *url, const atomic_bool *cancelled)
{
    if (!url || (cancelled && atomic_load(cancelled)))
        return NULL;
    if (!strncasecmp(url, "file://", 7))
        return readLocalFile(url + 7);
    if (!strncasecmp(url, "http://", 7))
        url += 7;
    else if (!strncasecmp(url, "https://", 8))
        url += 8;
    return fetchSite(url, cancelled);
}
