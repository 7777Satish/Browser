#ifndef HTML_FORMATTING_H
#define HTML_FORMATTING_H

#include "HTML/parser.h"

double tagLengthPx(const TagNode *tag, CSSLength length, const char *property);
int cssLengthHasNumericValue(CSSLength length);
void IFCLayout(LayoutNode *root, LayoutNode *parent, double x, double y, double *w, double *h, int fitContent);
void FlexLayout(LayoutNode *root, double x, double y, double *w, double *h, int fitContent);

#define CSSPX(tag, property) tagLengthPx((tag), (tag)->style.property, #property)
#define CSS_SPECIFIED(tag, property) (!cssLengthIsAuto((tag)->style.property))
#define CSS_NUMERIC(tag, property) (cssLengthHasNumericValue((tag)->style.property))

#endif
