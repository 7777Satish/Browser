#include "HTML/parser.h"

#include <stdlib.h>

static void appendClasses(TagNode *tag, const char *value, int length)
{
    int i = 0;
    while (i < length)
    {
        while (i < length && value[i] == ' ')
            i++;
        int start = i;
        while (i < length && value[i] != ' ')
            i++;
        if (start == i)
            break;

        ContentNode *entry = malloc(sizeof(*entry));
        if (!entry)
            return;
        entry->len = i - start;
        entry->content = strndup(value + start, entry->len);
        if (!entry->content)
        {
            free(entry);
            return;
        }
        entry->next = tag->classes;
        tag->classes = entry;
    }
}

void parseTag(TagNode *tag)
{
    if (tag->isText)
        return;
    if (tag->isClosing)
    {
        tag->content += 1;
    }
    const char *start = tag->content;
    size_t length = 0;
    while (tag->content[0])
    {
        length++;
        tag->content += 1;
        if (tag->content[0] == ' ' || tag->content[0] == '/' || tag->content[0] == '>')
        {
            tag->content += 1;
            break;
        }
    }
    tag->name = strndup(start, length);

    if (!tag->content[0] || tag->content[0] == '>')
        return;

    int ind = 0;
    int vLen = 64;
    int vInd = 0;
    char *v = malloc(vLen);

    if (!v)
        return;

    while (tag->content[ind] && tag->content[ind] != '>')
    {
        while (tag->content[ind] && (tag->content[ind] == ' ' || tag->content[ind] == '\n'))
        {
            ind++;
        }

        v[0] = '\0';
        vInd = 0;

        while (tag->content[ind] && tag->content[ind] != '=' && tag->content[ind] != ' ' && tag->content[ind] != '>')
        {
            if (vInd + 1 >= vLen)
            {
                vLen *= 2;
                char *vr = realloc(v, vLen);
                if (!vr)
                {
                    free(v);
                    return;
                }
                v = vr;
            }
            v[vInd++] = tag->content[ind];
            ind++;
        }

        v[vInd] = '\0';

        char *attrName = SDL_strdup(v);

        v[0] = '\0';
        vInd = 0;

        while (tag->content[ind] && (tag->content[ind] == ' ' || tag->content[ind] == '\n'))
        {
            ind++;
        }

        if (tag->content[ind] && tag->content[ind] == '=')
        {
            ind++;
            while (tag->content[ind] && (tag->content[ind] == ' ' || tag->content[ind] == '\n'))
            {
                ind++;
            }

            char terminator = ' ';

            if (tag->content[ind] && tag->content[ind] == '"')
                terminator = '"';
            else if (tag->content[ind] && tag->content[ind] == '\'')
                terminator = '\'';

            ind++;

            while (tag->content[ind] && tag->content[ind] != terminator)
            {
                if (vInd + 1 >= vLen)
                {
                    vLen *= 2;
                    char *vr = realloc(v, vLen);
                    if (!vr)
                    {
                        SDL_free(attrName);
                        free(v);
                        return;
                    }
                    v = vr;
                }
                v[vInd++] = tag->content[ind];
                ind++;
            }

            ind++;
        }

        int attrLen = vInd;
        v[vInd] = '\0';

        char *attrValue = SDL_strdup(v);

        if (!tag->attributes)
            tag->attributes = createHashmap();
        if (!insertIntoHashmap(tag->attributes, attrName, attrValue))
        {
            SDL_free(attrName);
            SDL_free(attrValue);
            break;
        }

        if (vInd > 0 && !strcasecmp(attrName, "href"))
        {
            tag->attr_href = attrValue;
        }

        if (vInd > 0 && !strcasecmp(attrName, "id"))
        {

            tag->attr_id = attrValue;
        }

        if (vInd > 0 && !strcasecmp(attrName, "class"))
        {
            appendClasses(tag, attrValue, attrLen);
        }
    }

    free(v);
}
