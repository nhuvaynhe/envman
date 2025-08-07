#include "model.h"

void model_init(AppModel *model) 
{
    if (!model) return;

    model->total = 2;
    model->list[0] = "NgocDai";
    model->list[1] = "Hello";
    model->cur = 0;
}

void model_increment(AppModel *model) 
{
    model->cur++;

    if (model->cur >= model->total) {
        model->cur = model->total - 1;
    }
}

void model_decrement(AppModel *model) 
{
    model->cur--;

    if (model->cur < 0) {
        model->cur = 0;
    }
}
