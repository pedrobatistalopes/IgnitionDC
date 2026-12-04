#ifndef IGN_LANGUAGE_H
#define IGN_LANGUAGE_H

enum { LANGUAGE_BRAZIL = 4 };

/* The Brazilian build reuses the Swedish slot, with English source text
 * for the Portuguese dictionary. Keep the actual slot in the profile. */
static inline int language_text_source(int language)
{
#ifdef IGN_DC_PTBR
    if (language == LANGUAGE_BRAZIL)
        return 0;
#endif
    return language;
}

#endif
