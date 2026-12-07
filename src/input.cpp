#include "input.hpp"

#include <termios.h>
#include <unistd.h>
#include <sys/select.h>

namespace input {

static bool waitInput(int ms) {
    fd_set set;
    FD_ZERO(&set);
    FD_SET(STDIN_FILENO, &set);
    timeval tv{};
    tv.tv_sec  = ms / 1000;
    tv.tv_usec = (ms % 1000) * 1000;
    return select(STDIN_FILENO + 1, &set, nullptr, nullptr, &tv) > 0;
}

char getch() {
    termios old{};
    tcgetattr(STDIN_FILENO, &old);
    termios raw = old;
    raw.c_lflag &= ~(ICANON | ECHO);
    raw.c_cc[VMIN]  = 1;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);

    char c = 0;
    if (read(STDIN_FILENO, &c, 1) < 0) c = 0;

    tcsetattr(STDIN_FILENO, TCSANOW, &old);
    return c;
}

char getchTimeout(int ms) {
    if (!waitInput(ms)) return 0;
    return getch();
}

void flush() {
    tcflush(STDIN_FILENO, TCIFLUSH);
}

}