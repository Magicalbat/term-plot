
#define TERM_PLOT_IMPLEMENTATION
#include "../term_plot.h"

#include <stdint.h>
#include <math.h>

#define DT 0.06
#define N 512
#define TIME ((N-1) * DT)
#define GRAVITY -1
#define COR 0.85
#define WIDTH 10

typedef uint32_t u32;
typedef double f64;

int main(void) {
    f64 ts[N] = { 0 };
    f64 xs[N] = { 0 };
    f64 ys[N] = { 0 };
    f64 vxs[N] = { 0 };
    f64 vys[N] = { 0 };

    // Initial conditions
    ts[0] = 0.0;
    xs[0] = 0.0; ys[0] = 10.0;
    vxs[0] = 1.0; vys[0] = 1.0;

    // Physics sim
    for (u32 i = 1; i < N; i++) {
        ts[i] = ts[i-1] + DT;

        vys[i] = vys[i-1] + GRAVITY * DT;
        vxs[i] = vxs[i-1];

        xs[i] = xs[i-1] + vxs[i] * DT;
        ys[i] = ys[i-1] + vys[i] * DT;

        if (ys[i] < 0.0) {
            ys[i] = 0.0;
            vys[i] *= -COR;
        }

        if (xs[i] < 0.0) { 
            xs[i] = 0.0;
            vxs[i] *= -COR;
        }

        if (xs[i] > WIDTH) {
            xs[i] = WIDTH;
            vxs[i] *= -COR;
        }
    }

    // Graphing
    tp_figure* fig = tp_begin(&(tp_figure_desc){
        .subplot_rows = 2,
        .subplot_cols = 3,
        .title = TP_STR8("Bouncing Ball")
    });

    // Subplot (0, 0)
    {
        tp_setup_axes(fig, 0, 0, &(tp_axes_desc){
            .title = TP_STR8("Ball Path"),
            .xlabel = TP_STR8("Ball x"),
            .ylabel = TP_STR8("Ball y"),
        });

        // Different plot command for each bounce so they show up as different 
        // colors in the graph
        u32 start = 0;
        while (start < N) {
            u32 end = start + 1;
            while (
                end < N &&
                ys[end] != 0.0 &&
                xs[end] != 0.0 && xs[end] != WIDTH
            ) {
                end++;
            }

            tp_plot_lines(fig, 0, 0, &(tp_points_desc){
                .num_points = end - start,
                .xs = xs + start,
                .ys = ys + start
            });

            start = end;
        }
    }

    // Subplot (0, 1)
    {
        tp_setup_axes(fig, 0, 1, &(tp_axes_desc){
            .title = TP_STR8("Ball x over time"),
            .xlabel = TP_STR8("Time"),
            .ylabel = TP_STR8("Ball x"),
        });

        tp_plot_lines(fig, 0, 1, &(tp_points_desc){
            .num_points = N,
            .xs = ts,
            .ys = xs
        });
    }

    // Subplot (0, 2)
    {
        tp_setup_axes(fig, 0, 2, &(tp_axes_desc){
            .title = TP_STR8("Ball x velocity over time"),
            .xlabel = TP_STR8("Time"),
            .ylabel = TP_STR8("Ball x velocity"),
        });

        tp_plot_lines(fig, 0, 2, &(tp_points_desc){
            .num_points = N,
            .xs = ts,
            .ys = vxs
        });
    }

    // Subplot (1, 0)
    {
        tp_setup_axes(fig, 1, 0, &(tp_axes_desc){
            .title = TP_STR8("Gravity"),
            .xlabel = TP_STR8("Time"),
            .ylabel = TP_STR8("Gravity"),
        });

        f64 g_ts[2] = { 0, TIME };
        f64 gs[2] = { GRAVITY, GRAVITY };

        tp_plot_lines(fig, 1, 0, &(tp_points_desc){
            .num_points = 2,
            .xs = g_ts,
            .ys = gs
        });
    }

    // Subplot (1, 1)
    {
        tp_setup_axes(fig, 1, 1, &(tp_axes_desc){
            .title = TP_STR8("Ball y over time"),
            .xlabel = TP_STR8("Time"),
            .ylabel = TP_STR8("Ball y"),
        });

        tp_plot_lines(fig, 1, 1, &(tp_points_desc){
            .num_points = N,
            .xs = ts,
            .ys = ys
        });
    }

    // Subplot (1, 2)
    {
        tp_setup_axes(fig, 1, 2, &(tp_axes_desc){
            .title = TP_STR8("Ball y velocity over time"),
            .xlabel = TP_STR8("Time"),
            .ylabel = TP_STR8("Ball y velocity"),
        });

        tp_plot_lines(fig, 1, 2, &(tp_points_desc){
            .num_points = N,
            .xs = ts,
            .ys = vys
        });
    }

    tp_show_interactive_and_end(fig);

    return 0;
}
