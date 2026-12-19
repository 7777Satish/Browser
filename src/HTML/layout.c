#include "HTML/formatting.h"
#include "renderer/renderer.h"

static double tagFontSizePx(const TagNode *tag)
{
    if (!tag)
        return 16;

    double parentFontSize = tagFontSizePx(tag->parent);
    CSSLength size = tag->style.fontsize;
    if (cssLengthIsAuto(size))
        return parentFontSize;

    return cssLengthToPixels(size, parentFontSize, WINDOW_W, WINDOW_H,
                             parentFontSize, 16);
}

double tagLengthPx(const TagNode *tag, CSSLength length, const char *property)
{
    if (!tag)
        return 0;

    double parentFontSize = tagFontSizePx(tag->parent);
    double basis = WINDOW_W;
    if (!strcmp(property, "height") || !strcmp(property, "maxHeight"))
        basis = tag->parent && tag->parent->layout.h > 0 ? tag->parent->layout.h : WINDOW_H;
    else if (!strcmp(property, "fontsize"))
        basis = parentFontSize;
    else if (tag->parent && tag->parent->layout.w > 0)
        basis = tag->parent->layout.w;

    double fontSize = !strcmp(property, "lineheight") ? tagFontSizePx(tag) : parentFontSize;
    return cssLengthToPixels(length, basis, WINDOW_W, WINDOW_H, fontSize, 16);
}

int cssLengthHasNumericValue(CSSLength length)
{
    switch (length.unit)
    {
    case CSS_PX:
    case CSS_PERCENT:
    case CSS_VW:
    case CSS_VH:
    case CSS_EM:
    case CSS_REM:
    case CSS_PT:
        return 1;
    case CSS_AUTO:
    case CSS_FIT_CONTENT:
    case CSS_MIN_CONTENT:
    case CSS_MAX_CONTENT:
        return 0;
    }

    return 0;
}

static void layoutBlock(LayoutNode *node, int x, int y, int fitContent)
{
    node->layout.x = x + CSSPX(node->tag, marginleft);
    node->layout.y = y + CSSPX(node->tag, margintop);

    double width = 0, height = 0;

    int ownFit = node->tag->style.fitContent;

    if (node->tag->style.displayInner == DISPLAY_INNER_FLEX)
    {
        FlexLayout(node, node->layout.x, node->layout.y, &width, &height, fitContent || ownFit);
    }
    else
    {
        if (CSS_NUMERIC(node->tag, width) && !ownFit)
        {
            node->layout.w = CSSPX(node->tag, paddingleft) + CSSPX(node->tag, width) + CSSPX(node->tag, paddingright);
            BFCLayout(node->child, node->layout.x + CSSPX(node->tag, paddingleft), node->layout.y + CSSPX(node->tag, paddingtop), &width, &height, 0, 0);
        }
        else if (fitContent || ownFit)
        {
            BFCLayout(node->child, node->layout.x + CSSPX(node->tag, paddingleft), node->layout.y + CSSPX(node->tag, paddingtop), &width, &height, 1, 0);
            node->layout.w = CSSPX(node->tag, paddingleft) + width + CSSPX(node->tag, paddingright);
        }
        else
        {
            if (node->parent)
            {
                double avail = node->parent->layout.w - CSSPX(node->parent->tag, paddingleft) - CSSPX(node->parent->tag, paddingright) - CSSPX(node->tag, marginleft) - CSSPX(node->tag, marginright);
                node->layout.w = avail;
            }
            else
                node->layout.w = WINDOW_W;

            BFCLayout(node->child, node->layout.x + CSSPX(node->tag, paddingleft), node->layout.y + CSSPX(node->tag, paddingtop), &width, &height, 0, 0);
        }

        if (CSS_NUMERIC(node->tag, height) && !ownFit)
        {
            node->layout.h = CSSPX(node->tag, paddingtop) + CSSPX(node->tag, height) + CSSPX(node->tag, paddingbottom);
        }
        else
        {
            node->layout.h = CSSPX(node->tag, paddingtop) + height + CSSPX(node->tag, paddingbottom);
        }
    }
}

static void layoutInlineBlock(LayoutNode *node, int x, int y, int fitContent)
{
    node->layout.h = 0;
    clearLayoutLines(node);
    node->layout.x = x;
    node->layout.y = y;

    if (!fitContent)
    {
        if (node->parent)
            node->layout.w = node->parent->layout.w - CSSPX(node->parent->tag, paddingleft) - CSSPX(node->parent->tag, paddingright);
        else
            node->layout.w = WINDOW_W;

        double wdth = 0, hgth = 0;

        IFCLayout(node->child, node, node->layout.x, node->layout.y, &wdth, &hgth, fitContent);
    }
    else
    {
        double wdth = 0, hgth = 0;

        IFCLayout(node->child, node, node->layout.x, node->layout.y, &wdth, &hgth, fitContent);

        node->layout.w = wdth;
    }
}

void BFCLayout(LayoutNode *root, double x, double y, double *w, double *h, int fitContent, int onlyOne)
{
    if (!root)
        return;

    LayoutNode *node = root;
    int offX = x;
    int offY = y;

    while (node)
    {
        if (node->type != 2 && node->tag)
        {
            layoutBlock(node, offX, offY, fitContent);

            offY += CSSPX(node->tag, margintop) + node->layout.h + CSSPX(node->tag, marginbottom);

            if (node->tag->name && !strcasecmp(node->tag->name, "br"))
            {
                offY += 10;
            }

            if (node->layout.w > *w)
            {
                *w = node->layout.w;
            }
        }
        else
        {
            layoutInlineBlock(node, offX, offY, fitContent);

            if (node->layout.w > *w)
            {
                *w = node->layout.w;
            }

            offY += node->layout.h;
        }

        node->layout.r.x = node->layout.x;
        node->layout.r.y = node->layout.y;
        node->layout.r.w = node->layout.w;
        node->layout.r.h = node->layout.h;

        if (onlyOne)
        {
            break;
        }
        node = node->next;
    }

    *h = offY - y;
}
