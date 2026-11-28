#ifndef ZUMA_WHEEL_H
#define ZUMA_WHEEL_H
#include <stdio.h>
int wheel_config(FILE *file);
int wheel_threshold(int percent);
int wheel_menu_step(int *carry,int raw,int threshold);
#endif
