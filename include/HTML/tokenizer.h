#ifndef HTML_TOKENIZER_H
#define HTML_TOKENIZER_H

typedef struct ItemNode
{
    int isText;
    int isClosing;
    char *content;
    struct ItemNode *next;
} ItemNode;

ItemNode *tokenizeHTML(const char *source);
void freeTokens(ItemNode *tokens);

#endif
