#include "HTML/formatting.h"

static void layoutFlexRow(LayoutNode *root, int offX, int offY,
                          double *w, double *h, int fixedHeight, int intrinsicWidth)
{
    LayoutNode *node = root->child;

    double totalWidth = 0.0;
    int autoWidths = 0;
    while (node)
    {
        if (!node->tag)
        {
            node = node->next;
            continue;
        }
        if (CSS_NUMERIC(node->tag, width))
        {
            node->layout.w = CSSPX(node->tag, width) + CSSPX(node->tag, paddingleft) + CSSPX(node->tag, paddingright);
            totalWidth += node->layout.w + CSSPX(node->tag, marginleft) + CSSPX(node->tag, marginright);
        }
        else
        {
            autoWidths++;
            double wdth = 0, hght = 0;
            BFCLayout(node, node->layout.x, node->layout.y, &wdth, &hght, 1, 1);
            totalWidth += node->layout.w + CSSPX(node->tag, marginleft) + CSSPX(node->tag, marginright);
        }

        if (node->next)
        {
            totalWidth += CSSPX(root->tag, gap);
        }
        node = node->next;
    }

    double padding = CSSPX(root->tag, paddingleft) + CSSPX(root->tag, paddingright);
    // During fit-content measurement the parent is still waiting for our width.
    if (intrinsicWidth)
        root->layout.w = totalWidth + padding;

    double availWidth = root->layout.w - padding;
    double scale = totalWidth > 0 && totalWidth > availWidth ? availWidth / totalWidth : 1.0;

    node = root->child;
    double maxChildH = 0;
    while (node)
    {
        if (!node->tag)
        {
            node = node->next;
            continue;
        }
        double wdth = 0, hght = 0;
        CSSLength originalWidth = node->tag->style.width;
        if (scale < 1.0 || !CSS_NUMERIC(node->tag, width))
        {
            double itemWidth = node->layout.w * scale;
            if (scale == 1.0 && autoWidths > 0)
                itemWidth += (availWidth - totalWidth) / autoWidths;
            double contentWidth = itemWidth - CSSPX(node->tag, paddingleft) - CSSPX(node->tag, paddingright);
            node->tag->style.width = makeCSSLength(contentWidth > 0 ? contentWidth : 0, CSS_PX);
        }
        BFCLayout(node, offX, offY, &wdth, &hght, 0, 1);
        node->tag->style.width = originalWidth;
        double outerH = node->layout.h + CSSPX(node->tag, margintop) + CSSPX(node->tag, marginbottom);
        if (outerH > maxChildH)
            maxChildH = outerH;
        offX += node->layout.w + CSSPX(node->tag, marginleft) + CSSPX(node->tag, marginright);
        if (node->next)
            offX += CSSPX(root->tag, gap);
        node = node->next;
    }

    *w = root->layout.w;
    if (!fixedHeight)
        root->layout.h = maxChildH + CSSPX(root->tag, paddingtop) + CSSPX(root->tag, paddingbottom);

    *h = root->layout.h;
}

static void layoutFlexColumn(LayoutNode *root, int offX, int offY, double y,
                             double *w, double *h, int fixedHeight)
{
    LayoutNode *node = root->child;

    double totalHeight = 0.0;
    while (node)
    {
        if (!node->tag)
        {
            node = node->next;
            continue;
        }
        if (CSS_NUMERIC(node->tag, height))
        {
            node->layout.w = CSSPX(node->tag, width) + CSSPX(node->tag, paddingleft) + CSSPX(node->tag, paddingright);
            node->layout.h = CSSPX(node->tag, height) + CSSPX(node->tag, paddingtop) + CSSPX(node->tag, paddingbottom);
            totalHeight += node->layout.h + CSSPX(node->tag, margintop) + CSSPX(node->tag, marginbottom);
        }
        else
        {
            double wdth = 0, hght = 0;
            BFCLayout(node, node->layout.x, node->layout.y, &wdth, &hght, 0, 1);
            totalHeight += node->layout.h + CSSPX(node->tag, margintop) + CSSPX(node->tag, marginbottom);
        }

        if (node->next)
        {
            totalHeight += CSSPX(root->tag, gap);
        }
        node = node->next;
    }

    double availHeight = root->layout.h - CSSPX(root->tag, paddingtop) - CSSPX(root->tag, paddingbottom);

    if (fixedHeight && totalHeight > availHeight)
    {
        double scale = availHeight / totalHeight;

        node = root->child;
        while (node)
        {
            if (!node->tag)
            {
                node = node->next;
                continue;
            }
            node->tag->style.height.value = node->layout.h * scale;
            node->tag->style.height.unit = CSS_PX;
            node = node->next;
        }
    }
    else
    {

        node = root->child;
        while (node)
        {
            if (!node->tag)
            {
                node = node->next;
                continue;
            }
            node->tag->style.height.value = node->layout.h;
            node->tag->style.height.unit = CSS_PX;
            node = node->next;
        }
    }

    node = root->child;

    while (node)
    {
        if (!node->tag)
        {
            node = node->next;
            continue;
        }
        double wdth = 0, hght = 0;
        BFCLayout(node, + offX, offY, &wdth, &hght, 0, 1);
        offY += node->layout.h + CSSPX(node->tag, margintop) + CSSPX(node->tag, marginbottom);
        if (node->next)
            offY += CSSPX(root->tag, gap);
        node = node->next;
    }

    if(!fixedHeight){
        root->layout.h = offY - y + CSSPX(root->tag, paddingtop) + CSSPX(root->tag, paddingbottom);
    } else {
        root->layout.h = CSSPX(root->tag, height) + CSSPX(root->tag, paddingtop) + CSSPX(root->tag, paddingbottom);
    }

    *w = root->layout.w;
    *h = root->layout.h;
}

void FlexLayout(LayoutNode *root, double x, double y, double *w, double *h, int fitContent)
{
    if (!root)
        return;
    if (!root->parent)
        return;

    int offX = x + CSSPX(root->tag, paddingleft);
    int offY = y + CSSPX(root->tag, paddingtop);

    if (CSS_NUMERIC(root->tag, width))
        root->layout.w = CSSPX(root->tag, width) + CSSPX(root->tag, paddingleft) + CSSPX(root->tag, paddingright);
    else
        root->layout.w = root->parent->layout.w - CSSPX(root->parent->tag, paddingleft) - CSSPX(root->parent->tag, paddingright) /* + CSSPX(root->tag, paddingleft) + CSSPX(root->tag, paddingright)*/;

    int fixedHeight = 0;
    if (CSS_NUMERIC(root->tag, height))
    {
        fixedHeight = 1;
        root->layout.h = CSSPX(root->tag, height) + CSSPX(root->tag, paddingtop) + CSSPX(root->tag, paddingbottom);
    }
    else
        root->layout.h = root->parent->layout.h - CSSPX(root->parent->tag, paddingtop) - CSSPX(root->parent->tag, paddingbottom) + CSSPX(root->tag, paddingtop) + CSSPX(root->tag, paddingbottom);

    if (root->tag->style.flexDirection)
        layoutFlexColumn(root, offX, offY, y, w, h, fixedHeight);
    else
        layoutFlexRow(root, offX, offY, w, h, fixedHeight, fitContent && !CSS_NUMERIC(root->tag, width));
}
