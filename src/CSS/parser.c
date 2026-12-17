#include "CSS/parser.h"
#include "HTML/parser.h"

void parseCSS(TagNode *DOM);
void parseStyle(TagNode *tag);
int letterToIntColor(char v);
int parseInt(char *str, int start, int end);
void parseColor(char *str, int start, int end, int *r, int *g, int *b, int *a);
void parseRGB(char *str, int start, int end, int *r, int *g, int *b);
CSSBlockNode *parseFromStyle(const char *source);
void applyCSOMtoDOM(TagNode *DOM, CSSBlockNode *CSOM);
CSSBlockNode *insertToCSS(CSSBlockNode *final, CSSBlockNode *current);
int isStyle(char *s, int ind);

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
    currentWord[currentWordIndex] = '\0';

    CSSBlockNode *list = NULL;
    CSSBlockNode *listTail = NULL;

    int newLine = 1;
    CSSBlockNode *line = NULL;
    CSSBlockNode *lineTail = NULL;

    int currentListLength = 0;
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
            temp->name = SDL_strdup(currentWord);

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
                    // printf("\n%d\n", strlen(source[i+1]));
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
                currentWord = str;
            }
            currentWord[currentWordIndex++] = cc;
            currentWord[currentWordIndex] = '\0';
        }

        i++;
        continue;
    }

    // printParsedStyles(list);

    free(currentWord);

    return list;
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

                CSSBlockNode *temp = (CSSBlockNode *)malloc(sizeof(CSSBlockNode));
                temp->name = child->name;
                // temp->length = strlen(child->name);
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

void applyCSOMtoDOM(TagNode *DOM, CSSBlockNode *CSSOM)
{
    if (!CSSOM)
        return;
    TagNode *node = DOM;

    while (node)
    {
        CSSBlockNode *cnode = CSSOM;
        ContentNode *tail = node->styleContentNodes;

        CSSBlockNode *level = CSSOM;

        while (cnode)
        {
            if (node->name && cnode->name && !strcasecmp(node->name, cnode->name))
            {
                // printf("%s : %.*s\n", node->name, cnode->length, cnode->content);
                ContentNode *temp = (ContentNode *)malloc(sizeof(ContentNode));
                temp->content = cnode->content;
                temp->len = cnode->length;
                temp->next = NULL;
                if (!tail)
                {
                    node->styleContentNodes = temp;
                    tail = temp;
                }
                else
                {
                    tail->next = temp;
                    tail = temp;
                }

                CSSBlockNode *child = cnode->child;
                CSSBlockNode *lvl = level;
                while (child)
                {
                    CSSBlockNode *l = (CSSBlockNode *)malloc(sizeof(CSSBlockNode));
                    l->child = child->child;
                    l->content = child->content;
                    l->length = child->length;
                    l->name = child->name;
                    l->next = lvl;
                    lvl = l;

                    child = child->next;
                }

                level = lvl;
            }

            ContentNode *class = node->classes;
            while (class)
            {
                if (class->len && cnode->name && cnode->name[0] == '.' && !strcasecmp(class->content, cnode->name + 1))
                {
                    // printf("%s _ %s: %.*s\n", node->name, cnode->name, cnode->length, cnode->content);
                    ContentNode *temp = (ContentNode *)malloc(sizeof(ContentNode));
                    temp->content = cnode->content;
                    temp->len = cnode->length;
                    temp->next = NULL;
                    if (!tail)
                    {
                        node->styleContentNodes = temp;
                        tail = temp;
                    }
                    else
                    {
                        tail->next = temp;
                        tail = temp;
                    }

                    CSSBlockNode *child = cnode->child;
                    CSSBlockNode *lvl = level;
                    while (child)
                    {
                        CSSBlockNode *l = (CSSBlockNode *)malloc(sizeof(CSSBlockNode));
                        l->child = child->child;
                        l->content = child->content;
                        l->length = child->length;
                        l->name = child->name;
                        l->next = lvl;
                        lvl = l;
                        child = child->next;
                    }

                    level = lvl;
                }

                class = class->next;
            }

            if (node->attr_id && cnode->name && !strcasecmp(node->attr_id, cnode->name + 1))
            {
                // printf("%s\n", node->name);
                ContentNode *temp = (ContentNode *)malloc(sizeof(ContentNode));
                temp->content = cnode->content;
                temp->len = cnode->length;
                temp->next = NULL;
                if (!tail)
                {
                    node->styleContentNodes = temp;
                    tail = temp;
                }
                else
                {
                    tail->next = temp;
                    tail = temp;
                }

                CSSBlockNode *child = cnode->child;
                CSSBlockNode *lvl = level;
                while (child)
                {
                    CSSBlockNode *l = (CSSBlockNode *)malloc(sizeof(CSSBlockNode));
                    l->child = child->child;
                    l->content = child->content;
                    l->length = child->length;
                    l->name = child->name;
                    l->next = lvl;
                    lvl = l;

                    child = child->next;
                }

                level = lvl;
            }

            cnode = cnode->next;
        }

        if (node->child)
        {
            applyCSOMtoDOM(node->child, level);
            // printf("%s Child: %s\n", node->name, node->child->name);
            // free(level);
        }

        node = node->next;
    }
}

static CSSLength parseCSSLength(const char *value)
{
    while (isspace((unsigned char)*value))
        value++;

    if (!strcasecmp(value, "auto"))
        return makeCSSLength(0, CSS_AUTO);
    if (!strcasecmp(value, "fit-content"))
        return makeCSSLength(0, CSS_FIT_CONTENT);
    if (!strcasecmp(value, "min-content"))
        return makeCSSLength(0, CSS_MIN_CONTENT);
    if (!strcasecmp(value, "max-content"))
        return makeCSSLength(0, CSS_MAX_CONTENT);

    char *end;
    double amount = strtod(value, &end);
    if (end == value)
        return makeCSSLength(0, CSS_AUTO);
    while (isspace((unsigned char)*end))
        end++;

    CSSUnit unit = CSS_PX;
    if (!strncasecmp(end, "px", 2))
        unit = CSS_PX;
    else if (!strncasecmp(end, "vw", 2))
        unit = CSS_VW;
    else if (!strncasecmp(end, "vh", 2))
        unit = CSS_VH;
    else if (!strncasecmp(end, "rem", 3))
        unit = CSS_REM;
    else if (!strncasecmp(end, "em", 2))
        unit = CSS_EM;
    else if (!strncasecmp(end, "pt", 2))
        unit = CSS_PT;
    else if (*end == '%')
        unit = CSS_PERCENT;

    return makeCSSLength(amount, unit);
}

static void applyBoxShorthand(const char *value, CSSLength *top, CSSLength *right,
                              CSSLength *bottom, CSSLength *left)
{
    CSSLength values[4];
    int count = 0;
    const char *cursor = value;
    while (*cursor && count < 4)
    {
        while (isspace((unsigned char)*cursor))
            cursor++;
        if (!*cursor)
            break;
        char token[128];
        size_t length = 0;
        while (*cursor && !isspace((unsigned char)*cursor) && length + 1 < sizeof(token))
            token[length++] = *cursor++;
        token[length] = '\0';
        if (length)
            values[count++] = parseCSSLength(token);
    }

    if (count == 1)
        *top = *right = *bottom = *left = values[0];
    else if (count == 2)
    {
        *top = *bottom = values[0];
        *right = *left = values[1];
    }
    else if (count == 3)
    {
        *top = values[0];
        *right = *left = values[1];
        *bottom = values[2];
    }
    else if (count == 4)
    {
        *top = values[0];
        *right = values[1];
        *bottom = values[2];
        *left = values[3];
    }
}

void parseCSSProperties(TagNode *tag, char *content, int ind, int len)
{
    if (!tag || !content || len <= 0)
        return;

    int end = ind + len;
    while (ind < end)
    {
        while (ind < end && (isspace((unsigned char)content[ind]) || content[ind] == ';'))
            ind++;
        int keyStart = ind;
        while (ind < end && content[ind] != ':' && content[ind] != ';')
            ind++;
        if (ind >= end || content[ind] != ':')
        {
            while (ind < end && content[ind] != ';')
                ind++;
            continue;
        }

        int keyEnd = ind++;
        while (keyStart < keyEnd && isspace((unsigned char)content[keyStart]))
            keyStart++;
        while (keyEnd > keyStart && isspace((unsigned char)content[keyEnd - 1]))
            keyEnd--;
        int valueStart = ind;
        while (ind < end && content[ind] != ';')
            ind++;
        int valueEnd = ind;
        while (valueStart < valueEnd && isspace((unsigned char)content[valueStart]))
            valueStart++;
        while (valueEnd > valueStart && isspace((unsigned char)content[valueEnd - 1]))
            valueEnd--;

        char key[100];
        size_t keyLength = (size_t)(keyEnd - keyStart);
        if (keyLength >= sizeof(key))
            keyLength = sizeof(key) - 1;
        memcpy(key, content + keyStart, keyLength);
        key[keyLength] = '\0';

        char value[1024];
        size_t valueLength = (size_t)(valueEnd - valueStart);
        if (valueLength >= sizeof(value))
            valueLength = sizeof(value) - 1;
        memcpy(value, content + valueStart, valueLength);
        value[valueLength] = '\0';

        CSSLength length = parseCSSLength(value);
        if (!strcasecmp(key, "width"))
        {
            tag->style.width = length;
            tag->style.fitContent = length.unit == CSS_FIT_CONTENT || length.unit == CSS_MAX_CONTENT;
        }
        else if (!strcasecmp(key, "height"))
            tag->style.height = length;
        else if (!strcasecmp(key, "max-width"))
            tag->style.maxWidth = length;
        else if (!strcasecmp(key, "max-height"))
            tag->style.maxHeight = length;
        else if (!strcasecmp(key, "margin"))
        {
            applyBoxShorthand(value, &tag->style.margintop, &tag->style.marginright,
                              &tag->style.marginbottom, &tag->style.marginleft);
            tag->style.margin = parseCSSLength(value);
        }
        else if (!strcasecmp(key, "margin-top"))
            tag->style.margintop = length;
        else if (!strcasecmp(key, "margin-right"))
            tag->style.marginright = length;
        else if (!strcasecmp(key, "margin-bottom"))
            tag->style.marginbottom = length;
        else if (!strcasecmp(key, "margin-left"))
            tag->style.marginleft = length;
        else if (!strcasecmp(key, "padding"))
        {
            applyBoxShorthand(value, &tag->style.paddingtop, &tag->style.paddingright,
                              &tag->style.paddingbottom, &tag->style.paddingleft);
            tag->style.padding = parseCSSLength(value);
        }
        else if (!strcasecmp(key, "padding-top"))
            tag->style.paddingtop = length;
        else if (!strcasecmp(key, "padding-right"))
            tag->style.paddingright = length;
        else if (!strcasecmp(key, "padding-bottom"))
            tag->style.paddingbottom = length;
        else if (!strcasecmp(key, "padding-left"))
            tag->style.paddingleft = length;
        else if (!strcasecmp(key, "font-size"))
            tag->style.fontsize = length;
        else if (!strcasecmp(key, "line-height"))
            tag->style.lineheight = length;
        else if (!strcasecmp(key, "font-weight"))
        {
            double weight = !strcasecmp(value, "bold") ? 700 :
                            !strcasecmp(value, "normal") ? 400 : strtod(value, NULL);
            tag->style.fontweight = makeCSSLength(weight, CSS_PX);
        }
        else if (!strcasecmp(key, "text-align"))
        {
            double alignment = !strcasecmp(value, "center") ? 1 :
                               !strcasecmp(value, "right") ? 2 : 0;
            tag->style.textalign = makeCSSLength(alignment, CSS_PX);
        }
        else if (!strcasecmp(key, "border-radius"))
            tag->style.borderRadius = length;
        else if (!strcasecmp(key, "border") || !strcasecmp(key, "border-top") ||
                 !strcasecmp(key, "border-right") || !strcasecmp(key, "border-bottom") ||
                 !strcasecmp(key, "border-left"))
        {
            if (length.unit == CSS_AUTO)
                length = makeCSSLength(1, CSS_PX);
            if (!strcasecmp(key, "border"))
                tag->style.border = length;
            else if (!strcasecmp(key, "border-top"))
                tag->style.bordertop = length;
            else if (!strcasecmp(key, "border-right"))
                tag->style.borderright = length;
            else if (!strcasecmp(key, "border-bottom"))
                tag->style.borderbottom = length;
            else
                tag->style.borderleft = length;
        }
        else if (!strcasecmp(key, "display"))
        {
            if (!strcasecmp(value, "flex"))
            {
                tag->style.displayInner = DISPLAY_INNER_FLEX;
                tag->style.displayOuter = DISPLAY_OUTER_BLOCK;
            }
            else if (!strcasecmp(value, "block"))
            {
                tag->style.displayInner = DISPLAY_INNER_FLOW;
                tag->style.displayOuter = DISPLAY_OUTER_BLOCK;
            }
            else if (!strcasecmp(value, "inline"))
            {
                tag->style.displayInner = DISPLAY_INNER_FLOW;
                tag->style.displayOuter = DISPLAY_OUTER_INLINE;
            }
            else if (!strcasecmp(value, "none"))
                tag->style.displayOuter = DISPLAY_OUTER_NONE;
        }
        else if (!strcasecmp(key, "gap"))
            tag->style.gap = length;
        else if (!strcasecmp(key, "flex-direction"))
            tag->style.flexDirection = !strcasecmp(value, "column");
        else if (!strcasecmp(key, "flex-wrap"))
            tag->style.flexWrap = !strcasecmp(value, "wrap");
        else if (!strcasecmp(key, "align-items"))
            tag->style.alignItems = !strcasecmp(value, "center") ? 2 :
                                    !strcasecmp(value, "flex-start") ? 1 : 0;
        else if (!strcasecmp(key, "color") || !strcasecmp(key, "background"))
        {
            int r = 0, g = 0, b = 0, a = 255;
            parseColor(value, 0, (int)strlen(value), &r, &g, &b, &a);
            if (!strcasecmp(key, "color"))
                tag->style.color = (SDL_Color){r, g, b, a};
            else
                tag->style.background = (SDL_Color){r, g, b, a};
        }

        if (ind < end && content[ind] == ';')
            ind++;
    }
}

static double computedFontSize(const TagNode *tag)
{
    if (!tag)
        return 16;

    double parentFontSize = computedFontSize(tag->parent);
    CSSLength size = tag->style.fontsize;
    if (cssLengthIsAuto(size))
        return parentFontSize;

    return cssLengthToPixels(size, parentFontSize, WINDOW_W, WINDOW_H,
                             parentFontSize, 16);
}

static CSSLength computedLineHeight(const TagNode *tag)
{
    CSSLength lineHeight = tag->style.lineheight;
    if (cssLengthIsAuto(lineHeight))
        return lineHeight;

    double fontSize = computedFontSize(tag);
    return makeCSSLength(cssLengthToPixels(lineHeight, fontSize, WINDOW_W,
                                           WINDOW_H, fontSize, 16), CSS_PX);
}

void parseStyle(TagNode *tag)
{
    tag->style = (Styles){};
    if (tag->parent)
    {
        tag->style.color = tag->parent->style.color;
        // tag->style.background = tag->parent->style.background;
        tag->style.fontsize = makeCSSLength(computedFontSize(tag->parent), CSS_PX);
        tag->style.fontweight = tag->parent->style.fontweight;
        tag->style.textalign = tag->parent->style.textalign;
        tag->style.lineheight = computedLineHeight(tag->parent);
    }
    else
    {
        tag->style.color = (SDL_Color){20, 20, 20, 255};
        // tag->style.background = (SDL_Color){255, 255, 255, 255};
        tag->style.fontsize = makeCSSLength(BORDER_ICON_H + 1, CSS_PX);
        tag->style.textalign = makeCSSLength(0, CSS_PX);
    }

    tag->style.width = makeCSSLength(0, CSS_AUTO);

    tag->style.displayInner = DISPLAY_INNER_FLOW;
    tag->style.displayOuter = DISPLAY_OUTER_BLOCK;
    tag->style.gap = makeCSSLength(0, CSS_PX);
    tag->style.flexDirection = 0;
    tag->style.flexWrap = 0;
    tag->style.marginleft = makeCSSLength(0, CSS_PX);
    tag->style.marginright = makeCSSLength(0, CSS_PX);
    tag->style.margintop = makeCSSLength(0, CSS_PX);
    tag->style.marginbottom = makeCSSLength(0, CSS_PX);
    tag->style.fitContent = 0;

    tag->style.paddingleft = makeCSSLength(0, CSS_PX);
    tag->style.paddingright = makeCSSLength(0, CSS_PX);
    tag->style.paddingtop = makeCSSLength(0, CSS_PX);
    tag->style.paddingbottom = makeCSSLength(0, CSS_PX);

    // printf("%s|%s\n\n", tag->name, tag->content);

    // if (strcasecmp(tag->name, "div") == 0 || strcasecmp(tag->name, "h1") == 0 || strcasecmp(tag->name, "p") == 0 || strcasecmp(tag->name, "section") == 0 || strcasecmp(tag->name, "footer") == 0 || strcasecmp(tag->name, "nav") == 0 || strcasecmp(tag->name, "header") == 0)
    // {
    // tag->style.display = BLOCK;
    // }
    // else
    // {
    //     tag->type = 1;
    //     tag->style.display = INLINE;
    // }

    if (tag->name && strcasecmp(tag->name, "head") == 0)
    {
        tag->style.displayInner = DISPLAY_INNER_FLOW;
        tag->style.displayOuter = DISPLAY_OUTER_NONE;
    }
    else if (tag->name && strcasecmp(tag->name, "style") == 0)
    {
        tag->style.displayInner = DISPLAY_INNER_FLOW;
        tag->style.displayOuter = DISPLAY_OUTER_NONE;
    }
    else if (tag->name && strcasecmp(tag->name, "script") == 0)
    {
        tag->style.displayInner = DISPLAY_INNER_FLOW;

        tag->style.displayOuter = DISPLAY_OUTER_NONE;
    }
    else if (tag->name && strcasecmp(tag->name, "a") == 0)
    {
        tag->style.color = (SDL_Color){50, 50, 255, 255};
        tag->style.fontweight = makeCSSLength(400, CSS_PX);
    }
    else if (tag->name && strcasecmp(tag->name, "h1") == 0)
    {
        tag->style.fontsize = makeCSSLength(25, CSS_PX);
        tag->style.fontweight = makeCSSLength(500, CSS_PX);
    }
    else if (tag->name && strcasecmp(tag->name, "h2") == 0)
    {
        tag->style.fontsize = makeCSSLength(23, CSS_PX);
        tag->style.fontweight = makeCSSLength(400, CSS_PX);
    }
    else if (tag->name && strcasecmp(tag->name, "h3") == 0)
    {
        tag->style.fontsize = makeCSSLength(21, CSS_PX);
        tag->style.fontweight = makeCSSLength(400, CSS_PX);
    }
    else if (tag->name && strcasecmp(tag->name, "h4") == 0)
    {
        tag->style.fontsize = makeCSSLength(18, CSS_PX);
        tag->style.fontweight = makeCSSLength(400, CSS_PX);
    }
    else if (tag->name && strcasecmp(tag->name, "h5") == 0)
    {
        tag->style.fontsize = makeCSSLength(16, CSS_PX);
        tag->style.fontweight = makeCSSLength(400, CSS_PX);
    }
    else if (tag->name && strcasecmp(tag->name, "h6") == 0)
    {
        tag->style.fontsize = makeCSSLength(14, CSS_PX);
        tag->style.fontweight = makeCSSLength(400, CSS_PX);
    }
    else if (tag->name && strcasecmp(tag->name, "b") == 0)
    {
        tag->style.fontweight = makeCSSLength(400, CSS_PX);
    }
    else if (tag->name && strcasecmp(tag->name, "p") == 0)
    {
        tag->style.margintop = makeCSSLength(16, CSS_PX);
        tag->style.marginbottom = makeCSSLength(16, CSS_PX);
    }
    else if (tag->name && strcasecmp(tag->name, "button") == 0)
    {
        tag->style.border = makeCSSLength(1, CSS_PX);
        tag->style.paddingleft = makeCSSLength(6, CSS_PX);
        tag->style.paddingtop = makeCSSLength(1, CSS_PX);
        tag->style.paddingright = makeCSSLength(6, CSS_PX);
        tag->style.paddingbottom = makeCSSLength(1, CSS_PX);
        tag->style.background = (SDL_Color){239, 239, 239, 255};
        tag->style.displayOuter = DISPLAY_OUTER_INLINE;
        tag->style.displayInner = DISPLAY_INNER_FLOW;
    }
    else if (tag->name && (!strcasecmp(tag->name, "span") || !strcasecmp(tag->name, "a") || !strcasecmp(tag->name, "b") || !strcasecmp(tag->name, "i") || !strcasecmp(tag->name, "u")))
    {
        tag->style.displayOuter = DISPLAY_OUTER_INLINE;
        tag->style.displayInner = DISPLAY_INNER_FLOW;
    }
    else if (tag->name && strcasecmp(tag->name, "tr") == 0)
    {
        tag->style.displayOuter = DISPLAY_OUTER_BLOCK;
        tag->style.displayInner = DISPLAY_INNER_FLEX;
    }
    else if (tag->name && strcasecmp(tag->name, "li") == 0)
    {
        tag->style.paddingtop = makeCSSLength(10, CSS_PX);
        tag->style.paddingbottom = makeCSSLength(10, CSS_PX);
        tag->style.paddingleft = makeCSSLength(20, CSS_PX);
    }
    // if (tag->parent)
    //     tag->style.width = tag->parent->style.width;
    // else
    //     tag->style.width = WINDOW_W;

    // Parse Style
    ContentNode *cnode = tag->styleContentNodes;
    // int i = 0;
    while (cnode)
    {
        // i++;
        // printf("%d. %s __ %.*s\n", i, tag->name, cnode->len, cnode->content);
        parseCSSProperties(tag, cnode->content, 0, cnode->len);
        cnode = cnode->next;
    }

    // Parse inline style
    int isInside = 0;
    int ind = 0;
    size_t ln = strlen(tag->content);
    while (!isInside && ind + 6 < ln)
    {
        if (isStyle(tag->content, ind))
        {
            isInside = 1;
            ind += 7;
            break;
        }
        ind++;
    }

    if (!isInside)
        return;

    int len = ind;
    while (tag->content[len] != '"' && tag->content[len] != '\0')
    {
        len++;
    }

    // printf("%s : %s\n", tag->name, tag->content + ind);
    parseCSSProperties(tag, tag->content, ind, len - ind);
}

void parseCSS(TagNode *DOM)
{
    if (!DOM)
        return;
    if (DOM->content)
        parseStyle(DOM);
    if (DOM->child)
        parseCSS(DOM->child);
    if (DOM->next)
        parseCSS(DOM->next);
}

void parseRGB(char *str, int start, int end, int *r, int *g, int *b)
{
    int i = start;
    int values[10] = {0};
    int ind = -1;
    int dirty = 0;
    int lastInd = i;
    while (i < end && ind < 3)
    {
        if (!isdigit(str[i]))
        {
            if (dirty == 0)
            {
                ind++;
                values[ind] = parseInt(str, lastInd, i);
            }
            lastInd = i;
            dirty = 1;
        }
        else
        {
            dirty = 0;
        }
        i++;
    }

    *r = values[0];
    *g = values[1];
    *b = values[2];

    // printf("\nRGB : %d %d %d\n", r, g, b);
}

void parseRGBA(char *str, int start, int end, int *r, int *g, int *b, int *a)
{
    int i = start;
    int values[10] = {0};
    int ind = -1;
    int dirty = 0;
    int lastInd = i;
    while (i < end && ind < 3)
    {
        if (!isdigit(str[i]))
        {
            if (dirty == 0)
            {
                ind++;
                values[ind] = parseInt(str, lastInd, i);
            }
            lastInd = i;
            dirty = 1;
        }
        else
        {
            dirty = 0;
        }
        i++;
    }

    *r = values[0];
    *g = values[1];
    *b = values[2];
    *a = values[3];
    // printf("\nRGB : %d %d %d\n", r, g, b);
}

void parseHex(char *str, int start, int end, int *r, int *g, int *b, int *a)
{

    if (end - start == 3 || end - start == 4)
    {
        int red = letterToIntColor(str[start]);
        *r = (red + 0.0) / 15 * 255;
        int green = letterToIntColor(str[start + 1]);
        *g = (green + 0.0) / 15 * 255;

        int blue = letterToIntColor(str[start + 2]);
        *b = (blue + 0.0) / 15 * 255;
    }

    if (end - start == 4)
    {
        int alpha = letterToIntColor(str[start + 3]);
        *a = (alpha + 0.0) / 15 * 255;
    }

    if (end - start == 6 || end - start == 8)
    {
        int r1 = letterToIntColor(str[start]);
        int r2 = letterToIntColor(str[start + 1]);
        *r = r1 * 16 + r2;

        int g1 = letterToIntColor(str[start + 2]);
        int g2 = letterToIntColor(str[start + 3]);
        *g = g1 * 16 + g2;

        int b1 = letterToIntColor(str[start + 4]);
        int b2 = letterToIntColor(str[start + 5]);
        *b = b1 * 16 + b2;
    }

    if (end - start == 8)
    {
        int a1 = letterToIntColor(str[start + 6]);
        int a2 = letterToIntColor(str[start + 7]);
        *a = a1 * 16 + a2;
    }
}

void parseColor(char *str, int start, int end, int *r, int *g, int *b, int *a)
{
    while (start < end && str[start] != ';' && str[start] == ' ')
    {
        start++;
    }

    if (start >= end)
        return;

    if (!strncasecmp(str, "rgb(", 4))
    {
        parseRGB(str, start + 4, end, r, g, b);
        *a = 255;
        return;
    }
    else if (!strncasecmp(str, "rgba(", 5))
    {
        parseRGB(str, start + 4, end, r, g, b);
        return;
    }
    else if (str[start] == '#')
    {
        parseHex(str, start + 1, end, r, g, b, a);
    }
}

int letterToIntColor(char v)
{
    v = SDL_tolower(v);
    int o = 0;
    if (v >= '0' && v <= '9')
    {
        o = (int)v - (int)'0';
    }
    else
    {
        o = (int)v - (int)'a' + 10;
    }

    return o;
}

int parseInt(char *str, int start, int end)
{
    int i = start;
    int num = 0;
    while (i < end)
    {
        if (isdigit(str[i]))
        {
            num *= 10;
            int digit = str[i] - '0';
            num += digit;
        }
        i++;
    }
    return num;
}
