#include "HTML/formatting.h"

static Text *parseText(char *content, TTF_Font *font, SDL_Color fg)
{
    int i = 0;
    size_t len = strlen(content);

    Text *text = NULL;
    Text *tail = NULL;
    int wordlen = 0;
    int maxlen = 4;
    char *currentWord = malloc(maxlen);
    if (!currentWord)
        return NULL;
    currentWord[0] = '\0';

    while (i <= len)
    {
        if (content[i] == ' ' || content[i] == '\0')
        {
            if (wordlen > 0)
            {
                currentWord[wordlen] = '\0';

                SDL_Surface *s = TTF_RenderUTF8_Blended(font, currentWord, fg);

                Text *node = malloc(sizeof(*node));
                if (!node)
                {
                    SDL_FreeSurface(s);
                    break;
                }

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
            if (!txt)
                break;
            currentWord = txt;
        }

        currentWord[wordlen++] = content[i];
        i++;
    }
    free(currentWord);
    return text;
}

void freeText(Text *text)
{
    while (text)
    {
        Text *next = text->next;
        SDL_FreeSurface(text->s);
        SDL_DestroyTexture(text->t);
        SDL_free(text->content);
        free(text);
        text = next;
    }
}

void clearLayoutLines(LayoutNode *node)
{
    while (node->lines)
    {
        LineNode *line = node->lines;
        node->lines = line->next;
        while (line->text)
        {
            PositionedWord *word = line->text;
            line->text = word->next;
            free(word);
        }
        free(line);
    }
    node->lastLine = NULL;
}

static void loadText(TagNode *tag)
{
    TTF_Font *font;

    if (tag->style.fontweight.value >= 500)
    {
        font = TTF_OpenFont("assets/Poppins/Poppins-Bold.ttf", CSSPX(tag, fontsize));
    }
    else if (tag->style.fontweight.value >= 400)
    {
        font = TTF_OpenFont("assets/Poppins/Poppins-Medium.ttf", CSSPX(tag, fontsize));
    }
    else
    {
        font = TTF_OpenFont("assets/Poppins/Poppins-Regular.ttf", CSSPX(tag, fontsize));
    }

    if (font)
    {
        tag->text = parseText(tag->content, font, tag->style.color);
        TTF_CloseFont(font);
    }
}

static void layoutText(TagNode *tag, LayoutNode *parent, double *w, int fitContent)
{
    if (!tag->text)
        loadText(tag);

    LineNode *line = parent->lastLine;
    Text *word = tag->text;

    if (word)
    {

        if (!line)
        {
            LineNode *l = calloc(1, sizeof(*l));
            if (!l)
                return;
            parent->lines = l;
            parent->lastLine = l;
            line = l;
            line->height = word->height;
            parent->layout.h += line->height;
        }

        if (!(!fitContent && (line->width + 8.0 + word->width > parent->layout.w)) && line->height < word->height)
        {
            if (line->text)
            {
                parent->layout.h = parent->layout.h - line->height + word->height;

                PositionedWord *t = line->text;
                while (t)
                {
                    t->layout.y = parent->layout.y + parent->layout.h - t->word->height;
                    t = t->next;
                }
                line->height = word->height;
            }
        }
    }

    while (word)
    {
        Text *next = word->next;

        PositionedWord *wd = calloc(1, sizeof(*wd));
        if (!wd)
            return;

        wd->word = word;
        wd->layout.w = word->width;
        wd->layout.h = word->height;

        if (!fitContent && (line->width + 8.0 + word->width > parent->layout.w))
        {
            if (line->lastWord)
                line->lastWord->next = NULL;
            LineNode *l = calloc(1, sizeof(*l));
            if (!l)
            {
                free(wd);
                return;
            }
            parent->lastLine = l;
            line->next = l;
            line = l;
            line->height = word->height;
            parent->layout.h += line->height;
        }
        else
        {
            if (line->lastWord)
                line->lastWord->next = wd;
        }

        if (line->text)
        {
            wd->layout.x = parent->layout.x + line->width + 8;
            line->width += 8 + word->width;
            *w += word->width + 8.0;
        }
        else
        {
            wd->layout.x = parent->layout.x;
            line->width += word->width;
            *w += word->width;

            line->text = wd;
            line->lastWord = wd;
        }

        wd->layout.y = parent->layout.y + parent->layout.h - word->height;

        line->lastWord = wd;

        word = next;
    }
}

void IFCLayout(LayoutNode *root, LayoutNode *parent, double x, double y, double *w, double *h, int fitContent)
{
    if (!root)
        return;
    if (!parent)
        return;

    LayoutNode *node = root;

    while (node)
    {

        if (node->tag && node->tag->isText)
        {

            layoutText(node->tag, parent, w, fitContent);
        }
        else
        {
            IFCLayout(node->child, parent, x, y, w, h, fitContent);
        }

        node = node->next;
    }
}
