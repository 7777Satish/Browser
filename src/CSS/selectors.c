#include "HTML/parser.h"

#include <stdlib.h>
#include <strings.h>

static void addRule(TagNode *tag, const CSSBlockNode *rule, ContentNode **tail,
                    CSSBlockNode **level)
{
    ContentNode *style = malloc(sizeof(*style));
    if (!style)
        return;
    style->content = rule->content;
    style->len = rule->length;
    style->next = NULL;
    if (*tail)
        (*tail)->next = style;
    else
        tag->styleContentNodes = style;
    *tail = style;

    for (const CSSBlockNode *child = rule->child; child; child = child->next)
    {
        CSSBlockNode *entry = malloc(sizeof(*entry));
        if (!entry)
            return;
        *entry = *child;
        entry->next = *level;
        *level = entry;
    }
}

void applyCSOMtoDOM(TagNode *DOM, CSSBlockNode *CSSOM)
{
    if (!CSSOM)
        return;

    for (TagNode *node = DOM; node; node = node->next)
    {
        ContentNode *tail = node->styleContentNodes;
        CSSBlockNode *level = CSSOM;
        for (CSSBlockNode *rule = CSSOM; rule; rule = rule->next)
        {
            if (node->name && rule->name && !strcasecmp(node->name, rule->name))
                addRule(node, rule, &tail, &level);

            for (ContentNode *class = node->classes; class; class = class->next)
            {
                if (class->len && rule->name && rule->name[0] == '.' &&
                    !strcasecmp(class->content, rule->name + 1))
                    addRule(node, rule, &tail, &level);
            }

            if (node->attr_id && rule->name && !strcasecmp(node->attr_id, rule->name + 1))
                addRule(node, rule, &tail, &level);
        }

        applyCSOMtoDOM(node->child, level);

        while (level != CSSOM)
        {
            CSSBlockNode *entry = level;
            level = entry->next;
            free(entry);
        }
    }
}
