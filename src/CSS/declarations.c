#include "CSS/style.h"
#include "HTML/parser.h"

#include <ctype.h>
#include <stdlib.h>
#include <strings.h>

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

static void applyDeclaration(TagNode *tag, const char *key, char *value)
{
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
        int r = -1, g = 0, b = 0, a = 255;
        parseColor(value, 0, (int)strlen(value), &r, &g, &b, &a);
        if (r < 0) // No recognized color was parsed.
            return;
        if (!strcasecmp(key, "color"))
            tag->style.color = (SDL_Color){r, g, b, a};
        else
            tag->style.background = (SDL_Color){r, g, b, a};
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

        applyDeclaration(tag, key, value);

        if (ind < end && content[ind] == ';')
            ind++;
    }
}
