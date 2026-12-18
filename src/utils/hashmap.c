#include "utils/hashmap.h"
#include <strings.h>
#include <stdlib.h>
#include <SDL2/SDL_stdinc.h>

HashMap* createHashmap(){
    HashMap* hashmap = calloc(1, sizeof(HashMap));
    return hashmap;
}

uint64_t hashString(const char *str)
{
    uint64_t hash = 14695981039346656037ULL;

    while (*str)
    {
        hash ^= (unsigned char)*str++;
        hash *= 1099511628211ULL;
    }

    return hash;
}

int insertIntoHashmap(HashMap* hashmap, char* key, char* value){
    if (!hashmap || !key || !value)
        return 0;
    int index = hashString(key) % HASHMAP_SIZE;
    HashEntry* entry = calloc(1, sizeof(HashEntry));
    if (!entry)
        return 0;
    entry->key = key;
    entry->value = value;

    entry->next = hashmap->entries[index];
    hashmap->entries[index] = entry;
    return 1;

}

char* getFromHashmap(HashMap* hashmap, char* key){
    if (!hashmap)
        return NULL;
    int index = hashString(key) % HASHMAP_SIZE;
    HashEntry* entry = hashmap->entries[index];
    while (entry)
    {
        if(!strcasecmp(entry->key, key)){
            return entry->value;
        }
        entry = entry->next;
    }

    return NULL;
}

void freeHashmap(HashMap *hashmap)
{
    if (!hashmap)
        return;

    for (size_t i = 0; i < HASHMAP_SIZE; i++)
    {
        HashEntry *entry = hashmap->entries[i];
        while (entry)
        {
            HashEntry *next = entry->next;
            SDL_free(entry->key);
            SDL_free(entry->value);
            free(entry);
            entry = next;
        }
    }
    free(hashmap);
}
