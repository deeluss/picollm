#ifndef PICO_GRAPH_H
#define PICO_GRAPH_H

/* 1 if this problem has something to graph */
int graph_available(int topic, const char *prompt, const char *answer);

/* Show the graph screen until the user goes back. */
void graph_show(int topic, const char *prompt, const char *answer, const char *title);

#endif
