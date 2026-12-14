#ifndef CSS_PARSER_H
#define CSS_PARSER_H

#include "CSS/utils.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL2_gfxPrimitives.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>

typedef enum {
    DISPLAY_OUTER_BLOCK,
    DISPLAY_OUTER_INLINE,
    DISPLAY_OUTER_RUN_IN,
    DISPLAY_OUTER_NONE
} DisplayOuter;

typedef enum {
    DISPLAY_INNER_FLOW,
    DISPLAY_INNER_FLOW_ROOT,
    DISPLAY_INNER_FLEX,
    DISPLAY_INNER_GRID,
    DISPLAY_INNER_TABLE,
    DISPLAY_INNER_RUBY
} DisplayInner;

typedef enum {
    CSS_AUTO,
    CSS_PX,
    CSS_PERCENT,
    CSS_VW,
    CSS_VH,
    CSS_EM,
    CSS_REM,
    CSS_PT,
    CSS_FIT_CONTENT,
    CSS_MIN_CONTENT,
    CSS_MAX_CONTENT
} CSSUnit;

typedef struct CSSLength{
    double value;
    CSSUnit unit;
} CSSLength;

static inline CSSLength makeCSSLength(double value, CSSUnit unit)
{
    return (CSSLength){value, unit};
}

static inline int cssLengthIsAuto(CSSLength length)
{
    return length.unit == CSS_AUTO;
}

static inline double cssLengthToPixels(CSSLength length, double percentageBasis,
                                       double viewportWidth, double viewportHeight,
                                       double fontSize, double rootFontSize)
{
    switch (length.unit)
    {
    case CSS_PX:
        return length.value;
    case CSS_PERCENT:
        return percentageBasis * length.value / 100.0;
    case CSS_VW:
        return viewportWidth * length.value / 100.0;
    case CSS_VH:
        return viewportHeight * length.value / 100.0;
    case CSS_EM:
        return fontSize * length.value;
    case CSS_REM:
        return rootFontSize * length.value;
    case CSS_PT:
        return length.value * 96.0 / 72.0;
    case CSS_AUTO:
    case CSS_FIT_CONTENT:
    case CSS_MIN_CONTENT:
    case CSS_MAX_CONTENT:
        return 0;
    }
    return 0;
}

typedef struct Styles
{
    SDL_Color background;
    SDL_Color color;
    CSSLength margin;
    CSSLength marginleft;
    CSSLength marginright;
    CSSLength margintop;
    CSSLength marginbottom;
    CSSLength padding;
    CSSLength paddingleft;
    CSSLength paddingright;
    CSSLength paddingtop;
    CSSLength paddingbottom;
    CSSLength width;
    CSSLength height;
    CSSLength maxWidth;
    CSSLength maxHeight;
    int fitContent;
    CSSLength fontsize;
    CSSLength fontweight;
    CSSLength lineheight;
    CSSLength textalign;
    CSSLength borderRadius;
    CSSLength border;
    CSSLength bordertop;
    CSSLength borderbottom;
    CSSLength borderleft;
    CSSLength borderright;
    int zindex;
    DisplayOuter displayOuter;
    DisplayInner displayInner;
    CSSLength gap;
    int flexDirection;
    int flexWrap;
    int alignItems;
    char* fontfamily;
    char* position;
} Styles;

typedef struct TagNode TagNode;

typedef struct StyleNode{
    TagNode* node;
    struct StyleNode* next;
} StyleNode;

typedef struct CSSBlockNode CSSBlockNode;
typedef struct Tab Tab;

void parseCSS(TagNode *DOM);
void parseStyle(TagNode *tag);
int parseInt(char *str, int start, int end);
void parseColor(char *str, int start, int end, int *r, int *g, int *b, int *a);
void parseRGB(char *str, int start, int end, int *r, int *g, int *b);
CSSBlockNode *parseFromStyle(const char *source);
void applyCSOMtoDOM(TagNode *DOM, CSSBlockNode *CSOM);
CSSBlockNode *insertToCSS(CSSBlockNode *final, CSSBlockNode *current);
CSSBlockNode *parseFromStyle(const char *source);

#endif