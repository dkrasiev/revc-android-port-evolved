#pragma once

#include <cctype>
#include <cstdlib>
#include <cstring>

namespace ExternalFontMetrics {
enum Section { None, FontId, Proportional, Unproportional, ReplacementSpace };
typedef bool (*ReadLine)(void *, char *, int);

// Parse the two-font Vice City fonts.dat format. Comments may use any
// encoding. Commit the result only after the entire file is validated.
inline bool Read(ReadLine readLine, void *context, short (&result)[2][210])
{
    short parsed[2][210] = {};
    int count[2] = {};
    bool seenFont[2] = {}, seenUnprop[2] = {}, seenSpace[2] = {};
    int font = -1;
    Section section = None;
    char line[512];
    while (readLine(context, line, sizeof(line))) {
        if (char *comment = std::strchr(line, '#'))
            *comment = '\0';
        char *p = line;
        while (std::isspace(static_cast<unsigned char>(*p))) ++p;
        char *end = p + std::strlen(p);
        while (end > p && std::isspace(static_cast<unsigned char>(end[-1]))) --end;
        *end = '\0';
        if (!*p) continue;

        if (*p == '[') {
            if (section == FontId) return false;
            if (std::strcmp(p, "[FONT_ID]") == 0) {
                section = FontId;
                font = -1;
            } else if (font < 0) {
                return false;
            } else if (std::strcmp(p, "[PROP]") == 0) {
                if (count[font] != 0) return false;
                section = Proportional;
            } else if (std::strcmp(p, "[UNPROP]") == 0) {
                if (seenUnprop[font]) return false;
                section = Unproportional;
            } else if (std::strcmp(p, "[REPLACEMENT_SPACE_CHAR]") == 0) {
                if (seenSpace[font]) return false;
                section = ReplacementSpace;
            } else {
                return false;
            }
            continue;
        }

        while (*p) {
            char *next;
            long value = std::strtol(p, &next, 10);
            if (next == p || value < 0 || value > 255 ||
                (*next && !std::isspace(static_cast<unsigned char>(*next))))
                return false;
            switch (section) {
            case FontId:
                if (value > 1 || seenFont[value]) return false;
                font = static_cast<int>(value);
                seenFont[font] = true;
                section = None;
                break;
            case Proportional:
                if (count[font] >= 208) return false;
                parsed[font][count[font]++] = static_cast<short>(value);
                break;
            case Unproportional:
                parsed[font][209] = static_cast<short>(value);
                seenUnprop[font] = true;
                section = None;
                break;
            case ReplacementSpace:
                parsed[font][208] = static_cast<short>(value);
                seenSpace[font] = true;
                section = None;
                break;
            default:
                return false;
            }
            p = next;
            while (std::isspace(static_cast<unsigned char>(*p))) ++p;
        }
    }

    for (int i = 0; i < 2; ++i)
        if (!seenFont[i] || count[i] != 208 || !seenSpace[i] || !seenUnprop[i])
            return false;
    if (section == FontId || section == Unproportional || section == ReplacementSpace)
        return false;
    std::memcpy(result, parsed, sizeof(parsed));
    return true;
}
}
