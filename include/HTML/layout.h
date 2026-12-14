#ifndef HTML_LAYOUT_H
#define HTML_LAYOUT_H

#include <SDL2/SDL.h>
#include <SDL2/SDL2_gfxPrimitives.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>

typedef struct Tab Tab;
typedef struct TagNode TagNode;

typedef struct{
    double x;
    double y;
    double w;
    double h;
    SDL_Rect r;
} Layout;

typedef struct Text{
    SDL_Surface* s;
    SDL_Texture* t;
    char* content;
    int width;
    int height;
    Layout layout;
    struct Text* next;
} Text;

typedef struct LineNode
{
    Text* text;
    Text* lastWord;
    struct LineNode* next;
    struct LineNode* prev;
    int width;
    int height;
    int contentwidth;
    int contentheight;
} LineNode;

typedef struct LayoutNode{
    Layout layout;
    TagNode* tag;
    int type;
    struct LineNode* lines;
    struct LineNode* lastLine;
    struct LayoutNode* next;
    struct LayoutNode* prev;
    struct LayoutNode* parent;
    struct LayoutNode* child;
    struct LayoutNode* lastChild;
} LayoutNode;

LayoutNode *createLayoutTree(TagNode *root, LayoutNode *parent, int *hasParentChanged);
void BFCLayout(LayoutNode *root, double x, double y, double *w, double *h, int fitContent, int onlyOne);
void layout(TagNode *root, double x, double y, double *width, double *height);
void printLayoutTree(LayoutNode* root, int off);
Text *parseText(char *content, TTF_Font *font, SDL_Color fg);
void renderDOM(Tab *tab);
void renderTag(TagNode *tag, Tab *tab);
void renderLayout(LayoutNode *root, Tab *tab);

#endif