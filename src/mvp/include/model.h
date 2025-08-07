#ifndef MODEL_H
#define MODEL_H

typedef struct {
    char **list;     // list of user env
    int total;       // number of commands
    int cur;         // current selection
} AppModel;

void model_init(AppModel *model);
void model_increment(AppModel *model);
void model_decrement(AppModel *model);

#endif
