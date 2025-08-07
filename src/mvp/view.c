#include <ncurses/ncurses.h>
#include "view.h"

void view_init(int enable_color) {
    initscr();

    if (enable_color) {
        start_color();
        use_default_colors();

        init_pair(1, COLOR_MAGENTA, COLOR_BLACK);
    }
    
    noecho();
    cbreak();
    keypad(stdscr, TRUE);

    curs_set(0); // Hide the cursor
}

void view_cleanup() {
    endwin();
}

void view_render(AppModel *model) {
    if (!model || !model->list) return;

    clear();

    for (int i = 0; i < model->total; i++) {
        // int row = (i == 0) ? 0 : i;
        int row = i;

        if (row == model->cur && model->list[i]) {
            attron(COLOR_PAIR(1));

            mvprintw(row, 0, ">");
            mvprintw(row, 2, "%s", model->list[i]);

            attroff(COLOR_PAIR(1));
        }
        else if (model->list[i]) {
            mvprintw(row, 2, "%s", model->list[i]);
        }
    }

    mvprintw(model->total + 3, 0, "%s", "up/down move | q quit");
    refresh();
}