#include "HTML/tokenizer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int appendToken(ItemNode **head, ItemNode **tail, const char *content,
                       int isText, int isClosing)
{
    ItemNode *token = calloc(1, sizeof(*token));
    if (!token)
        return 0;

    token->content = strdup(content);
    if (!token->content)
    {
        free(token);
        return 0;
    }

    token->isText = isText;
    token->isClosing = isClosing;
    if (*tail)
        (*tail)->next = token;
    else
        *head = token;
    *tail = token;
    return 1;
}

void freeTokens(ItemNode *tokens)
{
    while (tokens)
    {
        ItemNode *next = tokens->next;
        free(tokens->content);
        free(tokens);
        tokens = next;
    }
}

ItemNode *tokenizeHTML(const char *file_content)
{
    int i = 0;
    size_t length = strlen(file_content);
    ItemNode *tokens = NULL;
    ItemNode *lastToken = NULL;

    int isTag = 0;
    int currentTextLen = 10;
    int currentTextIndex = 0;
    char *currentText = malloc(currentTextLen + 1);
    if (!currentText)
    {
        fprintf(stderr, "createDOM: failed to allocate currentText");
        return NULL;
    }

    currentText[currentTextIndex] = '\0';

    int currentTagLen = 10;
    int currentTagIndex = 0;
    char *currentTagText = malloc(currentTagLen + 1);
    if (!currentTagText)
    {
        fprintf(stderr, "createDOM: failed to allocate currentTagText");
        free(currentText);
        return NULL;
    }

    currentTagText[currentTagIndex] = '\0';

    int isComment = 0;
    int isScript = 0;

    while (file_content[i] != '\0')
    {
        char cc = file_content[i];
        if (cc == '\n' || cc == '\t' || (cc == ' ' && file_content[i + 1] == ' ') || (i > 0 && cc == ' ' && file_content[i - 1] == '\n'))
        {
            i += 1;
            continue;
        }

        if (isComment)
        {
            if (i + 2 < length && cc == '-' && file_content[i + 1] == '-' && file_content[i + 2] == '>')
            {
                isComment = 0;
                i += 3;
                continue;
            }
            i++;
            continue;
        }

        if (i + 3 < length && cc == '<' && file_content[i + 1] == '!' && file_content[i + 2] == '-' && file_content[i + 3] == '-')
        {
            isComment = 1;
            i += 4;
            continue;
        }

        if (isScript)
        {
            if (i + 8 < length && cc == '<' && file_content[i + 1] == '/' && file_content[i + 2] == 's' && file_content[i + 3] == 'c' && file_content[i + 4] == 'r' && file_content[i + 5] == 'i' && file_content[i + 6] == 'p' && file_content[i + 7] == 't' && file_content[i + 8] == '>')
            {
                isScript = 0;
                continue;
            }
            i++;
            continue;
        }

        if (cc == '<' && file_content[i + 1] != '<' && file_content[i + 1] != ' ')
        {
            isTag = 1;
            i += 1;
            if (currentTextIndex && !appendToken(&tokens, &lastToken, currentText, 1, 0))
                goto failed;

            currentText[0] = '\0';
            currentTextIndex = 0;
            continue;
        }

        if (cc == '>' && i > 0 && file_content[i - 1] != '>' && isTag)
        {

            isTag = 0;

            int closing = currentTagText[0] == '/';
            if (!appendToken(&tokens, &lastToken, currentTagText, 0, closing))
                goto failed;
            if (!closing && !strncasecmp(currentTagText, "script", 6))
                isScript = 1;

            currentTagText[0] = '\0';
            currentTagIndex = 0;
            i += 1;
            continue;
        }

        if (currentTextIndex >= currentTextLen - 1)
        {
            currentTextLen *= 2;
            char *newText = realloc(currentText, currentTextLen + 1);
            if (!newText)
            {
                goto failed;
            }
            currentText = newText;
        }

        if (currentTagIndex >= currentTagLen - 1)
        {
            currentTagLen *= 2;
            char *newText = realloc(currentTagText, currentTagLen + 1);

            if (!newText)
            {
                goto failed;
            }

            currentTagText = newText;
        }

        if (!isTag)
        {
            currentText[currentTextIndex++] = cc;
            currentText[currentTextIndex] = '\0';
        }
        else
        {
            currentTagText[currentTagIndex++] = cc;
            currentTagText[currentTagIndex] = '\0';
        }

        i++;
    }

    free(currentText);
    free(currentTagText);

    return tokens;

failed:
    fprintf(stderr, "createDOM: failed to allocate HTML token storage\n");
    free(currentText);
    free(currentTagText);
    freeTokens(tokens);
    return NULL;
}
