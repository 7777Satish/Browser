#include "HTML/layout.h"
#include "renderer.h"
#include "HTML/parser.h"
#include "utils/mouse.h"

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

static double tagLengthPx(const TagNode *tag, CSSLength length, const char *property)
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

static int cssLengthHasNumericValue(CSSLength length)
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

#define CSSPX(tag, property) tagLengthPx((tag), (tag)->style.property, #property)
#define CSS_SPECIFIED(tag, property) (!cssLengthIsAuto((tag)->style.property))
#define CSS_NUMERIC(tag, property) (cssLengthHasNumericValue((tag)->style.property))

void IFCLayout(LayoutNode *root, LayoutNode *parent, double x, double y, double *w, double *h, int fitContent);

void flexLayout(TagNode *root, double x, double y, int *width, int *height);

void layout(TagNode *root, double x, double y, double *width, double *height)
{
    if (!root)
        return;

    if (root->name && (!strcasecmp(root->name, "head") || !strcasecmp(root->name, "style") || !strcasecmp(root->name, "script")))
    {
        layout(root->next, x, y, width, height);
        return;
    }

    if (root->style.displayOuter == DISPLAY_OUTER_NONE)
    {
        layout(root->next, x, y, width, height);
        return;
    }

    if (root->isText)
    {
        if (!root->text)
        {
            TTF_Font *font;

            if (root->style.fontweight.value >= 500)
            {
                font = TTF_OpenFont("assets/Poppins/Poppins-Bold.ttf", CSSPX(root, fontsize));
            }
            else if (root->style.fontweight.value >= 400)
            {
                font = TTF_OpenFont("assets/Poppins/Poppins-Medium.ttf", CSSPX(root, fontsize));
            }
            else
            {
                font = TTF_OpenFont("assets/Poppins/Poppins-Regular.ttf", CSSPX(root, fontsize));
            }

            root->text = parseText(root->content, font, root->style.color);
        }

        root->layout.x = x;
        root->layout.y = y;

        if (root->parent)
        {
            if (root->parent->style.displayOuter == DISPLAY_OUTER_INLINE)
            {
                root->layout.h = 20;

                TagNode *lastBlock = root->parent;

                while (lastBlock->parent && root->parent->style.displayOuter == DISPLAY_OUTER_INLINE)
                {
                    lastBlock = lastBlock->parent;
                }

                Text *node = root->text;
                int x = 0, y = 0;
                while (node)
                {
                    if (x + node->width >= lastBlock->layout.w)
                    {
                        x = 0;
                        if (CSS_SPECIFIED(root, lineheight))
                            y += CSSPX(root, lineheight);
                        else
                            y += root->text->height;
                    }

                    x += node->width + 8;
                    node = node->next;
                }

                if (root->text)
                {
                    root->layout.h = root->text->height;
                    root->layout.w = x;
                }

                *width += root->layout.w;
                *height = root->layout.h;
            }
            else
            {
                root->layout.w = root->parent->layout.w;

                root->layout.h = 20;

                Text *node = root->text;
                int x = 0, y = 0;
                while (node)
                {
                    if (x + node->width >= root->layout.w)
                    {
                        x = 0;
                        if (CSS_SPECIFIED(root, lineheight))
                            y += CSSPX(root, lineheight);
                        else
                            y += root->text->height;
                    }

                    x += node->width + 8;
                    node = node->next;
                }

                if (root->text)
                {
                    root->layout.h = y + root->text->height;
                }

                *height += root->layout.h;
            }
        }
        else
        {
            root->layout.w = WINDOW_W;
            *height += root->layout.h;
        }
    }
    else
    {
        if (root->parent)
        {
            if (root->parent->style.displayInner == DISPLAY_INNER_FLOW)
            {
                if (root->style.displayOuter == DISPLAY_OUTER_BLOCK)
                {
                    TagNode *lastBlock = root->parent;

                    while (lastBlock->parent && root->parent->style.displayOuter == DISPLAY_OUTER_INLINE)
                    {
                        lastBlock = lastBlock->parent;
                    }

                    if (CSS_NUMERIC(root, width))
                        root->layout.w = CSSPX(root, width) + CSSPX(root, paddingright) + CSSPX(root, paddingleft);
                    else
                        root->layout.w = lastBlock->layout.w - CSSPX(root->parent, paddingright) - CSSPX(root->parent, paddingleft) + CSSPX(root, paddingright) + CSSPX(root, paddingleft);
                    // }

                    root->layout.x = lastBlock->layout.x + CSSPX(lastBlock, paddingleft) + CSSPX(root, marginleft);
                    root->layout.y = y + CSSPX(root, margintop);

                    // if (root->parent->style.displayInner == DISPLAY_INNER_FLEX && root->parent->style.alignItems == 2)
                    // {
                    //     root->layout.x = x + root->parent->layout.w / 2 - root->layout.w / 2;
                    // }

                    double wdth = 0, hght = 0;
                    if (root->child)
                        layout(root->child, root->layout.x + CSSPX(root, paddingleft), root->layout.y + CSSPX(root, paddingtop), &wdth, &hght);

                    if (!strcasecmp(root->name, "br"))
                    {
                        hght += 20;
                    }
                    hght += CSSPX(root, paddingtop) + CSSPX(root, paddingbottom);
                    if (CSS_NUMERIC(root, height))
                        hght = CSSPX(root, height) + CSSPX(root, paddingtop) + CSSPX(root, paddingbottom);
                    root->layout.h = hght;
                    *height += hght + CSSPX(root, margintop) + CSSPX(root, marginbottom);
                    *width += root->layout.w + CSSPX(root, marginleft) + CSSPX(root, marginright);

                    // layout(root->next, root->layout.x - CSSPX(root, marginleft), root->layout.y + root->layout.h + CSSPX(root, marginbottom), width, height);
                    // return;
                }
                else if (root->style.displayOuter == DISPLAY_OUTER_INLINE)
                {
                    // if (CSSPX(root, width))
                    //     root->layout.w = CSSPX(root, width) + CSSPX(root, paddingright) + CSSPX(root, paddingleft);
                    // else
                    //     root->layout.w = root->parent->layout.w - CSSPX(root->parent, paddingright) - CSSPX(root->parent, paddingleft) + CSSPX(root, paddingright) + CSSPX(root, paddingleft);
                    // }

                    root->layout.x = x + CSSPX(root, marginleft);
                    root->layout.y = y + CSSPX(root, margintop);
                    if (root->parent->style.alignItems == 2)
                    {
                        root->layout.x = x + root->parent->layout.w / 2 - root->layout.w / 2;
                    }

                    double wdth = CSSPX(root, paddingleft) + CSSPX(root, paddingright), hght = CSSPX(root, paddingtop) + CSSPX(root, paddingbottom);
                    if (root->child)
                        layout(root->child, root->layout.x + CSSPX(root, paddingleft), root->layout.y + CSSPX(root, paddingtop), &wdth, &hght);

                    hght += CSSPX(root, paddingtop) + CSSPX(root, paddingbottom);
                    if (CSS_NUMERIC(root, height))
                        hght = CSSPX(root, height) + CSSPX(root, paddingtop) + CSSPX(root, paddingbottom);
                    root->layout.h = hght;

                    if (CSS_NUMERIC(root, width))
                        wdth = CSSPX(root, width) + CSSPX(root, paddingleft) + CSSPX(root, paddingright);
                    root->layout.w = wdth;
                    *height += hght + CSSPX(root, margintop) + CSSPX(root, marginbottom);
                    *width += root->layout.w + CSSPX(root, marginleft) + CSSPX(root, marginright);
                }
            }
            else if (root->parent->style.displayInner == DISPLAY_INNER_FLEX)
            {
                if (root->parent->style.flexDirection == 0)
                { // Row

                    root->layout.x = x + CSSPX(root, marginleft);
                    root->layout.y = y + CSSPX(root, margintop);

                    int availWidth = root->parent->layout.w - CSSPX(root->parent, paddingleft) - CSSPX(root->parent, paddingright);
                    int count = 0;
                    int i = 0;
                    TagNode *node = root->parent->child;
                    while (node)
                    {
                        if (node == root)
                            i = count;
                        if (CSS_NUMERIC(node, width))
                        {
                            availWidth -= CSSPX(node, width);
                        }
                        else
                            count++;
                        availWidth -= CSSPX(node->parent, gap);
                        ;
                        availWidth -= CSSPX(node, paddingright) + CSSPX(node, paddingleft) + CSSPX(node, marginleft) + CSSPX(node, marginright);
                        node = node->next;
                    }
                    if (CSS_NUMERIC(root, width))
                        root->layout.w = CSSPX(root, width) + CSSPX(root, paddingright) + CSSPX(root, paddingleft);
                    else
                        root->layout.w = (availWidth) / count + CSSPX(root, paddingright) + CSSPX(root, paddingleft);

                    double wdth = 0, hght = CSSPX(root, paddingtop) + CSSPX(root, paddingbottom);
                    if (root->child)
                        layout(root->child, root->layout.x + CSSPX(root, paddingleft), root->layout.y + CSSPX(root, paddingtop), &wdth, &hght);
                    hght += CSSPX(root, paddingtop) + CSSPX(root, paddingbottom);
                    if (CSS_NUMERIC(root, height))
                        hght = CSSPX(root, height) + CSSPX(root, paddingtop) + CSSPX(root, paddingbottom);
                    root->layout.h = hght;

                    double h = hght + CSSPX(root, margintop) + CSSPX(root, marginbottom);
                    if (h > *height)
                        *height = h;
                    *width += root->layout.w + CSSPX(root, marginleft) + CSSPX(root, marginright);
                }
                else
                { // Column
                    //     if (root->style.display == BLOCK || root->style.display == FLEX || root->style.display == GRID)
                    //     {
                    if (CSS_NUMERIC(root, width))
                        root->layout.w = CSSPX(root, width) + CSSPX(root, paddingright) + CSSPX(root, paddingleft);
                    else
                        root->layout.w = root->parent->layout.w - CSSPX(root->parent, paddingright) - CSSPX(root->parent, paddingleft) + CSSPX(root, paddingright) + CSSPX(root, paddingleft);
                    // }

                    root->layout.x = x + CSSPX(root, marginleft);
                    if (root->parent->style.alignItems == 2)
                    {
                        root->layout.x = x + root->parent->layout.w / 2 - root->layout.w / 2;
                    }
                    root->layout.y = y + CSSPX(root, margintop);

                    double wdth = 0, hght = CSSPX(root, paddingtop) + CSSPX(root, paddingbottom);
                    if (root->child)
                        layout(root->child, root->layout.x + CSSPX(root, paddingleft), root->layout.y + CSSPX(root, paddingtop), &wdth, &hght);

                    if (!strcasecmp(root->name, "br"))
                    {
                        hght += 20;
                    }
                    hght += CSSPX(root, paddingtop) + CSSPX(root, paddingbottom);
                    if (CSS_NUMERIC(root, height))
                        hght = CSSPX(root, height) + CSSPX(root, paddingtop) + CSSPX(root, paddingbottom);
                    root->layout.h = hght;
                    *height += hght + CSSPX(root, margintop) + CSSPX(root, marginbottom);
                    *width += root->layout.w + CSSPX(root, marginleft) + CSSPX(root, marginright);
                }
            }

            // if (root->style.displayOuter == DISPLAY_OUTER_BLOCK)
            // {
            // }
            // else if (root->style.displayOuter == DISPLAY_OUTER_INLINE)
            // {
            //     // if (CSSPX(root, width))
            //     //     root->layout.w = CSSPX(root, width) + CSSPX(root, paddingright) + CSSPX(root, paddingleft);
            //     // else
            //     //     root->layout.w = root->parent->layout.w - CSSPX(root->parent, paddingright) - CSSPX(root->parent, paddingleft) + CSSPX(root, paddingright) + CSSPX(root, paddingleft);
            //     // }

            //     root->layout.x = x + CSSPX(root, marginleft);
            //     root->layout.y = y + CSSPX(root, margintop);
            //     if (root->parent->style.alignItems == 2)
            //     {
            //         root->layout.x = x + root->parent->layout.w / 2 - root->layout.w / 2;
            //     }

            //     double wdth = CSSPX(root, paddingleft) + CSSPX(root, paddingright), hght = CSSPX(root, paddingtop) + CSSPX(root, paddingbottom);
            //     if (root->child)
            //         layout(root->child, root->layout.x + CSSPX(root, paddingleft), root->layout.y + CSSPX(root, paddingtop), &wdth, &hght);

            //     // hght += CSSPX(root, paddingtop) + CSSPX(root, paddingbottom);
            //     if (CSSPX(root, height))
            //         hght = CSSPX(root, height) + CSSPX(root, paddingtop) + CSSPX(root, paddingbottom);
            //     root->layout.h = hght;

            //     if (CSSPX(root, width))
            //         wdth = CSSPX(root, width) + CSSPX(root, paddingleft) + CSSPX(root, paddingright);
            //     root->layout.w = wdth;
            //     *height += hght + CSSPX(root, margintop) + CSSPX(root, marginbottom);
            //     *width += root->layout.w + CSSPX(root, marginleft) + CSSPX(root, marginright);
            // }
        }
        else
        {
            root->layout.x = 0;
            root->layout.y = 0;
            root->layout.w = WINDOW_W;

            double wdth = 0, hght = 0;
            if (root->child)
                layout(root->child, root->layout.x, root->layout.y, &wdth, &hght);

            root->layout.h = hght;
            *height += hght + CSSPX(root, margintop) + CSSPX(root, marginbottom);
            *width += root->layout.w + CSSPX(root, marginleft) + CSSPX(root, marginright);
        }
    }

    if (CSS_NUMERIC(root, maxWidth) && root->layout.w > CSSPX(root, maxWidth))
        root->layout.w = CSSPX(root, maxWidth);
    SDL_Rect r = {root->layout.x, root->layout.y, root->layout.w, root->layout.h};
    root->layout.r = r;

    // *height += root->layout.h + CSSPX(root, margintop) + CSSPX(root, marginbottom);

    if (root->layout.y + root->layout.h > currentTab->MAXHEIGHT)
        currentTab->MAXHEIGHT = root->layout.y + root->layout.h;

    if (root->parent)
    {
        if (!root->next && root->parent->style.displayInner == DISPLAY_INNER_FLEX && root->parent->style.flexDirection == 0 && !root->parent->style.alignItems)
        {
            TagNode *node = root->parent->child;
            while (node)
            {
                if (!CSS_SPECIFIED(node, height))
                {
                    node->layout.h = *height;
                    node->layout.r.h = *height;
                }
                node = node->next;
            }
        }

        if (root->parent->style.displayInner == DISPLAY_INNER_FLEX)
        {
            if (root->parent->style.flexDirection == 0)
            {
                layout(root->next, r.x + r.w + CSSPX(root->parent, gap) + CSSPX(root, paddingright) + CSSPX(root, marginright), y, width, height);
            }
            else if (root->parent->style.flexDirection == 1)
            {
                layout(root->next, x, r.y + r.h + CSSPX(root->parent, gap) + CSSPX(root, paddingbottom) + CSSPX(root, marginbottom), width, height);
            }
        }
        if (root->parent->style.displayInner == DISPLAY_INNER_FLOW)
        {
            if (root->style.displayOuter == DISPLAY_OUTER_BLOCK)
            {
                layout(root->next, r.x - CSSPX(root, marginleft), r.y + r.h + CSSPX(root, marginbottom), width, height);
            }
            else if (root->style.displayOuter == DISPLAY_OUTER_INLINE || root->isText)
            {
                if (root->next && root->next->style.displayOuter == DISPLAY_OUTER_BLOCK)
                {
                    layout(root->next, x, r.y + r.h + CSSPX(root, marginbottom), width, height);
                }
                else
                    layout(root->next, r.x + r.w + CSSPX(root, marginright), r.y - CSSPX(root, margintop), width, height);
            }
        }
        // else
    }
    else
    {
        layout(root->next, x, r.y + r.h, width, height);
    }
}

LayoutNode *createLayoutTree(TagNode *root, LayoutNode *parent, int *hasParentChanged)
{
    if (!root)
    {
        return NULL;
    }

    LayoutNode *layout = NULL;
    LayoutNode *last = NULL;
    TagNode *tnode = root;
    int returnLayout = 1;

    while (tnode)
    {

        if (tnode->style.displayOuter == DISPLAY_OUTER_NONE)
        {
            tnode = tnode->next;
            continue;
        }

        LayoutNode *node = calloc(1, sizeof(LayoutNode));

        node->parent = parent;
        node->prev = last;
        node->tag = tnode;
        node->type = 0;

        if (tnode->isText)
        {
            if ((tnode->prev && tnode->prev->style.displayOuter == DISPLAY_OUTER_BLOCK) || (tnode->prev == NULL && tnode->parent && tnode->parent->style.displayOuter == DISPLAY_OUTER_BLOCK))
            {
                // printf("%s : %s :: %d - %d\n", tnode->name, tnode->parent->name, (tnode->prev && tnode->prev->style.displayOuter == DISPLAY_OUTER_BLOCK) , (!tnode->prev && tnode->parent && tnode->parent->style.displayOuter == DISPLAY_OUTER_BLOCK));
                // if(tnode->prev) printf("%s\n", tnode->prev->name);
                LayoutNode *aNode = calloc(1, sizeof(LayoutNode));
                aNode->child = node;
                aNode->parent = node->parent;
                aNode->lines = NULL;
                aNode->lastLine = NULL;
                node->parent = aNode;

                aNode->lastChild = node;
                aNode->next = NULL;

                aNode->prev = node->prev;
                node->prev = NULL;

                aNode->tag = NULL;
                aNode->type = 2;

                // if (last)
                //     last->next = aNode;

                if (aNode->parent)
                {
                    if (aNode->parent->lastChild)
                        aNode->parent->lastChild->next = aNode;
                    aNode->parent->lastChild = aNode;
                }

                parent = aNode;

                last = node;

                if (!layout)
                {
                    layout = aNode;
                }

                double wdth = 0, hght = 0;
                node->child = createLayoutTree(tnode->child, node, hasParentChanged);

                tnode = tnode->next;

                continue;
            }
            else
            {
                if (parent && parent->lastChild)
                    parent->lastChild->next = node;

                last = node;

                if (parent)
                {
                    parent->lastChild = node;
                }

                if (!layout)
                    layout = node;

                double wdth = 0, hght = 0;

                tnode = tnode->next;
                continue;
            }
        }

        if (tnode->style.displayOuter == DISPLAY_OUTER_BLOCK)
        {

            node->child = createLayoutTree(tnode->child, node, hasParentChanged);

            if ((tnode->prev && tnode->prev->isText) || (tnode->prev && tnode->prev->style.displayOuter == DISPLAY_OUTER_INLINE) || (parent && parent->type == 2) || (parent && parent->tag && parent->tag->style.displayOuter == DISPLAY_OUTER_INLINE))
            {
                if (!tnode->prev)
                {
                    returnLayout = 0;
                }

                *hasParentChanged = 1;

                while (parent && (parent->type == 2 || parent->tag->style.displayOuter == DISPLAY_OUTER_INLINE))
                {
                    parent = parent->parent;
                }

                node->parent = parent;

                if (parent)
                {
                    last = parent->lastChild;
                }
                else
                    last = NULL;
            }

            if (last)
            {
                last->next = node;
            }
            node->prev = last;
            last = node;

            if (!layout)
            {
                layout = node;
            }

            if (parent)
            {
                parent->lastChild = node;
            }

            tnode = tnode->next;
            continue;
        }

        else if (tnode->style.displayOuter == DISPLAY_OUTER_INLINE)
        {
            if (*hasParentChanged || (tnode->prev && !tnode->prev->isText && tnode->prev->style.displayOuter == DISPLAY_OUTER_BLOCK) || (tnode->prev == NULL && tnode->parent && tnode->parent->style.displayOuter == DISPLAY_OUTER_BLOCK))
            {
                // printf("%s : %s :: %d - %d\n", tnode->name, tnode->parent->name, (tnode->prev && tnode->prev->style.displayOuter == DISPLAY_OUTER_BLOCK) , (!tnode->prev && tnode->parent && tnode->parent->style.displayOuter == DISPLAY_OUTER_BLOCK));
                // if(tnode->prev) printf("%s\n", tnode->prev->name);

                if (*hasParentChanged == 1)
                {
                    while (parent && (parent->type == 2 || parent->tag->style.displayOuter == DISPLAY_OUTER_INLINE))
                    {
                        parent = parent->parent;
                    }

                    node->parent = parent;

                    if (parent)
                    {
                        last = parent->lastChild;
                    }
                    else
                        last = NULL;

                    *hasParentChanged = 0;
                }

                LayoutNode *aNode = calloc(1, sizeof(LayoutNode));
                aNode->child = node;
                aNode->parent = node->parent;
                aNode->lines = NULL;
                aNode->lastLine = NULL;
                node->parent = aNode;

                aNode->lastChild = node;
                aNode->next = NULL;

                aNode->prev = node->prev;
                node->prev = NULL;

                aNode->tag = NULL;
                aNode->type = 2;

                if (last)
                    last->next = aNode;

                if (aNode->parent)
                {
                    aNode->parent->lastChild = aNode;
                }

                parent = aNode;

                last = node;

                if (!layout)
                {
                    layout = aNode;
                }

                double wdth = 0, hght = 0;
                node->child = createLayoutTree(tnode->child, node, hasParentChanged);

                tnode = tnode->next;

                continue;
            }
            else
            {

                if (*hasParentChanged == 1)
                {

                    while (parent && (parent->type == 2 || parent->tag->style.displayOuter == DISPLAY_OUTER_INLINE))
                    {
                        parent = parent->parent;
                    }

                    node->parent = parent;

                    if (parent)
                    {
                        last = parent->lastChild;
                    }
                    else
                        last = NULL;

                    *hasParentChanged = 0;
                }

                if (last)
                    last->next = node;
                last = node;

                if (parent)
                {
                    parent->lastChild = node;
                }

                if (!layout)
                    layout = node;

                double wdth = 0, hght = 0;
                node->child = createLayoutTree(tnode->child, node, hasParentChanged);

                tnode = tnode->next;
                continue;
            }
        }

        tnode = tnode->next;
    }

    if (returnLayout)
        return layout;
    else
        return NULL;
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
            node->layout.x = offX + CSSPX(node->tag, marginleft);
            node->layout.y = offY + CSSPX(node->tag, margintop);

            double width = 0, height = 0;

            int ownFit = node->tag->style.fitContent;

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
                if (CSS_NUMERIC(node->tag, width))
                {
                    node->layout.w = CSSPX(node->tag, paddingleft) + CSSPX(node->tag, width) + CSSPX(node->tag, paddingright);
                }
                else
                {
                    if (node->parent)
                    {
                        // node->layout.w = CSSPX(node->tag, paddingleft) + node->parent->layout.w + CSSPX(node->tag, paddingright);
                        double avail = node->parent->layout.w - CSSPX(node->parent->tag, paddingleft) - CSSPX(node->parent->tag, paddingright) - CSSPX(node->tag, marginleft) - CSSPX(node->tag, marginright);
                        node->layout.w = avail; // treat padding as inside w (border-box), consistent with the rest
                    }
                    else
                        node->layout.w = WINDOW_W;
                }

                BFCLayout(node->child, node->layout.x + CSSPX(node->tag, paddingleft), node->layout.y + CSSPX(node->tag, paddingtop), &width, &height, 0, 0);
            }

            node->layout.h = CSSPX(node->tag, paddingtop) + height + CSSPX(node->tag, paddingbottom);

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
            node->layout.h = 0;
            node->lines = NULL;
            node->lastLine = NULL;

            node->layout.x = offX;
            node->layout.y = offY;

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

void IFCLayout(LayoutNode *root, LayoutNode *parent, double x, double y, double *w, double *h, int fitContent)
{
    if (!root)
        return;
    if (!parent)
        return;

    LayoutNode *node = root;
    // int offX = x;
    // int offY = y;
    while (node)
    {

        if (node->tag && node->tag->isText)
        {
            if (!node->tag->text)
            {
                TTF_Font *font;

                if (node->tag->style.fontweight.value >= 500)
                {
                    font = TTF_OpenFont("assets/Poppins/Poppins-Bold.ttf", CSSPX(node->tag, fontsize));
                }
                else if (node->tag->style.fontweight.value >= 400)
                {
                    font = TTF_OpenFont("assets/Poppins/Poppins-Medium.ttf", CSSPX(node->tag, fontsize));
                }
                else
                {
                    font = TTF_OpenFont("assets/Poppins/Poppins-Regular.ttf", CSSPX(node->tag, fontsize));
                }

                node->tag->text = parseText(node->tag->content, font, node->tag->style.color);
            }

            LineNode *line = parent->lastLine;
            Text *word = node->tag->text;

            if (word)
            {

                if (!line)
                {
                    LineNode *l = calloc(sizeof(LineNode), 1);
                    parent->lines = l;
                    parent->lastLine = l;
                    line = l;
                    line->height = word->height;
                    parent->layout.h += line->height;
                }

                if (!fitContent && (line->width + 8.0 + word->width > parent->layout.w))
                {
                    if (line->lastWord)
                        line->lastWord->next = NULL;
                    LineNode *l = calloc(sizeof(LineNode), 1);
                    parent->lastLine = l;
                    line->next = l;
                    line = l;
                    line->height = word->height;
                    parent->layout.h += line->height;
                    // printf("\n");
                }
                // else
                // {
                //     // if (line->lastWord)
                //     //     line->lastWord->next = word;
                // }

                // *w += word->width;
                if (line->height < word->height)
                {
                    if (line->text)
                    {
                        parent->layout.h = parent->layout.h - line->height + word->height;

                        Text *t = line->text;
                        while (t)
                        {
                            t->layout.y = parent->layout.y + parent->layout.h - t->height;
                            t = t->next;
                        }
                        line->height = word->height;
                    }
                }
            }

            while (word)
            {
                Text *next = word->next;
                word->layout.w = word->width;
                word->layout.h = word->height;

                if (!fitContent && (line->width + 8.0 + word->width > parent->layout.w))
                {
                    if (line->lastWord)
                        line->lastWord->next = NULL;
                    LineNode *l = calloc(sizeof(LineNode), 1);
                    parent->lastLine = l;
                    line->next = l;
                    line = l;
                    line->height = word->height;
                    parent->layout.h += line->height;
                    // printf("\n");
                }
                else
                {
                    if (line->lastWord)
                        line->lastWord->next = word;
                }

                if (line->text)
                {
                    word->layout.x = parent->layout.x + line->width + 8;
                    line->width += 8 + word->width;
                    *w += word->width + 8.0;
                }
                else
                {
                    word->layout.x = parent->layout.x;
                    line->width += word->width;
                    *w += word->width;

                    line->text = word;
                    line->lastWord = word;
                }

                word->layout.y = parent->layout.y + parent->layout.h - word->height;

                line->lastWord = word;

                // printf("%s [%.1f %.1f] ", word->content, word->layout.x, word->layout.y + word->height);
                word = next;
            }
        }
        else
        {
            IFCLayout(node->child, parent, x, y, w, h, fitContent);
        }

        node = node->next;
    }
}

void FlexLayout(LayoutNode *root, double x, double y, double *w, double *h)
{
    if (!root)
        return;
    if (!root->parent)
        return;

    int offX = x + CSSPX(root->tag, marginleft) + CSSPX(root->tag, paddingleft);
    int offY = y + CSSPX(root->tag, margintop) + CSSPX(root->tag, paddingtop);

    int flexDirection = root->tag->style.flexDirection;
    int flexWrap = root->tag->style.flexWrap;

    root->layout.x = x + CSSPX(root->tag, marginleft);
    root->layout.y = y + CSSPX(root->tag, margintop);
    if (CSS_NUMERIC(root->tag, width))
        root->layout.w = CSSPX(root->tag, width) + CSSPX(root->tag, paddingleft) + CSSPX(root->tag, paddingright);
    else
        root->layout.w = root->parent->layout.w - CSSPX(root->parent->tag, paddingleft) - CSSPX(root->parent->tag, paddingright) + CSSPX(root->tag, paddingleft) + CSSPX(root->tag, paddingright);

    if (!flexDirection || 1 /* Temporary */)
    {
        if (!flexWrap || 1 /* Temporary */)
        {

            LayoutNode *node = root->child;

            double totalWidth = 0.0;
            while (node)
            {

                if (CSS_NUMERIC(node->tag, width))
                {
                    node->layout.w = CSSPX(node->tag, width) + CSSPX(node->tag, paddingleft) + CSSPX(node->tag, paddingright) + CSSPX(node->tag, marginleft) + CSSPX(node->tag, marginright);
                }
                else
                {
                    double wdth, hght;
                    BFCLayout(node, node->layout.x, node->layout.y, &wdth, &hght, 1, 1);
                    // node->layout.w = root->layout.w - CSSPX(root->tag, paddingleft) - CSSPX(root->tag, paddingright) - CSSPX(node->tag, marginleft) - CSSPX(node->tag, marginright);
                    totalWidth += node->layout.w + CSSPX(node->tag, marginleft) + CSSPX(node->tag, marginright);
                }

                if (node->next)
                {
                    totalWidth += CSSPX(root->tag, gap);
                }
                node = node->next;
            }

            double availWidth = root->layout.w - CSSPX(root->tag, paddingleft) - CSSPX(root->tag, paddingright);

            if (totalWidth > availWidth)
            {
                double scale = availWidth / totalWidth;

                node = root->child;
                while (node)
                {
                    node->tag->style.width.value *= scale;
                    node->tag->style.width.unit = CSS_PX;
                    node = node->next;
                }
            }

            node = root->child;

            while (node)
            {
                double wdth, hght;
                BFCLayout(node, node->layout.x + offX + CSSPX(node->tag, marginleft), node->layout.y + offY + CSSPX(node->tag, margintop), &wdth, &hght, 0, 1);

                offX += node->tag->style.width.value + CSSPX(node->tag, marginleft) + CSSPX(node->tag, marginright);
                if (node->next)
                    offX += CSSPX(root->tag, gap);
                node = node->next;
            }
        }
        else
        {
        }
    }
    else
    {
    }
}

void printLayoutTree(LayoutNode *root, int off)
{
    if (!root)
        return;
    int i = 0;
    while (i < off)
    {
        printf("  ");
        i++;
    }
    if (root->type == 2)
    {
        printf("<Anonymous Tag %.1f %.1f %.1f %.1f>\n", root->layout.x, root->layout.y, root->layout.w, root->layout.h);
        LineNode *line = root->lines;
        while (line)
        {
            Text *word = line->text;
            while (word)
            {
                printf(" %s", word->content);

                word = word->next;
            }

            printf("\n");

            line = line->next;
        }
    }
    else if (root->tag && root->tag->name)
        printf("%s <%.1f %.1f %.1f %.1f>", root->tag->name, root->layout.x, root->layout.y, root->layout.w, root->layout.h);
    else if (root->tag && root->tag->isText)
    {
        printf("<Text: %.*s>", 10, root->tag->content);
    }
    else
        printf("<NULL>");
    printf("\n");
    // if (root->type != 2)
    printLayoutTree(root->child, off + 1);
    printLayoutTree(root->next, off);
}

void flexLayout(TagNode *root, double x, double y, int *width, int *height)
{
    if (root->parent->style.flexDirection == 0)
    { // Row

        root->layout.x = x + CSSPX(root, marginleft);
        root->layout.y = y + CSSPX(root, margintop);

        int availWidth = root->parent->layout.w - CSSPX(root->parent, paddingleft) - CSSPX(root->parent, paddingright);
        int count = 0;
        int i = 0;
        TagNode *node = root->parent->child;
        while (node)
        {
            if (node == root)
                i = count;
            if (CSS_NUMERIC(node, width))
            {
                availWidth -= CSSPX(node, width);
            }
            else
                count++;
            availWidth -= CSSPX(node->parent, gap);
            availWidth -= CSSPX(node, paddingright) + CSSPX(node, paddingleft) + CSSPX(node, marginleft) + CSSPX(node, marginright);
            node = node->next;
        }
        if (CSS_NUMERIC(root, width))
            root->layout.w = CSSPX(root, width) + CSSPX(root, paddingright) + CSSPX(root, paddingleft);
        else
            root->layout.w = (availWidth) / count + CSSPX(root, paddingright) + CSSPX(root, paddingleft);

        double wdth = 0, hght = CSSPX(root, paddingtop) + CSSPX(root, paddingbottom);
        if (root->child)
            layout(root->child, root->layout.x + CSSPX(root, paddingleft), root->layout.y + CSSPX(root, paddingtop), &wdth, &hght);
        hght += CSSPX(root, paddingtop) + CSSPX(root, paddingbottom);
        if (CSS_NUMERIC(root, height))
            hght = CSSPX(root, height) + CSSPX(root, paddingtop) + CSSPX(root, paddingbottom);
        root->layout.h = hght;

        double h = hght + CSSPX(root, margintop) + CSSPX(root, marginbottom);
        if (h > *height)
            *height = h;
        *width += root->layout.w + CSSPX(root, marginleft) + CSSPX(root, marginright);
    }
    else
    { // Column
        //     if (root->style.display == BLOCK || root->style.display == FLEX || root->style.display == GRID)
        //     {
        if (CSS_NUMERIC(root, width))
            root->layout.w = CSSPX(root, width) + CSSPX(root, paddingright) + CSSPX(root, paddingleft);
        else
            root->layout.w = root->parent->layout.w - CSSPX(root->parent, paddingright) - CSSPX(root->parent, paddingleft) + CSSPX(root, paddingright) + CSSPX(root, paddingleft);
        // }

        root->layout.x = x + CSSPX(root, marginleft);
        if (root->parent->style.alignItems == 2)
        {
            root->layout.x = x + root->parent->layout.w / 2 - root->layout.w / 2;
        }
        root->layout.y = y + CSSPX(root, margintop);

        double wdth = 0, hght = CSSPX(root, paddingtop) + CSSPX(root, paddingbottom);
        if (root->child)
            layout(root->child, root->layout.x + CSSPX(root, paddingleft), root->layout.y + CSSPX(root, paddingtop), &wdth, &hght);

        if (!strcasecmp(root->name, "br"))
        {
            hght += 20;
        }
        hght += CSSPX(root, paddingtop) + CSSPX(root, paddingbottom);
        if (CSS_NUMERIC(root, height))
            hght = CSSPX(root, height) + CSSPX(root, paddingtop) + CSSPX(root, paddingbottom);
        root->layout.h = hght;
        *height += hght + CSSPX(root, margintop) + CSSPX(root, marginbottom);
        *width += root->layout.w + CSSPX(root, marginleft) + CSSPX(root, marginright);
    }
}

Text *parseText(char *content, TTF_Font *font, SDL_Color fg)
{
    int i = 0;
    size_t len = strlen(content);

    Text *text = NULL;
    Text *tail = NULL;
    int wordlen = 0;
    int maxlen = 4;
    char *currentWord = malloc(maxlen);
    currentWord[0] = '\0';

    while (i <= len)
    {
        if (content[i] == ' ' || content[i] == '\0')
        {
            if (wordlen > 0)
            {
                currentWord[wordlen] = '\0';

                SDL_Surface *s = TTF_RenderText_Blended(font, currentWord, fg);
                // SDL_Texture *t = SDL_CreateTextureFromSurface(renderer, s);

                Text *node = (Text *)malloc(sizeof(Text));

                node->content = SDL_strdup(currentWord);
                if (s)
                {
                    node->width = s->w;
                    node->height = s->h;
                }
                else
                {
                    node->width = 0;
                    node->height = 0;
                }

                node->s = s;
                node->t = NULL;
                node->next = NULL;

                if (!text)
                {
                    text = node;
                }
                else
                {
                    tail->next = node;
                }

                tail = node;
            }

            wordlen = 0;
            i++;
            continue;
        }

        if (wordlen >= maxlen - 1)
        {
            maxlen *= 2;
            char *txt = realloc(currentWord, maxlen);
            currentWord = txt;
        }

        currentWord[wordlen++] = content[i];
        i++;
    }
    free(currentWord);
    return text;
}

void renderDOM(Tab *tab)
{
    if (!tab->DOM)
        return;

    tab->hoveredElement = NULL;
    renderTag(tab->DOM, tab);

    if (!tab->hoveredElement)
        return;

    // TagNode *elm = tab->hoveredElement;
    // SDL_Rect r = elm->layout.r;
    // r.y -= tab->scrollY - 2 * BORDER_HEIGHT;

    // SDL_SetRenderDrawColor(renderer, rand() % 255, rand() % 255, rand() % 255, 255);
    // SDL_RenderDrawRect(renderer, &r);
}

void renderTag(TagNode *tag, Tab *tab)
{
    if (!tag)
        return;

    TagNode *ptr = tag;
    if ((*tab).MAXHEIGHT > WINDOW_H)
    {
        if (tab->scrollY + WINDOW_H - 2 * BORDER_HEIGHT > (*tab).MAXHEIGHT)
            tab->scrollY = (*tab).MAXHEIGHT - WINDOW_H + 2 * BORDER_HEIGHT;
    }
    else
    {
        tab->scrollY = 0;
    }

    while (ptr)
    {
        if (ptr->name && !strcmp(ptr->name, "style"))
        {
            ptr = ptr->next;
            continue;
        }

        if (ptr->name && !strcmp(ptr->name, "head"))
        {
            ptr = ptr->next;
            continue;
        }

        if (ptr->name && (!strcmp(ptr->name, "script") || !strcmp(ptr->name, "style")))
        {
            ptr = ptr->next;
            continue;
        }

        if (!ptr->isText)
        {

            // SDL_SetRenderDrawColor(renderer, 120, 200, 100, 255);
            SDL_SetRenderDrawColor(renderer, ptr->style.background.r, ptr->style.background.g, ptr->style.background.b, ptr->style.background.a);
            SDL_Rect r = ptr->layout.r;

            r.y -= tab->scrollY - 2 * BORDER_HEIGHT;

            if (r.x + r.w < 0 || r.x > WINDOW_W || r.y > WINDOW_H || r.y + r.h < 0)
            {
                ptr = ptr->next;
                continue;
            }

            if (MouseInitialized && MouseX > r.x && MouseX < r.x + r.w && MouseY > r.y && MouseY < r.y + r.h)
            {
                // tab->hoveredElement = ptr;
            }

            SDL_RenderFillRect(renderer, &r);

            SDL_SetRenderDrawColor(renderer, 100, 100, 100, 100);

            if (CSSPX(ptr, border))
            {
                SDL_RenderDrawRect(renderer, &r);
            }
            if (CSSPX(ptr, bordertop))
            {
                SDL_RenderDrawLine(renderer, r.x, r.y, r.x + r.w, r.y);
            }
            if (CSSPX(ptr, borderright))
            {
                SDL_RenderDrawLine(renderer, r.x + r.w - 1, r.y, r.x + r.w - 1, r.y + r.h);
            }
            if (CSSPX(ptr, borderbottom))
            {
                SDL_RenderDrawLine(renderer, r.x, r.y + r.h, r.x + r.w, r.y + r.h);
            }
            if (CSSPX(ptr, borderleft))
            {
                SDL_RenderDrawLine(renderer, r.x, r.y, r.x, r.y + r.h);
            }

            // printf("%s:: %f %f %f %f -- %d %d %d\n", ptr->name, ptr->layout.x, ptr->layout.y, ptr->layout.w, ptr->layout.h, ptr->style.background.r, ptr->style.background.g, ptr->style.background.b);
        }
        else
        {
            Text *node = ptr->text;
            int x = 0;
            int y = 0;

            while (node)
            {
                // printf("%d %d - ", node->width, node->height);
                SDL_Rect r = ptr->layout.r;
                if (x + node->width >= ptr->layout.w)
                {
                    x = 0;
                    if (CSS_SPECIFIED(ptr, lineheight))
                        y += CSSPX(ptr, lineheight);
                    else
                        y += ptr->text->height;
                }
                r.x += x;
                r.y -= tab->scrollY - y - 2 * BORDER_HEIGHT;
                r.w = node->width;
                r.h = node->height;

                if (ptr->parent)
                {
                    r.x += CSSPX(ptr->parent, paddingleft);
                    r.y += CSSPX(ptr->parent, paddingtop);
                }

                if (!node->t)
                {
                    node->t = SDL_CreateTextureFromSurface(renderer, node->s);
                    SDL_FreeSurface(node->s);
                }

                if (node->t)
                    SDL_RenderCopy(renderer, node->t, NULL, &r);

                x += node->width + 8;
                node = node->next;
            }

            // printf("\n");
        }

        if (ptr->child)
        {
            renderTag(ptr->child, tab);
        }
        ptr = ptr->next;
    }
}

void renderLayout(LayoutNode *root, Tab *tab)
{
    if (!root)
        return;

    if ((*tab).MAXHEIGHT > WINDOW_H)
    {
        if (tab->scrollY + WINDOW_H - 2 * BORDER_HEIGHT > (*tab).MAXHEIGHT)
            tab->scrollY = (*tab).MAXHEIGHT - WINDOW_H + 2 * BORDER_HEIGHT;
    }
    else
    {
        tab->scrollY = 0;
    }

    LayoutNode *ptr = root;

    while (ptr)
    {

        if (ptr->type == 2)
        {
            LineNode *line = ptr->lines;

            while (line)
            {
                Text *word = line->text;

                while (word)
                {
                    if (!word->s)
                    {
                        word = word->next;
                        continue;
                    }

                    if (!word->t)
                    {
                        word->t = SDL_CreateTextureFromSurface(renderer, word->s);
                        SDL_FreeSurface(word->s);
                        word->layout.r.x = word->layout.x;
                        word->layout.r.y = word->layout.y;
                        word->layout.r.w = word->layout.w;
                        word->layout.r.h = word->layout.h;
                    }
                    // printf("%s <%.1f %.1f> ", word->content, word->layout.x, word->layout.y);
                    if (word->t)
                    {
                        SDL_Rect r = word->layout.r;

                        r.y -= tab->scrollY - 2 * BORDER_HEIGHT;

                        if (r.x + r.w < 0 || r.x > WINDOW_W || r.y > WINDOW_H || r.y + r.h < 0)
                        {
                            word = word->next;
                            continue;
                        }

                        SDL_RenderCopy(renderer, word->t, NULL, &r);
                    }

                    word = word->next;
                }
                // printf("\n");

                line = line->next;
            }
            // printf("\n");
        }
        else
        {
            SDL_Rect r = ptr->layout.r;

            r.y -= tab->scrollY - 2 * BORDER_HEIGHT;

            if (r.x + r.w < 0 || r.x > WINDOW_W || r.y > WINDOW_H || r.y + r.h < 0)
            {
                ptr = ptr->next;
                continue;
            }

            if (MouseInitialized && MouseX > r.x && MouseX < r.x + r.w && MouseY > r.y && MouseY < r.y + r.h)
            {
                tab->hoveredElement = ptr;
            }

            SDL_SetRenderDrawColor(renderer, ptr->tag->style.background.r, ptr->tag->style.background.g, ptr->tag->style.background.b, ptr->tag->style.background.a);

            SDL_RenderFillRect(renderer, &r);

            SDL_SetRenderDrawColor(renderer, 100, 100, 100, 100);

            if (CSSPX(ptr->tag, border))
            {
                SDL_RenderDrawRect(renderer, &r);
            }
            if (CSSPX(ptr->tag, bordertop))
            {
                SDL_RenderDrawLine(renderer, r.x, r.y, r.x + r.w, r.y);
            }
            if (CSSPX(ptr->tag, borderright))
            {
                SDL_RenderDrawLine(renderer, r.x + r.w - 1, r.y, r.x + r.w - 1, r.y + r.h);
            }
            if (CSSPX(ptr->tag, borderbottom))
            {
                SDL_RenderDrawLine(renderer, r.x, r.y + r.h, r.x + r.w, r.y + r.h);
            }
            if (CSSPX(ptr->tag, borderleft))
            {
                SDL_RenderDrawLine(renderer, r.x, r.y, r.x, r.y + r.h);
            }
        }

        if (ptr->child)
        {
            renderLayout(ptr->child, tab);
        }

        ptr = ptr->next;
    }
}

int isStyle(char *s, int ind)
{
    if (s[ind] == 's' && s[ind + 1] == 't' && s[ind + 2] == 'y' && s[ind + 3] == 'l' && s[ind + 4] == 'e' && s[ind + 5] == '=' && s[ind + 6] == '"')
        return 1;
    else
        return 0;
}
