#include "CSS/parser.h"

#include <stdlib.h>
#include <string.h>

CSSBlockNode *parseFromStyle(const char *source)
{
    if (!source)
        return NULL;

    int i = 0;
    int skip = 0;
    int bracedepth = 0;
    size_t len = strlen(source);

    int currentWordLen = 10;
    int currentWordIndex = 0;
    char *currentWord = malloc(currentWordLen + 1);
    if (!currentWord)
        return NULL;
    currentWord[currentWordIndex] = '\0';

    CSSBlockNode *list = NULL;
    CSSBlockNode *listTail = NULL;

    int newLine = 1;
    CSSBlockNode *lineTail = NULL;

    int currentStart = 0;

    int isComment = 0;
    while (i <= len)
    {
        char cc = source[i];
        if (cc == '\n' || cc == '\t' || (cc == ' ' && source[i + 1] == ' ') || (cc == ' ' && source[i + 1] == '{') || (i > 0 && cc == ' ' && source[i - 1] == '\n') || (i > 0 && cc == ' ' && source[i + 1] == '\n'))
        {
            i++;
            continue;
        }

        if (isComment)
        {
            if (cc == '*' && source[i + 1] == '/')
            {
                isComment = 0;
                i += 2;
                continue;
            }
            i++;
            continue;
        }

        if (cc == '/' && source[i + 1] == '*')
        {
            isComment = 1;
            i += 2;
            continue;
        }

        if (!skip && (cc == ' ' || cc == '{'))
        {
            if (cc == ' ' && !currentWordIndex)
            {
                i++;
                continue;
            }
            CSSBlockNode *temp = calloc(1, sizeof(CSSBlockNode));
            currentWord[currentWordIndex] = '\0';
            if (!temp)
                goto failed;
            temp->name = strdup(currentWord);
            if (!temp->name)
            {
                free(temp);
                goto failed;
            }

            currentWordIndex = 0;
            currentWord[0] = '\0';

            if (!newLine)
            {
                lineTail->child = temp;
                lineTail = temp;
            }
            else
            {
                lineTail = temp;

                if (listTail)
                    listTail->next = temp;
                listTail = temp;

                newLine = 0;
            }

            if (!list)
                list = temp;

            if (cc == '{')
            {
                if (!skip)
                {
                    lineTail->content = (char *)(source + i + 1);
                    skip = 1;
                    currentStart = i;
                }
                else
                    bracedepth++;
            }

            i++;
            continue;
        }

        if (skip && cc == '{')
        {
            bracedepth++;
        }

        if (cc == '}')
        {
            if (skip)
            {
                if (bracedepth > 0)
                {
                    bracedepth--;
                }
                else
                {
                    skip = 0;
                    newLine = 1;
                    lineTail->length = i - currentStart - 1;
                }
            }

            i++;
            continue;
        }

        if (!skip)
        {
            if (currentWordIndex >= currentWordLen)
            {
                currentWordLen *= 2;
                char *str = realloc(currentWord, currentWordLen + 1);
                if (!str)
                    goto failed;
                currentWord = str;
            }
            currentWord[currentWordIndex++] = cc;
            currentWord[currentWordIndex] = '\0';
        }

        i++;
        continue;
    }

    free(currentWord);

    return list;

failed:
    free(currentWord);
    freeCSS(list);
    return NULL;
}

CSSBlockNode *insertToCSS(CSSBlockNode *final, CSSBlockNode *current)
{

    CSSBlockNode *node = current;

    while (node)
    {

        CSSBlockNode *child = node;
        CSSBlockNode *listParent = NULL;
        CSSBlockNode *list = final;

        while (child)
        {
            if (child->name)
            {

                CSSBlockNode *temp = calloc(1, sizeof(*temp));
                if (!temp)
                    return final;
                temp->name = strdup(child->name);
                if (!temp->name)
                {
                    free(temp);
                    return final;
                }
                temp->length = child->length;
                if (child->content && child->length)
                    temp->content = child->content;
                temp->next = NULL;
                temp->child = NULL;

                if (!final)
                {
                    final = temp;
                    list = final;

                    listParent = list;
                    list = NULL;

                    child = child->child;
                    continue;
                }

                if (!list)
                {
                    listParent->child = temp;
                    list = temp;

                    listParent = list;
                    list = NULL;

                    child = child->child;
                    continue;
                }

                CSSBlockNode *i = list;

                int found = 0;
                while (i->next)
                {
                    if (!strcasecmp(i->name, child->name))
                    {
                        found = 1;
                        list = i;
                        break;
                    }
                    i = i->next;
                }

                if (!strcasecmp(i->name, child->name))
                {
                    found = 1;
                    list = i;
                }

                if (found)
                {
                    if (temp->content && temp->length)
                    {
                        list->content = temp->content;
                        list->length = temp->length;
                    }

                    free(temp->name);
                    free(temp);
                    listParent = list;
                    list = list->child;
                }
                else
                {
                    i->next = temp;
                    listParent = temp;
                    list = NULL;
                }
            }
            child = child->child;
        }
        node = node->next;
    }

    return final;
}

void freeCSS(CSSBlockNode *rules)
{
    while (rules)
    {
        CSSBlockNode *next = rules->next;
        freeCSS(rules->child);
        free(rules->name);
        free(rules);
        rules = next;
    }
}
