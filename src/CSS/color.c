#include "CSS/parser.h"

#include <ctype.h>

static int letterToIntColor(char value);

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

}

static void parseHex(char *str, int start, int end, int *r, int *g, int *b, int *a)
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

static int letterToIntColor(char v)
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
