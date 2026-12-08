
#define TERM_PLOT_IMPLEMENTATION
#include "../term_plot.h"

#include <math.h>

#define N 32

int main(void) {
    tp_figure* fig = tp_begin(&(tp_figure_desc){
        .subplot_rows = 1,
        .subplot_cols = 1,
    });

    double xs[N] = { 0 };
    double ys[N] = { 0 };

    for (int i = 0; i < N; i++) {
        xs[i] = (double)i / (N-1) * 2.0 * 3.14159;
        ys[i] = sin(xs[i]);
    }

    tp_plot_lines(fig, 0, 0, &(tp_points_desc){
        .num_points = N,
        .xs = xs,
        .ys = ys,

        .label = TP_STR8("sin(x)"),
    });

    for (int i = 0; i < N; i++) { ys[i] = cos(xs[i]); }

    tp_plot_scatter(fig, 0, 0, &(tp_points_desc){
        .num_points = N,
        .xs = xs,
        .ys = ys,

        .label = TP_STR8("cos(x)"),
    });

    tp_setup_axes(fig, 0, 0, &(tp_axes_desc){
        .title = TP_STR8("Example Axes"),

        .flags = TP_AXES_LEGEND,
        .legend_pos_y = 1.0,
    });

    tp_show_interactive_and_end(fig);

    return 0;
}

