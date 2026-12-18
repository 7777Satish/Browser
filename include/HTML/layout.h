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
    struct Text* next;
} Text;

typedef struct PositionedWord
{
    Text *word;
    Layout layout;
    struct PositionedWord *next;
} PositionedWord;

typedef struct LineNode
{
    PositionedWord* text;
    PositionedWord* lastWord;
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
    struct LayoutNode* nextAllocation;
} LayoutNode;

void buildLayout(Tab *tab);
void freeLayout(LayoutNode *nodes);
void clearLayoutLines(LayoutNode *node);
void BFCLayout(LayoutNode *root, double x, double y, double *w, double *h, int fitContent, int onlyOne);
void printLayoutTree(LayoutNode* root, int off);
void freeText(Text *text);
void renderLayout(LayoutNode *root, Tab *tab);

#endif
