#ifndef VIEW_H
#define VIEW_H

#include "model.h"

void view_init(int enable_color);
void view_cleanup();
void view_render(AppModel *model);

#endif
