#include "../internal.h"

/*
 * Will actually change the chars in the source buffer
 * Use with caution!
 */
StrOpErr
str_override_char(str text, char target, char replacement, int replaceCount)
{
    if (text.is_static || text.is_slice) return STRE_NOT_MODIFYABLE;
    if (replaceCount == 0) return STRE_OK;

    char* textSrc = (char*)text.chars;
    bool restrictRepl = replaceCount < 0 ? false : true;

    int counted = 0;
    for (int i = 0; i < text.len; i++)
    {
        if (restrictRepl && counted >= replaceCount) break;

        if (textSrc[i] == target)
        {
            textSrc[i] = replacement;
            counted++;
        }
    }

    return STRE_OK;
}

/*
 * Will actually copy all parts of the string, and create a new string with
 * the replacements in them
 */
str str_replace_char_n(
    StrPoolOptions opt, str text, char target, str replacement, int n)
{
    if (n == 0) return text;
    bool restrictRepl = n < 0 ? false : true;

    char* mem = pool_use(opt, 0);
    int len = 0;

    int counted = 0;
    int sectionStart = 0;
    for (int i = 0; i < text.len; i++)
    {
        if (restrictRepl && counted >= n) break;

        if (text.chars[i] == target)
        {
            int srcSecLen = i - sectionStart;
            int totalSecLen = srcSecLen + replacement.len;
            char* sectionMem = pool_use(opt, totalSecLen);
            memcpy(sectionMem, &text.chars[sectionStart], srcSecLen);
            memcpy(sectionMem + srcSecLen, replacement.chars, replacement.len);

            // next section starts after the char we just replaced
            // char is skipped
            sectionStart = i + 1;
            counted++;
            len += totalSecLen;
        }
    }

    // we need to add in the last section, form the last replacement to
    // the end of the source string
    int endSectionLen = text.len - sectionStart;
    len += endSectionLen;

    if (endSectionLen > 0)
    {
        char* endSecMem = pool_use(opt, endSectionLen);
        memcpy(endSecMem, &text.chars[sectionStart], endSectionLen);
    }

    len += finalize_str(opt, mem, len);

    return (str){mem, len, !POOL(opt.pool_idx)->neglect_null_termination};
}

str str_sub(str parent, int from, int toExclusive)
{
    if (from > toExclusive)
    {
        int tmp = from;
        from = toExclusive;
        toExclusive = tmp;
    }

    int fromClamped = clamp(from, 0, parent.len);
    int toClamped = clamp(toExclusive, 0, parent.len);
    int newLen = toClamped - fromClamped;

    return (str){.chars = parent.chars + fromClamped,
                 .len = newLen,
                 .null_terminated =
                     toExclusive == parent.len && parent.null_terminated,
                 .is_slice = true,
                 .is_static = parent.is_static};
}

/**
 * Trims all invalid ascii characters, up to (and including) space
 */
str str_trim(str parent)
{
    int minIdx = 0;
    int maxIdxEx = parent.len;

    // trim left
    for (int i = 0; i < parent.len; i++)
    {
        if (parent.chars[i] > ASCII_SPACE) break;
        minIdx++;
    }

    // trim right
    for (int i = parent.len - 1; i >= 0; i--)
    {
        if (parent.chars[i] > ASCII_SPACE) break;
        maxIdxEx--;
    }

    return (str){.chars = parent.chars + minIdx,
                 .len = maxIdxEx - minIdx,
                 .null_terminated =
                     maxIdxEx == parent.len && parent.null_terminated,
                 .is_slice = true,
                 .is_static = parent.is_static};
}

str string_join(StrPoolOptions opt, str* strings, int count, str delim)
{
    int joinedLen = 0;
    int lastEl = count - 1;
    for (int i = 0; i < count; i++)
    {
        joinedLen += strings[i].len;
        if (i != lastEl) joinedLen += delim.len;
    }

    char* strStart = pool_use(opt, memory_size(opt, joinedLen));
    char* strPos = strStart;

    for (int i = 0; i < count; i++)
    {
        str cur = strings[i];

        memcpy(strPos, cur.chars, cur.len);
        strPos += cur.len;
        if (i != lastEl)
        {
            memcpy(strPos, delim.chars, delim.len);
            strPos += delim.len;
        }
    }

    joinedLen += finalize_str(opt, strStart, joinedLen);

    str joined = {};
    joined.len = joinedLen;
    joined.chars = strStart;
    joined.null_terminated = !POOL(opt.pool_idx)->neglect_null_termination;
    joined.is_slice = false;
    joined.is_static = false;

    return joined;
}

void string_append(StrPoolOptions opt, str* src, str extension)
{
    int combinedLen = src->len + extension.len;
    char* strStart = pool_use(opt, memory_size(opt, combinedLen));

    memcpy(strStart, src->chars, src->len);
    memcpy(strStart + src->len, extension.chars, extension.len);

    combinedLen += finalize_str(opt, strStart, combinedLen);

    src->len = combinedLen;
    src->chars = strStart;
    src->null_terminated = !POOL(opt.pool_idx)->neglect_null_termination;
    src->is_slice = false;
    src->is_static = false;

    // TODO:
    //  SLOT MANAGEMENT
    //  mark first one as empty slot
    //  add print slot to debug print
}

str str_repeat(StrPoolOptions opt, str src, int num)
{
    int len = src.len * num;
    if (len <= 0) return (str){0};

    char* mem = pool_use(opt, memory_size(opt, len));
    char* writePos = mem;

    for (int i = 0; i < num; i++)
    {
        for (int c = 0; c < src.len; c++)
        {
            *writePos++ = src.chars[c];
        }
    }

    len += finalize_str(opt, mem, len);

    return (str){mem, len, !POOL(opt.pool_idx)->neglect_null_termination};
}

StrSplitResult string_split_last(str src, char splitAt, StrSplitOpt opt)
{
    StrSplitResult res = {};
    res.head = src;
    res.head.null_terminated = false;
    res.head.is_slice = true;
    res.last.null_terminated = src.null_terminated;
    res.last.is_slice = true;

    for (int i = src.len - 1; i >= 0; i--)
    {
        if (src.chars[i] == splitAt)
        {
            res.head.len = i;
            res.last.chars = src.chars + (i + 1);
            res.last.len = src.len - (i + 1);

            break;
        }
    }

    return res;
}
