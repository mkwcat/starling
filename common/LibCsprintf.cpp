#include <cstdarg>
#include <cstdio>

int std::sprintf(
    char* s, const char* format, ...
) {
    std::va_list arg;

    va_start(arg, format);
    int ret = std::vsprintf(s, format, arg);
    va_end(arg);

    return ret;
}

int std::snprintf(
    char* s, size_t n, const char* format, ...
) {
    std::va_list arg;

    va_start(arg, format);
    int ret = std::vsnprintf(s, n, format, arg);
    va_end(arg);

    return ret;
}
