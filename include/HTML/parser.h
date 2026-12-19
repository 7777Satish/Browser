#ifndef HTML_PARSER_H
#define HTML_PARSER_H

#include <stdatomic.h>

#include "HTML/layout.h"
#include "CSS/parser.h"
#include "utils/hashmap.h"

typedef struct ContentNode
{
    char* content;
    int len;
    struct ContentNode* next;
} ContentNode;

typedef struct TagNode{
    int isText;
    int isClosing;
    char* name;
    char* content;
    char* contentStorage;
    int type;
    Layout layout;
    Styles style;
    ContentNode* styleContentNodes;
    ContentNode* classes;
    char* attr_href;
    char* attr_id;
    char* attr_class;
    char* attr_style;
    HashMap* attributes;
    struct TagNode* next;
    struct TagNode* prev;
    struct TagNode* child;
    struct TagNode* parent;
    struct TagNode* lastChild;
    Text* text;
} TagNode;

void parseTag(TagNode *tag);
void freePage(Tab *tab);
void createDOM(const char *source, Tab *tab, const atomic_bool *cancelled);
char *serializeParsedHTML(const Tab *tab);

#endif
