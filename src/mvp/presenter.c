#include <ncurses/ncurses.h>
#include "model.h"
#include "view.h"

void presenter_run(int enable_color) {
    AppModel model;
    model_init(&model);

    view_init(enable_color);

    int ch;
    do {
        view_render(&model);
        ch = getch();

        switch(ch) 
        {
        case KEY_UP:
            model_decrement(&model);
            break;

        case KEY_DOWN:
            model_increment(&model);
            break;

        default:
        break;
        }
    } while (ch != 'q');

    view_cleanup();
}
