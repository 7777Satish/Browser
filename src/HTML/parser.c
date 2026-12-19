#include "HTML/parser.h"
#include "HTML/utils.h"
#include "browser/tabs.h"
#include "network/network.h"
#include "renderer/renderer.h"
#include "HTML/tokenizer.h"

static void freeContentNodes(ContentNode *nodes, int ownsContent)
{
    while (nodes)
    {
        ContentNode *next = nodes->next;
        if (ownsContent)
            free(nodes->content);
        free(nodes);
        nodes = next;
    }
}

static void freeDOM(TagNode *node)
{
    while (node)
    {
        TagNode *next = node->next;
        freeDOM(node->child);
        freeText(node->text);
        freeContentNodes(node->classes, 1);
        freeContentNodes(node->styleContentNodes, 0);
        freeHashmap(node->attributes);
        free(node->name);
        free(node->contentStorage);
        free(node);
        node = next;
    }
}

void freePage(Tab *tab)
{
    freeLayout(tab->layoutAllocations);
    tab->layoutAllocations = NULL;
    tab->LAYOUT = NULL;
    tab->hoveredElement = NULL;

    freeDOM(tab->DOM);
    tab->DOM = NULL;
    freeCSS(tab->CSOM);
    tab->CSOM = NULL;
    while (tab->stylenodes)
    {
        StyleNode *style = tab->stylenodes;
        tab->stylenodes = style->next;
        free(style->normalizedCSS);
        free(style);
    }

    SDL_FreeSurface(tab->titleSurface);
    tab->titleSurface = NULL;
    tab->MAXHEIGHT = 0;
}

static void appendChild(TagNode *parent, TagNode *child)
{
    if (!parent->child)
    {
        parent->child = child;
        return;
    }

    TagNode *last = parent->child;
    while (last->next)
        last = last->next;
    last->next = child;
    child->prev = last;
}

static int collectStylesheet(Tab *tab, TagNode *tag, const atomic_bool *cancelled)
{
    if (!tag->name)
        return 1;

    if (!strcasecmp(tag->name, "link"))
    {
        char *rel = getFromHashmap(tag->attributes, "rel");
        if (!rel || strcasecmp(rel, "stylesheet"))
            return 1;

        TagNode *text = calloc(1, sizeof(*text));
        if (!text)
            return 0;

        char *href = getFromHashmap(tag->attributes, "href");
        char *url = href ? resolveURL(tab->src, href) : NULL;
        text->contentStorage = url ? fetchUrlSync(url, cancelled) : NULL;
        text->content = text->contentStorage;
        free(url);
        tag->child = text;
    }
    else if (strcasecmp(tag->name, "style"))
    {
        return 1;
    }

    StyleNode *style = calloc(1, sizeof(*style));
    if (!style)
        return 0;
    style->node = tag;
    style->next = tab->stylenodes;
    tab->stylenodes = style;
    return 1;
}

static int updateTitle(Tab *tab, TagNode *parent)
{
    if (!parent || !parent->name || strcasecmp(parent->name, "title"))
        return 1;

    if (!parent->child)
        return 0;

    TTF_Font *font = TTF_OpenFont("assets/Poppins/Poppins-Regular.ttf", BORDER_ICON_H + 1);
    if (!font)
        return 0;
    SDL_Surface *title = TTF_RenderUTF8_Blended(font, parent->child->content,
                                               (SDL_Color){255, 255, 255, 255});
    TTF_CloseFont(font);
    if (!title)
        return 0;
    SDL_FreeSurface(tab->titleSurface);
    tab->titleSurface = title;
    return 1;
}

static TagNode *closingParent(TagNode *parent, const char *name)
{
    for (TagNode *node = parent; node && node->parent; node = node->parent)
    {
        if (node->name && name && !strcmp(node->name, name))
            return node->parent;
    }
    return parent;
}

static int buildDOM(Tab *tab, ItemNode *tokens, const atomic_bool *cancelled)
{
    TagNode *parent = NULL;
    for (ItemNode *token = tokens; token; token = token->next)
    {
        if (cancelled && atomic_load(cancelled))
            return 0;

        TagNode *tag = calloc(1, sizeof(*tag));
        if (!tag)
            return 0;

        tag->parent = parent;
        tag->isText = token->isText;
        tag->isClosing = token->isClosing;
        tag->contentStorage = token->content;
        token->content = NULL;
        tag->content = tag->contentStorage;
        parseTag(tag);

        if (!tab->DOM)
        {
            tab->DOM = tag;
            parent = tag;
            continue;
        }

        if (!tag->isClosing)
        {
            appendChild(parent, tag);
            if (tag->isText)
                continue;
            parent = tag;
            if (!collectStylesheet(tab, tag, cancelled))
                return 0;
        }

        if (tag->isClosing || isVoidTag(tag->name))
        {
            int titleReady = updateTitle(tab, parent);
            parent = closingParent(parent, tag->name);
            if (tag->isClosing)
                freeDOM(tag);
            if (!titleReady)
                return 0;
        }
    }
    return 1;
}

static void applyStyles(Tab *tab, const atomic_bool *cancelled)
{
    for (StyleNode *style = tab->stylenodes; style; style = style->next)
    {
        if (cancelled && atomic_load(cancelled))
            return;

        if (!style->node->child || !style->node->child->content)
            continue;

        style->normalizedCSS = strdup(style->node->child->content);
        if (!style->normalizedCSS)
            continue;
        for (char *p = style->normalizedCSS; *p; p++)
        {
            if (*p == '\n' || *p == '\r' || *p == '\t')
                *p = ' ';
        }

        CSSBlockNode *rules = parseFromStyle(style->normalizedCSS);
        tab->CSOM = insertToCSS(tab->CSOM, rules);
        freeCSS(rules);
    }
    applyCSOMtoDOM(tab->DOM, tab->CSOM);
    parseCSS(tab->DOM);
}

void createDOM(const char *source, Tab *tab, const atomic_bool *cancelled)
{
    if (!source || (cancelled && atomic_load(cancelled)))
        return;

    ItemNode *tokens = tokenizeHTML(source);
    int built = buildDOM(tab, tokens, cancelled);
    freeTokens(tokens);
    if (!built)
    {
        if (!cancelled || !atomic_load(cancelled))
            fprintf(stderr, "createDOM: failed to build document\n");
        freePage(tab);
        return;
    }

    applyStyles(tab, cancelled);
    if (!cancelled || !atomic_load(cancelled))
        buildLayout(tab);
}
