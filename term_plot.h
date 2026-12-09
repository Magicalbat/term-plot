/*
    term_plot.h --- terminal based plotting, generally intended for 
    non-user-facing developer applications that need to quickly plot something 

    Put
        #define TERM_PLOT_IMPLEMENTATION
    before including this file in *one* C file to create the implementation.
    Also, make sure to link to libc's math library.

    Optionally define the following before the implementation:

    TP_FATAL_ERROR - Takes an `const char*` error message upon fatal errors
    TP_WARN - Takes a `const char*` warning message on warnings
    TP_SNPRINTF - If you want to override libc's `snprintf`
    TP_NO_STDINT - If you want to avoid including stdint.h>. If you define 
        this, make sure that int8_t, int32_t, uint8_t, uint32_t, and uint64_t
        are defined in the current namespace

    TP_X_AXIS_NUM_CHARS - Number of characters to use when displaying x axis 
        numbers (defaults to 9)
    TP_Y_AXIS_NUM_CHARS - Number of characters to use when displaying y axis 
        numbers (defaults to 7)
    TP_MEM_RESERVE_SIZE - Number of bytes figures reserve initially
    TP_MEM_COMMIT_SIZE - Number of bytes figures will commit memory by
    TP_LOOP_TIME_MS - Number of milliseconds between iterations of interactively
        displaying a plot. Think of it like frametime, but for the console

    If you would like to avoid `stdio.h` entirely, you must do the following:
        - Define `TP_FATAL_ERROR`
        - Define `TP_WARN`
        - Define `TP_SNPRINTF`
        - Use win32 or unix as a platform
    If these requirements are too constraining, I would just recommend 
    removing the parts of `term_plot.h` that use `stdio.h`.


    LIBRARY OVERVIEW / GENERAL NOTES
    --------------------------------
    term_plot.h has a workflow that should be familiar to anyone that has used
    matplotlib. One overall graph is called a figure, and each figure can have
    a grid of subplot. Each subplot is a set of axes that you can issue plotting
    commands to. You can then directly display your graph in the terminal, or
    render the graph out to a UTF-8 stream. 

    term_plot.h heavily utilizes the descriptor pattern that I believe was
    popularized by the sokol libraries. That is, many non-trivial functions 
    will take a const* to a *_desc struct as a parameter. This is designed to 
    work well with C's designated initializers, as a descriptor of all 0s will
    almost always be valid (the primary exception is for plotting commands). 
    Here is an example of the desciptor pattern that creates a figure with 
    2 x 1 subplots and a title:

    tp_figure* fig = tp_begin(&(tp_figure_desc){
        .subplot_rows = 2,
        .subplot_cols = 1,

        .title = TP_STR8("Example Figure"),
    });

    Notice how C allows you to get the address of temporary local variables.

    term_plot.h also works exclusively with length based strings. The type for
    this is `tp_string8`. If you have a string literal, you can use the macro
    `TP_STR8(...)`. If you have a dynamic cstring, you can call 
    `tp_str8_from_cstr(...)`.


    BASIC USAGE
    -----------
    1) Create a figure using the `tp_begin` command. For one set of axes, you 
        can pass in the default `tp_fig_desc`.
    3) Optionally call `tp_setup_axes` to configure any axes
    2) Issue any number of `tp_plot_*` commands
    3) Call `tp_show_interactive_and_end(...)` to display and destroy the figure


    NOTE ON MEMORY
    --------------
    Internally, term_plot.h uses arena allocators for all its memory needs. 
    That is, when you create a `tp_figure*`, a memory arena is created 
    alongside the figure, calling `mmap` or `VirtualAlloc` directly. This makes
    term_plot.h faster and a lot more sensible to develop, but it does mean 
    that it is less flexible. If you need more control over the internal memory
    allocation, this is probably not the library for you. 

    That being said, the one function that returns allocated memory,
    `tp_render_utf8(...)`, does take an allocator that can be configured. This 
    is because its rendered output can persist in memory past the the lifetime
    of the figure itself. 

    Any function in term_plot.h that takes a pointer to memory that needs to 
    persist until rendering will copy said memory. For example, term_plot.h 
    copies the title of axes during setup; it copies the `xs` and `ys` array 
    when plotting lines. This means that any data passed into a function in 
    term_plot.h only needs to persist for the duration of the function call 
    itself.


    MORE DETAILED LOOK
    ------------------
    Each individual function and struct in term_plot.h should be fully 
    documented in the header portion of this file, but I think think that it 
    is useful to give a more detailed overview of its capabilities as an 
    introduction.

    Everything figures:
        
        As I have already said, figures represent one visual graph. They also 
        hold all the memory and information associated with that graph. 

        You can create a figure with `tp_begin(...)`. The following things are
        configurable on a figure-basis:
        - Number of subplot rows and columns. It is worth noting that there is
            a maximum number of subplot rows and columns that is defined 
            directly in this header file (as opposed to one of the overridable)
            options. This is to enable nicer structures and more static memory
            requirements, but if you would like to increase these numbers, you
            need to directly modify this file.
        - Visual size of the figure in characters, can be specified absolutely
            and relative to the current terminal size
        - Type of raster to use. Right now, the only options are braille and 
            ascii
        - Title
        - Width and height ratios to provide more dynamic sizing of subplots
        - Monochrome rendering (this can be useful when rendering the graph as 
            a UTF-8 stream)
        - Margin and padding (you must set `override_padding` and
            `override_margin` if you want to change them)

        term_plot.h gives you a lot of control over the lifetime of a figure. 
        Because figure creation fetches memory directly from the operating 
        system, you generally do not want to do that all too often. That is why 
        the function `tp_reset(...)` exists. It clears all the data associated 
        with the figure while holding on to the memory. This can be used, for 
        instance, to plot something dynamically over time. 

        Once you are done with a figure, make sure to call `tp_end(...)`. For 
        convenience, there is also a function `tp_show_and_end(...)`, which 
        will show the figure and free its memory. This is because it is common
        to be done with a figure once it is displayed. 


    Information about axes:
        
        Axes are created implicitly when you create your figure, but they can 
        be configured individually with the `tp_setup_axes(...)` function. 

        The following can be configured:
        - Whether or not to display x and y ticks and numbers along their 
            respective axes
        - Subplot title, x-axis label, and y-axis label
        - Background color
        - Minimum and maximum display bounds for the x and y axes. By default, 
            the bounds will be chosen to fit the data
        - Override x and y ticks. This can be useful if you want more precise
            ticks like multiples of PI
        - Spacing of automatically generated ticks
        - Whether or not to enable the legend, and the position of the legend.
            The legend is displayed over top the graph itself, so you may want
            to play around with its position. The position is specified in 
            normalized coordinates, where (0, 0) is the top left and (1, 1) is 
            the bottom right

        One thing to note: because of how each piece of data is copied
        internally for the axes (namely the strings and ticks), you technically
        leak memory by calling `tp_setup_axes` multiple times in a row on the
        same set of axes.


    Notes on plotting:
        
        Right now, only two types of plotting are supported: scatter plots and
        line plots. These both take the same descriptor struct,
        `tp_points_desc`.

        `tp_points_desc` options:
        - The primary members are the `xs` and `ys` pointers to lists of 
            doubles, each of length `num_points`. You must set `ys` and
            `num_points`, but you can leave `xs` as NULL to fill in values from
            0 to `num_points-1`.
        - `label` sets the label. This really only matters if the legend is
            enabled
        - `col` sets the color of the plot command. A color of { 0, 0, 0 } will
            actually get overridden with the default cycle of colors to make the
            API more smooth for designated initializers


    VIEWING THE FIGURE
    ------------------
    There are two primary ways to render the figure: you can directly display
    the graph in the terminal, or you can get a UTF-8 stream of the graph.

    `tp_show(...)`, `tp_show_interactive(...)` (plus their variants
    `tp_show_and_end()`, and `tp_show_interactive_and_end(...)`) are the 
    primary ways to display figures. Both versions of these functions will 
    display the figure to the version. The interactive variants will also take
    control of the terminal window, allowing you to pan and zoom in on each of 
    the subplots. Interactive viewing only works on supported platforms. As you
    might expect, the _end variants of the functions simply show the graph as
    requested then call `tp_end(...)` on the given figure for convenience.

    `tp_render_utf8(...)`, as you might expect, renders a UTF-8 stream of the
    graph. You can also specify an allocator to use for the resulting string as
    well as a newline style (this is more for terminals in raw mode than
    supporting MS-DOS). If `monochrome` is false in the figure, the resulting
    UTF-8 stream will have ANSI escape color codes in it. If you plan to display
    this stream to the console, it is a good idea to first call
    `tp_enable_utf8_output()`. On Linux, I think that terminals are generally
    UTF-8 by default nowadays, but Windows in its infinite wisdom still uses
    extended ASCII by default, and you need to explicitly enable UTF-8 output
    for the console. 


    LICENSE
    -------
    MIT License

    Copyright (c) 2026 Ian Dvorin

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all
    copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
    SOFTWARE.

*/

#ifndef TERM_PLOT_H_INCLUDE
#define TERM_PLOT_H_INCLUDE

#ifdef __cplusplus
extern "C" {
#endif

#define TP_MAX_SUBPLOT_ROWS 4
#define TP_MAX_SUBPLOT_COLS 4
#define TP_MAX_SUBPLOTS (TP_MAX_SUBPLOT_ROWS * TP_MAX_SUBPLOT_COLS)

#ifndef TP_NO_STDINT
#include <stdint.h>
#endif

typedef int8_t tp_i8;
typedef int32_t tp_i32;
typedef int64_t tp_i64;
typedef uint8_t tp_u8;
typedef uint32_t tp_u32;
typedef uint64_t tp_u64;


typedef tp_i8 tp_b8;
typedef tp_i32 tp_b32;

typedef double tp_f64;

typedef struct {
    tp_u8 r, g, b;
} tp_rgb8;

typedef struct {
    tp_u8* str;

    // Size in bytes, **NOT** codepoints
    tp_u64 size;
} tp_string8;

// Creates a `tp_string8` from a literal cstring
#define TP_STR8(s) (tp_string8){ (tp_u8*)(s), sizeof((s)) - 1 }

typedef enum {
    // Will render the main graph as a set of braille characters, and utilize
    // full unicode characters for the axes
    TP_RASTER_BRAILLE = 0,

    // Ensures that all rendered characters are ascii
    TP_RASTER_ASCII,

    _TP_RASTER_COUNT,
} tp_raster_type;

typedef enum {
    // Enables the legend for the set of axes
    TP_AXES_LEGEND    = 0x01,

    // Disables the rendering of the y tick marks
    TP_AXES_NO_XTICKS = 0x02,

    // Disables the rendering of the x tick marks 
    TP_AXES_NO_YTICKS = 0x04,

    // Disables the drawing of the x axis numbers
    TP_AXES_NO_XNUMS  = 0x08,

    // Disables the drawing of the y axis numbers
    TP_AXES_NO_YNUMS  = 0x10,
} tp_axes_flags;

typedef enum {
    // Unix style (\n)
    TP_NEWLINE_LF = 0,

    // Windows style (\r\n)
    TP_NEWLINE_CRLF,
} tp_newline_style;

typedef struct tp_figure_desc {
    // Number of rows of subplots
    // If `subplot_rows` is 0, the figure will default to 1 subplot row
    // Must be less than or equal to `TP_MAX_SUBPLOT_ROWS`
    tp_u32 subplot_rows;

    // Number of columns of subplots
    // If `subplot_cols` is 0, the figure will default to 1 subplot column
    // Must be less than or equal to `TP_MAX_SUBPLOT_COLS`
    tp_u32 subplot_cols;

    // Number of characters wide
    // 0 will default to the available terminal width
    // Showing the graph interactively may result in a smaller graph if
    // `char_width` does not fit within the current terminal window
    tp_u32 char_width;

    // Number of characters high
    // 0 will default to the available terminal height
    // Showing the graph interactively may result in a smaller graph if
    // `char_height` does not fit within the current terminal window
    tp_u32 char_height;

    // An offset applied after calculating the base figure width
    // This is so that you can implicity graph something like (term_width - 2)
    tp_i32 char_width_offset;

    // An offset applied after calculating the base figure height
    // This is so that you can implicity graph something like (term_height - 2)
    tp_i32 char_height_offset;
    
    // Type of raster to use. See `tp_raster_type` for more detail
    tp_raster_type raster_type;

    tp_string8 title;

    // Array of `subplot_cols` elements that give the relative proportion of 
    // each column of subplots
    // All zeros will default to uniform sizing
    // Each column gets a relative width of `width_ratios[i]/sum(width_ratios)`
    tp_f64 width_ratios[TP_MAX_SUBPLOT_COLS];

    // Array of `subplot_rows` elements that give the relative proportion of 
    // each row of subplots
    // All zeros will default to uniform sizing
    // Each row gets a relative height of `height_ratios[i]/sum(height_ratios)`
    tp_f64 height_ratios[TP_MAX_SUBPLOT_ROWS];

    // If true, no color will be output
    tp_b8 monochrome;

    // Set this value to use `custom_padding`
    tp_b8 override_padding;

    // Set this value to use `custom_margin`
    tp_b8 override_margin;

    // Defines the number of characters of padding between axes
    // This will only take effect if `override_padding` is true
    // Padding by default is 1 character
    tp_u32 custom_padding;

    // Defines the number of characters around the entire figure in each 
    // direction.
    // This will only take effect if `override_margin` is true
    // Margin by default is 1 character
    tp_u32 custom_margin;
} tp_figure_desc;

typedef struct tp_axes_desc {
    // See `tp_axes_flags` for details
    tp_axes_flags flags;

    tp_string8 xlabel;
    tp_string8 ylabel;
    tp_string8 title;

    tp_rgb8 bg_col;

    // Minimum x bound for the axes
    // If both `xmin` and `xmax` are 0, the x bounds will fit to the data
    tp_f64 xmin;

    // Maximum x bound for the axes
    // If both `xmin` and `xmax` are 0, the x bounds will fit to the data
    tp_f64 xmax;

    // Minimum y bound for the axes
    // If both `ymin` and `ymax` are 0, the y bounds will fit to the data
    tp_f64 ymin;

    // Maximum y bound for the axes
    // If both `ymin` and `ymax` are 0, the y bounds will fit to the data
    tp_f64 ymax;

    // Number of elements in the `xticks` array
    tp_u32 num_xticks;

    // Number of elements in the `yticks` array
    tp_u32 num_yticks;

    // By default, x-axis tick marks will be drawn automatically from the axis
    // bounds, but you can override them with `xticks`. Make sure to also set
    // `num_xticks` if you are overriding this. Will be ignored if NULL
    tp_f64* xticks;

    // By default, y-axis tick marks will be drawn automatically from the axis
    // bounds, but you can override them with `yticks`. Make sure to also set
    // `num_yticks` if you are overriding this. Will be ignored if NULL
    tp_f64* yticks;

    // Desired number of characters between x ticks, defaults to 14
    // This is the *desired* gap, but the automatic ticks will prioritize using
    // round numbers over respecting your desired gap. If you need more 
    // control, just use your own ticks
    //
    // This will be ignored if `xticks` is used
    tp_u32 desired_xtick_gap;

    // Desired number of characters between y ticks, defaults to 4
    // This is the *desired* gap, but the automatic ticks will prioritize using
    // round numbers over respecting your desired gap. If you need more 
    // control, just use your own ticks
    // 
    // This will be ignored if `yticks` is used
    tp_u32 desired_ytick_gap;

    // Horizontal position of the legend (if enabled) normalized between 0.0 
    // and 1.0 where 0.0 is fully left and 1.0 is fully right. Out of bounds
    // values will be clamped
    tp_f64 legend_pos_x;

    // Vertical position of the legend (if enabled) normalized between 0.0 and
    // 1.0 where 0.0 is at the top and 1.0 is at the bottom. Out of bounds
    // values will be clamped
    tp_f64 legend_pos_y;
} tp_axes_desc;

typedef struct tp_points_desc {
    tp_u32 num_points;

    // `xs` can be NULL. If it is, the plot will use 0...`num_points`-1
    //
    // If not NULL, the contents of `xs` is immediately copied in any plotting
    // command, meaning that the pointer only needs to be valid for the 
    // duration of the function call
    tp_f64* xs;

    // The contents of `ys` will be immediately copied in any plotting command,
    // meaning that the pointer only needs to be valid for the duration of the
    // function call
    tp_f64* ys;

    tp_string8 label;

    // If `col` is { 0, 0, 0 }, it will get overriden to the default color
    tp_rgb8 col;
} tp_points_desc;

typedef struct tp_allocator {
    void* (*alloc_fn)(tp_u64 size, void* user_data);
    void* user_data;
} tp_allocator;

typedef struct tp_figure tp_figure;

tp_string8 tp_str8_from_cstr(tp_u8* cstr);

// Creates a new figure for plotting
tp_figure* tp_begin(const tp_figure_desc* fig_desc);

// Destroys any resources the figure is using
void tp_end(tp_figure* fig);

// Clears all data associated with the figure and resets it in accordance with
// the new descriptor. For repeated figure use, this is going to be much faster
// than repeated `tp_end` and `tp_begin` calls, because `tp_reset` can reuse
// the resources from the existing figure
void tp_reset(tp_figure* fig, const tp_figure_desc* fig_desc);

// Calls made to out of bounds axes will be ignored
// This should generally only be called once per axis because subsequent calls
// technically can leak memory
void tp_setup_axes(
    tp_figure* fig, tp_u32 subplot_row, tp_u32 subplot_col,
    const tp_axes_desc* axes_desc
);

void tp_plot_scatter(
    tp_figure* fig, tp_u32 subplot_row, tp_u32 subplot_col, 
    const tp_points_desc* points
);

void tp_plot_lines(
    tp_figure* fig, tp_u32 subplot_row, tp_u32 subplot_col, 
    const tp_points_desc* points
);

// Enables utf8 output for the current terminal 
void tp_enable_utf8_output(void);

// Renders the current figure as a utf8 stream
// 
// If `allocator` is NULL, malloc will be used
// Only one call to the `allocator->alloc` function will be made by the 
// function, which means that you can use a linear allocator here
//
// Note: If you are printing this out to the console in any fashion, it may not
// appear correctly unless you call `tp_enable_utf8_output()`. The function
// `tp_show(...)` does this automatically. You could also of course ues the 
// ascii rasterizer to avoid utf8 as a whole
tp_string8 tp_render_utf8(
    tp_figure* fig,
    tp_newline_style newline_style, tp_b32 trailing_newline,
    const tp_allocator* allocator
);

// Prints out the current graph to standard out
void tp_show(tp_figure* fig, tp_b32 trailing_newline);

// Takes control of the current terminal to show an interactive version of the
// figure, allowing the user to pan and zoom in on specific subplots
//
// Some of the functionality required here is platform dependent, so it will 
// not work on an unknown platform
void tp_show_interactive(tp_figure* fig);

// This is the same as `tp_show` followed by `tp_end`
// Shows the figure and deletes it when done
void tp_show_and_end(tp_figure* fig, tp_b32 trailing_newline);

// This is the same as `tp_show_interactive` followed by `tp_end`
// Shows the figure interactively and deletes it when done
void tp_show_interactive_and_end(tp_figure* fig);

#ifdef __cplusplus
}
#endif

#endif // TERM_PLOT_H_INCLUDE

////////////////////////////////////////////////////////////////////////////////
// 
// 
// Implementation
//
// 
////////////////////////////////////////////////////////////////////////////////

#ifdef TERM_PLOT_IMPLEMENTATION

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <string.h> // memset, memcpy
#include <math.h>

#if defined(_WIN32)
#   define _TP_PLAT_WIN32
#elif defined(__unix__)
#   define _TP_PLAT_UNIX
#else
#   define _TP_PLAT_UNKNOWN
#endif

#if !defined(TP_FATAL_ERROR) || !defined(TP_WARN) || !defined(TP_SNPRINTF) || \
    defined(_TP_PLAT_UNKNOWN)
#   include <stdio.h>
#endif

#ifndef TP_FATAL_ERROR
#   include <stdlib.h>
#   define TP_FATAL_ERROR(msg) do { \
        fprintf(stderr, (msg)); \
        exit(1); \
    } while (0)
#endif

#ifndef TP_WARN
#   define TP_WARN(msg) fprintf(stderr, (msg))
#endif

#ifndef TP_SNPRINTF
#define TP_SNPRINTF snprintf
#endif

#define _TP_ABS(x) ((x) < 0 ? -(x) : (x))
#define _TP_MIN(a, b) ((a) < (b) ? (a) : (b))
#define _TP_MAX(a, b) ((a) > (b) ? (a) : (b))
#define _TP_CLAMP(x, a, b) (_TP_MIN((b), _TP_MAX((x), (a))))

#define _TP_ALIGN_UP_POW2(n, p) (((tp_u64)(n) + ((tp_u64)(p) - 1)) & (~((tp_u64)(p) - 1)))

#define _TP_KiB(n) ((tp_u64)(n) << 10)
#define _TP_MiB(n) ((tp_u64)(n) << 20)

#define _TP_ARR_LEN(arr) (sizeof(arr) / sizeof((arr)[0]))

#define _TP_SLL_PUSH_BACK(f, l, n) ((f) == NULL ? \
    ((f) = (l) = (n)) :                       \
    ((l)->next = (n), (l) = (n)),             \
    ((n)->next = NULL))                       \

#define _TP_TRUE 1
#define _TP_FALSE 0

#ifndef TP_X_AXIS_NUM_CHARS
#   define TP_X_AXIS_NUM_CHARS 9
#endif

#ifndef TP_Y_AXIS_NUM_CHARS
#   define TP_Y_AXIS_NUM_CHARS 7
#endif

#ifndef TP_MEM_RESERVE_SIZE
#   define TP_MEM_RESERVE_SIZE _TP_KiB(256)
#endif

#ifndef TP_MEM_COMMIT_SIZE
#   define TP_MEM_COMMIT_SIZE _TP_KiB(64)
#endif

#ifndef TP_LOOP_TIME_MS
#   define TP_LOOP_TIME_MS 30
#endif

typedef struct {
    tp_u32 width, height;
} _tp_dim_u32;

typedef struct {
    tp_u32 x, y, w, h;
} _tp_rect_u32;

typedef struct {
    tp_u32 start, size;
} _tp_range_u32;

typedef struct {
    tp_f64 x, y;
} _tp_v2_f64;

static tp_u32 _tp_clz_u64(tp_u64 n) {
    if (n == 0) { return 64; }

#if defined(__clang__) || defined (__GNUC__)
    return (tp_u32)__builtin_clzll(n);
#elif defined(_MSC_VER)
    return __lzcnt64(n);
#else

    // Based on this article and stackoverflow post:
    // https://andrewlock.net/counting-the-leading-zeroes-in-a-binary-number/
    // https://stackoverflow.com/questions/10439242/count-leading-zeroes-in-an-int32/10439333#10439333
    n |= n >> 1;
    n |= n >> 2;
    n |= n >> 4;
    n |= n >> 8;
    n |= n >> 16;
    n |= n >> 32;

    n -= n >> 1 & 0x5555555555555555ULL;
    n = (n >> 2 & 0x3333333333333333ULL) + (n & 0x3333333333333333ULL);
    n = (n >> 4) + n & 0x0f0f0f0f0f0f0f0fULL;
    n += n >> 8;
    n += n >> 16;
    n += n >> 32;

    return 64 - (n & 0x7f);
#endif
}

////////////////////////////////////////////////////////////////////////////////
// 
// Forward declarations
// 
////////////////////////////////////////////////////////////////////////////////

typedef struct _tp_arena {
    struct _tp_arena* current;
    struct _tp_arena* prev;

    tp_u64 reserve_size;
    tp_u64 commit_size;

    tp_u64 base_pos;
    tp_u64 pos;
    tp_u64 commit_pos;
} _tp_arena;

typedef struct {
    _tp_arena* arena;
    tp_u64 start_pos;
} _tp_arena_temp;

#define _TP_PUSH_STRUCT(arena, T) (T*)_tp_arena_push((arena), sizeof(T), _TP_FALSE)
#define _TP_PUSH_STRUCT_NZ(arena, T) (T*)_tp_arena_push((arena), sizeof(T), _TP_TRUE)
#define _TP_PUSH_ARRAY(arena, T, n) (T*)_tp_arena_push((arena), sizeof(T) * (tp_u64)(n), _TP_FALSE)
#define _TP_PUSH_ARRAY_NZ(arena, T, n) (T*)_tp_arena_push((arena), sizeof(T) * (tp_u64)(n), _TP_TRUE)

static _tp_arena* _tp_arena_create(tp_u64 reserve_size, tp_u64 commit_size);
static void _tp_arena_destroy(_tp_arena* arena);
static tp_u64 _tp_arena_get_pos(_tp_arena* arena);
static void* _tp_arena_push(_tp_arena* arena, tp_u64 size, tp_b32 non_zero);
static void _tp_arena_pop_to(_tp_arena* arena, tp_u64 pos);
static void _tp_arena_clear(_tp_arena* arena);
static _tp_arena_temp _tp_arena_temp_begin(_tp_arena* arena);
static void _tp_arena_temp_end(_tp_arena_temp temp);

static void* _tp_mem_reserve(tp_u64 size);
static tp_b32 _tp_mem_commit(void* mem, tp_u64 size);
static tp_b32 _tp_mem_release(void* mem, tp_u64 size);
static tp_u32 _tp_page_size(void);

static _tp_dim_u32 _tp_def_termsize = { .width = 80, .height = 24 };

// These are used for non-interactive show, with platform independent 
// implementations
static _tp_dim_u32 _tp_get_termsize(void);
static void _tp_term_write(tp_string8 str);

// These are use for interactive show, platform dependent
static tp_u8 _tp_term_read_char(void);
static struct _tp_term_context* _tp_term_enter_raw(_tp_arena* arena);
static void _tp_term_exit_raw(struct _tp_term_context* context);
static void _tp_sleep_ms(tp_u32 ms);
static void _tp_timing_init(void);
static tp_u64 _tp_time_us(void);

////////////////////////////////////////////////////////////////////////////////
// 
// Platform dependent functionality
// 
////////////////////////////////////////////////////////////////////////////////

#if defined(_TP_PLAT_WIN32)

#ifndef WIN32_LEAN_AND_MEAN
#   define WIN32_LEAN_AND_MEAN
#endif

#include <Windows.h>

void tp_enable_utf8_output(void) {
    SetConsoleOutputCP(CP_UTF8);
}

static void* _tp_mem_reserve(tp_u64 size) {
    return VirtualAlloc(NULL, size, MEM_RESERVE, PAGE_READWRITE);
}

static tp_b32 _tp_mem_commit(void* mem, tp_u64 size) {
    void* ret = VirtualAlloc(mem, size, MEM_COMMIT, PAGE_READWRITE);
    return ret != NULL;
}

static tp_b32 _tp_mem_release(void* mem, tp_u64 size) {
    return VirtualFree(mem, size, MEM_RELEASE);
}

static tp_u32 _tp_page_size(void) {
    SYSTEM_INFO si = { 0 };
    GetSystemInfo(&si);
    return si.dwPageSize;
}

static _tp_dim_u32 _tp_get_termsize(void) {
    CONSOLE_SCREEN_BUFFER_INFO console_info = { 0 };
    HANDLE stdout_handle = GetStdHandle(STD_OUTPUT_HANDLE);

    if (!GetConsoleScreenBufferInfo(
        stdout_handle, &console_info
    )) {
        TP_WARN(
            "[term-plot Warning] "
            "Failed to get terminal size, returning default\n"
        );

        return _tp_def_termsize;
    }

    SMALL_RECT win_rect = console_info.srWindow;

    tp_u32 width = (tp_u32)(win_rect.Right - win_rect.Left + 1);
    tp_u32 height = (tp_u32)(win_rect.Bottom - win_rect.Top + 1);

    return (_tp_dim_u32){
        .width = width,
        .height = height
    };
}

static void _tp_term_write(tp_string8 str) {
    HANDLE stdout_handle = GetStdHandle(STD_OUTPUT_HANDLE);

    tp_u64 total_written = 0;

    while (total_written < str.size) {
        DWORD written = 0;

        tp_u32 to_write = (str.size - total_written) & ~((tp_u32)0);
        WriteFile(
            stdout_handle, str.str + total_written,
            to_write, &written, NULL
        );

        total_written += written;
    }
}

static tp_u8 _tp_term_read_char(void) {
    HANDLE stdin_handle = GetStdHandle(STD_INPUT_HANDLE);

    DWORD num_events = 0;
    if (
        GetNumberOfConsoleInputEvents(stdin_handle, &num_events) == 0 ||
        num_events == 0
    ) {
        return 0;
    }

    INPUT_RECORD record = { 0 };
    DWORD num_read = 0;

    if (
        ReadConsoleInputW(stdin_handle, &record, 1, &num_read) == 0 ||
        num_read == 0
    ) {
        return 0;
    }

    if (record.EventType == KEY_EVENT && record.Event.KeyEvent.bKeyDown) {
        return (tp_u8)record.Event.KeyEvent.uChar.AsciiChar;
    }

    return 0;
}

typedef struct _tp_term_context {
    DWORD orig_mode;
} _tp_term_context;

static _tp_term_context* _tp_term_enter_raw(_tp_arena* arena) {
    HANDLE stdin_handle = GetStdHandle(STD_INPUT_HANDLE);

    DWORD orig_mode = 0;
    if (!GetConsoleMode(stdin_handle, &orig_mode)) {
        goto fail;
    }

    DWORD new_mode =
        ENABLE_WINDOW_INPUT |
        ENABLE_VIRTUAL_TERMINAL_INPUT |
        ENABLE_PROCESSED_INPUT;

    if (!SetConsoleMode(stdin_handle, new_mode)) {
        goto fail;
    }

    _tp_term_context* context = _TP_PUSH_STRUCT_NZ(arena, _tp_term_context);

    *context = (_tp_term_context){
        .orig_mode = orig_mode,
    };

    return context;

fail:
    return NULL;
}

static void _tp_term_exit_raw(_tp_term_context* context) {
    if (context == NULL) { return; }

    HANDLE stdin_handle = GetStdHandle(STD_INPUT_HANDLE);
    SetConsoleMode(stdin_handle, context->orig_mode);
}

static void _tp_sleep_ms(tp_u32 ms) {
    Sleep(ms);
}

static tp_u64 _w32_perf_freq = 1;

static void _tp_timing_init(void) {
    LARGE_INTEGER freq = { 0 };
    QueryPerformanceFrequency(&freq);

    if (freq.QuadPart > 0) {
        _w32_perf_freq = (tp_u64)freq.QuadPart;
    }
}

static tp_u64 _tp_time_us(void) {
    LARGE_INTEGER count = { 0 };
    QueryPerformanceCounter(&count);

    return (tp_u64)count.QuadPart * 1000000 / _w32_perf_freq;
}

#elif defined(_TP_PLAT_UNIX)

#include <unistd.h>
#include <locale.h>
#include <termios.h>
#include <time.h>
#include <sys/mman.h>
#include <sys/ioctl.h>

void tp_enable_utf8_output(void) {
    char* res = setlocale(LC_ALL, "C.UTF-8");

    if (res == NULL) {
        res = setlocale(LC_ALL, "en_US.UTF-8");
    }

    if (res == NULL) {
        res = setlocale(LC_ALL, "");
    }
}

void* _tp_mem_reserve(tp_u64 size) {
    void* out = mmap(NULL, size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (out == MAP_FAILED) {
        return NULL;
    }
    return out;
}

tp_b32 _tp_mem_commit(void* ptr, tp_u64 size) {
    tp_i32 ret = mprotect(ptr, size, PROT_READ | PROT_WRITE);
    return ret == 0;
}

tp_b32 _tp_mem_release(void* ptr, tp_u64 size) {
    tp_i32 ret = munmap(ptr, size);
    return ret == 0;
}

tp_u32 _tp_page_size(void) {
    return (tp_u32)sysconf(_SC_PAGESIZE);
}

_tp_dim_u32 _tp_get_termsize(void) {
    struct winsize w = { 0 };

    tp_i32 ret = ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);

    if (ret >= 0) {
        return (_tp_dim_u32) {
            .width = w.ws_col,
            .height = w.ws_row,
        };
    }

    TP_WARN(
        "[term-plot Warning] "
        "Failed to get terminal size, returning default\n"
    );

    return _tp_def_termsize;
}

void _tp_term_write(tp_string8 str) {
    write(STDOUT_FILENO, str.str, str.size);
}

static tp_u8 _tp_term_read_char(void) {
    tp_u8 c = 0;
    read(STDIN_FILENO, &c, 1);
    return c;
}

typedef struct _tp_term_context {
    struct termios orig_termios;
} _tp_term_context;

static _tp_term_context* _tp_term_enter_raw(_tp_arena* arena) {
    struct termios orig = { 0 };
    struct termios raw = { 0 };

    if (tcgetattr(STDIN_FILENO, &orig) != 0) { return NULL; }
    if (tcgetattr(STDIN_FILENO, &raw) != 0) { return NULL; }

    raw.c_iflag &= (tp_u32)~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag &= (tp_u32)~(OPOST);
    raw.c_cflag |= (CS8);
    raw.c_lflag &= (tp_u32)~(ECHO | ICANON | IEXTEN);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) != 0) {
        return NULL;
    }

    _tp_term_context* term = _TP_PUSH_STRUCT(arena, _tp_term_context);
    term->orig_termios = orig;

    return term;
}

static void _tp_term_exit_raw(_tp_term_context* context) {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &context->orig_termios);
}

static void _tp_sleep_ms(tp_u32 ms) {
    struct timespec ts = { 
        .tv_sec = ms / 1000,
        .tv_nsec = (tp_i64)(ms % 1000) * 1000000,
    };
    nanosleep(&ts, NULL);
}

static void _tp_timing_init(void) {
}

static tp_u64 _tp_time_us(void) {
    return 0;
}

#elif defined(_TP_PLAT_UNKNOWN)

#include <stdlib.h>
#include <locale.h>

void tp_enable_utf8_output(void) {
    char* res = setlocale(LC_ALL, "C.UTF-8");

    if (res == NULL) {
        res = setlocale(LC_ALL, "en_US.UTF-8");
    }

    if (res == NULL) {
        res = setlocale(LC_ALL, "");
    }
}

void* _tp_mem_reserve(tp_u64 size) {
    return malloc(size);
}

tp_b32 _tp_mem_commit(void* mem, tp_u64 size) {
    (void)mem;
    (void)size;

    return _TP_TRUE;
}

tp_b32 _tp_mem_release(void* mem, tp_u64 size) {
    (void)size;

    free(mem);

    return _TP_TRUE;
}

tp_u32 _tp_page_size(void) {
    return _TP_KiB(4);
}

_tp_dim_u32 _tp_get_termsize(void) {
    return _tp_def_termsize;
}

void _tp_term_write(tp_string8 str) {
    fwrite(str.str, 1, str.size, stdout);
}

#endif // Platform dependent

////////////////////////////////////////////////////////////////////////////////
// 
// Arena allocator
// 
////////////////////////////////////////////////////////////////////////////////

#define _TP_ARENA_HEADER_SIZE (sizeof(_tp_arena))
#define _TP_ARENA_ALIGN (2 * sizeof(void*))

static _tp_arena* _tp_arena_create(tp_u64 reserve_size, tp_u64 commit_size) {
    tp_u32 page_size = _tp_page_size();

    reserve_size = _TP_ALIGN_UP_POW2(reserve_size, page_size);
    commit_size = _TP_ALIGN_UP_POW2(commit_size, page_size);

    _tp_arena* arena = (_tp_arena*)_tp_mem_reserve(reserve_size);

    if (!_tp_mem_commit(arena, commit_size)) {
        arena = NULL;
    }

    if (arena == NULL) {
        TP_FATAL_ERROR("[term-plot Error] Failed to commit memory for arena\n");
        return NULL;
    }

    arena->current = arena;
    arena->prev = NULL;

    arena->reserve_size = reserve_size;
    arena->commit_size = commit_size;

    arena->base_pos = 0;
    arena->pos = _TP_ARENA_HEADER_SIZE;
    arena->commit_pos = commit_size;

    return arena;
}

static void _tp_arena_destroy(_tp_arena* arena) {
    _tp_arena* current = arena->current;

    while (current != NULL) {
        _tp_arena* prev = current->prev;
        _tp_mem_release(current, current->reserve_size);

        current = prev;
    }
}

static tp_u64 _tp_arena_get_pos(_tp_arena* arena) {
    return arena->current->base_pos + arena->current->pos;
}

static void* _tp_arena_push(_tp_arena* arena, tp_u64 size, tp_b32 non_zero) {
    void* out = NULL;

    _tp_arena* current = arena->current;

    tp_u64 pos_aligned = _TP_ALIGN_UP_POW2(current->pos, _TP_ARENA_ALIGN);
    out = (tp_u8*)current + pos_aligned;
    tp_u64 new_pos = pos_aligned + size;

    if (new_pos > current->reserve_size) {
        tp_u64 reserve_size = arena->reserve_size;
        tp_u64 commit_size = arena->commit_size;

        if (size + _TP_ARENA_HEADER_SIZE > reserve_size) {
            tp_u32 page_size = _tp_page_size();

            reserve_size = _TP_ALIGN_UP_POW2(
                size + _TP_ARENA_HEADER_SIZE, page_size
            );
        }

        _tp_arena* new_arena = _tp_arena_create(reserve_size, commit_size);
        new_arena->base_pos = current->base_pos + current->reserve_size;

        _tp_arena* prev_cur = current;
        current = new_arena;
        current->prev = prev_cur;
        arena->current = current;

        pos_aligned = _TP_ALIGN_UP_POW2(current->pos, _TP_ARENA_ALIGN);
        out = (tp_u8*)current + pos_aligned;
        new_pos = pos_aligned + size;
    }

    if (new_pos > current->commit_pos) {
        tp_u64 new_commit_pos = new_pos;
        new_commit_pos += current->commit_size - 1;
        new_commit_pos -= new_commit_pos % current->commit_size;
        new_commit_pos = _TP_MIN(new_commit_pos, current->reserve_size);

        tp_u64 commit_size = new_commit_pos - current->commit_pos;

        tp_u8* commit_pointer = (tp_u8*)current + current->commit_pos;

        if (!_tp_mem_commit(commit_pointer, commit_size)) {
            out = NULL;
        } else {
            current->commit_pos = new_commit_pos;
        }
    }

    if (out == NULL) {
        TP_FATAL_ERROR("[term-plot Error] Failed to allocate memory for arena\n");
        return NULL;
    }

    current->pos = new_pos;

    if (!non_zero) {
        memset(out, 0, size);
    }

    return out;
}

static void _tp_arena_pop_to(_tp_arena* arena, tp_u64 pos) {
    tp_u64 cur_pos = _tp_arena_get_pos(arena);
    pos = _TP_CLAMP(pos, _TP_ARENA_HEADER_SIZE, cur_pos);

    _tp_arena* current = arena->current;
    while (current != NULL && current->base_pos >= pos) {
        _tp_arena* prev = current->prev;

        _tp_mem_release(current, current->reserve_size);

        current = prev;
    }

    arena->current = current;
    current->pos = _TP_MAX(pos - current->base_pos, _TP_ARENA_HEADER_SIZE);
}

static void _tp_arena_clear(_tp_arena* arena) {
    _tp_arena_pop_to(arena, _TP_ARENA_HEADER_SIZE);
}

static _tp_arena_temp _tp_arena_temp_begin(_tp_arena* arena) {
    return (_tp_arena_temp) {
        .arena = arena,
        .start_pos = _tp_arena_get_pos(arena)
    };
}

static void _tp_arena_temp_end(_tp_arena_temp temp) {
    _tp_arena_pop_to(temp.arena, temp.start_pos);
}

////////////////////////////////////////////////////////////////////////////////
// 
// Unicode Processing
// 
////////////////////////////////////////////////////////////////////////////////


static const tp_u8 _tp_utf8_lengths[] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 3, 3, 4, 0
};

static const tp_u8 _tp_utf8_first_byte_masks[] = {
    0, 0x7f, 0x1f, 0x0f, 0x07
};

static const tp_u8 _tp_utf8_final_shifts[] = {
    0, 18, 12, 6, 0
};

// Returns the number of unicode codepoints in the utf8 string
// Will parse so long as the utf8 stream is valid
static tp_u32 _tp_utf32_from_utf8_size(tp_string8 str) {
    tp_u32 count = 0;
    tp_u32 cur_len = 1;

    // `cur_len` of 0 means an invalid utf8 stream, so just parse until then
    for (tp_u64 i = 0; i < str.size && cur_len != 0; count++, i += cur_len) {
        cur_len = _tp_utf8_lengths[str.str[i] >> 3];
    }

    return count;
}

// Will write up to `cap` codepoints to the utf32 stream in `out`
// Stops writing if it encounters an invalid portion of the utf8 stream
//
// Returns the number of codepoints written
static tp_u32 _tp_utf32_from_utf8(tp_string8 str, tp_u32* out, tp_u32 cap) {
    tp_u32 out_pos = 0;
    tp_u32 cur_len = 0;

    for (
        tp_u64 i = 0;
        i < str.size && out_pos < cap; 
        out_pos++, i += cur_len
    ) {
        tp_u8 first_byte = str.str[i];
        cur_len = _tp_utf8_lengths[first_byte >> 3];

        if (cur_len == 0 || i + cur_len > str.size) { break; }

        tp_u32 codepoint = (tp_u32)(
            first_byte & _tp_utf8_first_byte_masks[cur_len]
        );
        codepoint <<= 18;

        switch (cur_len) {
            case 4: codepoint |= ((tp_u32)str.str[i+3] & 0x3f);
            // fallthrough
            case 3: codepoint |= (((tp_u32)str.str[i+2] & 0x3f) << 6);
            // fallthrough
            case 2: codepoint |= (((tp_u32)str.str[i+1] & 0x3f) << 12);
            default: break;
        }

        codepoint >>= _tp_utf8_final_shifts[cur_len];
        out[out_pos] = codepoint;
    }

    return out_pos;
}

// Returns the size in bytes it would take to encode the utf32 stream as a 
// utf8 stream
//
// This function assumes that the input is a valid utf32 stream, which should 
// be fine because we only call this internally
static tp_u64 _tp_utf8_from_utf32_size(tp_u32* str, tp_u32 len) {
    tp_u64 size = 0;

    for (tp_u32 i = 0; i < len; i++) {
        size += 1 +
            (str[i] >= 0x80) +
            (str[i] >= 0x800) +
            (str[i] >= 0x10000);
    }

    return size;
}

// Encodes a single unicode codepoint to a utf8 stream
//
// This function assumes that the input is a valid utf32 stream, which should 
// be fine because we only call this internally
static tp_u32 _tp_utf8_encode(tp_u32 codepoint, tp_u8* out) {
    tp_u32 size = 0;

    if (codepoint <= 0x7f) {
        out[0] = (tp_u8)(codepoint & 0xff);

        size = 1;
    } else if (codepoint <= 0x7ff) {
        out[0] = (tp_u8)(0xc0 | (codepoint >> 6));
        out[1] = (tp_u8)(0x80 | (codepoint & 0x3f));

        size = 2;
    } else if (codepoint <= 0xffff) {
        out[0] = (tp_u8)(0xe0 | (codepoint >> 12));
        out[1] = (tp_u8)(0x80 | ((codepoint >> 6) & 0x3f));
        out[2] = (tp_u8)(0x80 | (codepoint & 0x3f));

        size = 3;
    } else if (codepoint <= 0x10fff) {
        out[0] = (tp_u8)(0xf0 | (codepoint >> 18));
        out[1] = (tp_u8)(0x80 | ((codepoint >> 12) & 0x3f));
        out[2] = (tp_u8)(0x80 | ((codepoint >> 6) & 0x3f));
        out[3] = (tp_u8)(0x80 | (codepoint & 0x3f));

        size = 4;
    }

    return size;
}

static tp_u32 _tp_utf8_decode(tp_u8* str, tp_u64 cap, tp_u32* out) {
    tp_u8 first_byte = str[0];
    tp_u32 len = _tp_utf8_lengths[first_byte >> 3];

    if (len == 0 || len > cap) { return 0; }

    tp_u32 codepoint = (tp_u32)(
        first_byte & _tp_utf8_first_byte_masks[len]
    );
    codepoint <<= 18;

    switch (len) {
        case 4: codepoint |= ((tp_u32)str[3] & 0x3f);
        // fallthrough
        case 3: codepoint |= (((tp_u32)str[2] & 0x3f) << 6);
        // fallthrough
        case 2: codepoint |= (((tp_u32)str[1] & 0x3f) << 12);
        default: break;
    }

    codepoint >>= _tp_utf8_final_shifts[len];
    *out = codepoint;

    return len;
}

////////////////////////////////////////////////////////////////////////////////
// 
// String functions
// 
////////////////////////////////////////////////////////////////////////////////

tp_string8 tp_str8_from_cstr(tp_u8* cstr) {
    tp_u8* start = cstr;

    for (; *cstr != 0; cstr += 1);

    return (tp_string8) {
        .str = start,
        .size = (tp_u64)(cstr - start)
    };
}

static tp_string8 _tp_str8_copy(_tp_arena* arena, tp_string8 str) {
    if (str.size == 0) {
        return (tp_string8){ 0 };
    }

    tp_string8 out = {
        .str = _TP_PUSH_ARRAY_NZ(arena, tp_u8, str.size),
        .size = str.size,
    };

    memcpy(out.str, str.str, out.size);

    return out;
}

static tp_string8 _tp_str8_substr(tp_string8 base, tp_u64 start, tp_u64 end) {
    end = _TP_MIN(base.size, end);
    start = _TP_MIN(end, start);

    return (tp_string8) {
        .str = base.str + start,
        .size = end - start
    };
}

// Returns the first index of the character `c` in the string, or `str.size` if
// the character is not in the string
//
// Only works with ASCII strings
static tp_u64 _tp_str8_index(tp_string8 str, tp_u8 c) {
    tp_u64 i = 0;

    for (; i < str.size; i++) {
        if (str.str[i] == c) { break; }
    }

    return i;
}

// Given a string longer than `draw_width`, this function tries to find a space
// at which to break the line nicely
//
// Only works with ASCII strings and `draw_width` >= 1
static tp_u64 _tp_str8_break_pos(tp_string8 line, tp_u32 draw_width) {
    tp_u64 width = _TP_MIN(line.size, draw_width);

    for (
        tp_i64 candidate_pos = (tp_i64)width - 1;
        candidate_pos >= 0;
        candidate_pos--
    ) {
        if (line.str[candidate_pos] == ' ') {
            return (tp_u64)candidate_pos;
        }
    }

    return width > 0 ? width - 1 : 0;
}

// Returns a substring of `str` such that it has been scrolled `scroll` rows
// vertically on a display area of `draw_width` columns
//
// Writes actual lines found to `scroll_in_out` so that this function can be 
// used to measure the height of ASCII text as well
//
// Only works with ASCII strings using '\n' as newlines
static tp_string8 _tp_str8_scroll_substr(
    tp_string8 text, tp_u32* scroll_in_out, tp_u32 draw_width
) {
    tp_u32 offset = 0;
    tp_u64 end = 0;

    // Loops once per visual line in `text`
    for (
        tp_u64 start = 0;
        offset < *scroll_in_out && text.size > 0;
        offset++, start = end + 1,
        text = _tp_str8_substr(text, start, text.size)
    ) {
        // Try to find an `end` pos that completes the visual line
        end = _tp_str8_index(text, '\n');

        if (end > draw_width) {
            end = _tp_str8_break_pos(text, draw_width);
            //end = end > 0 ? end - 1 : 0;
        }
    }

    // This means the maximum scroll still shows on line
    if (text.size == 0 && offset > 0) {
        offset--;
    }

    *scroll_in_out = offset;
    return text;
}

// Note(Ian) I know there are a million things incorrect with assuming the
// number of codepoints is the width of a string of text, but I am not about to
// put half of HarfBuzz in the silly terminal plotting library to accurately 
// center text
static tp_u32 _tp_str8_width(tp_string8 str) {
    return _tp_utf32_from_utf8_size(str);
}

////////////////////////////////////////////////////////////////////////////////
// 
// Color functions
// 
////////////////////////////////////////////////////////////////////////////////

#define _TP_ANSI_RESET "\x1b[0m"
#define _TP_ANSI_FG_TEMP "\x1b[38;2;000;000;000m"
#define _TP_ANSI_BG_TEMP "\x1b[48;2;000;000;000m"
#define _TP_ANSI_COL_SIZE (sizeof(_TP_ANSI_FG_TEMP) - 1)

// These are from the pico-8 color palette
static const tp_rgb8 _tp_palette[] = {
    { 0x29, 0xad, 0xff },
    { 0xff, 0x00, 0x4d },
    { 0x00, 0xe4, 0x36 },
    { 0xff, 0xa3, 0x00 },
    { 0xff, 0x77, 0xa8 },
    { 0xff, 0xec, 0x27 },
    { 0x83, 0x76, 0x9c },
    { 0x00, 0x87, 0x51 },
    { 0x7e, 0x25, 0x53 },
    { 0xff, 0xf1, 0xe8 },
};

static tp_b32 _tp_rgb8_eq(tp_rgb8 a, tp_rgb8 b) {
    return a.r == b.r && a.g == b.g && a.b == b.b;
}

// Writes the ANSI escape sequence to encode a color change to `col` in `out`
// `out` must have `_TP_ANSI_COL_SIZE` bytes
static void _tp_ansi_from_rgb8(tp_rgb8 col, tp_b32 fg, tp_u8* out) {
    if (fg) {
        memcpy(out, _TP_ANSI_FG_TEMP, _TP_ANSI_COL_SIZE);
    } else {
        memcpy(out, _TP_ANSI_BG_TEMP, _TP_ANSI_COL_SIZE);
    }

    out[7] = '0' + col.r / 100;
    out[8] = '0' + (col.r / 10) % 10;
    out[9] = '0' + col.r % 10;

    out[11] = '0' + col.g / 100;
    out[12] = '0' + (col.g / 10) % 10;
    out[13] = '0' + col.g % 10;

    out[15] = '0' + col.b / 100;
    out[16] = '0' + (col.b / 10) % 10;
    out[17] = '0' + col.b % 10;
}

////////////////////////////////////////////////////////////////////////////////
// 
// Figure implementation
// 
////////////////////////////////////////////////////////////////////////////////

typedef enum {
    _TP_DRAW_NONE = 0,
    _TP_DRAW_SCATTER,
    _TP_DRAW_LINES,
} _tp_draw_cmd_kind;

typedef struct {
    tp_u32 num_points;

    tp_f64* xs;
    tp_f64* ys;

    tp_rgb8 col;
} _tp_info_pointslike;

typedef struct _tp_draw_cmd {
    struct _tp_draw_cmd* next;

    tp_string8 label;

    _tp_draw_cmd_kind kind;

    union {
        _tp_info_pointslike scatter;
        _tp_info_pointslike lines;
    } info;
} _tp_draw_cmd;

typedef struct {
    tp_axes_flags flags;

    tp_string8 xlabel;
    tp_string8 ylabel;
    tp_string8 title;

    tp_u32 palette_index;
    tp_rgb8 bg_col;

    // If both `xmin` and `xmax` are 0, the x bounds will fit to the data
    tp_f64 xmin;
    tp_f64 xmax;

    // If both `ymin` and `ymax` are 0, the y bounds will fit to the data
    tp_f64 ymin;
    tp_f64 ymax;

    tp_u32 num_xticks;
    tp_u32 num_yticks;

    tp_f64* xticks;
    tp_f64* yticks;

    tp_u32 desired_xtick_gap;
    tp_u32 desired_ytick_gap;

    tp_f64 legend_pos_x;
    tp_f64 legend_pos_y;

    _tp_draw_cmd* first_draw;
    _tp_draw_cmd* last_draw;
} _tp_axes;

typedef struct tp_figure {
    _tp_arena* arena;

    tp_u32 subplot_rows;
    tp_u32 subplot_cols;

    tp_f64* width_fractions;
    tp_f64* height_fractions;

    // 0 will default to the available terminal width
    tp_u32 char_width;
    // 0 will default to the available terminal width
    tp_u32 char_height;

    tp_i32 width_offset;
    tp_i32 height_offset;

    tp_raster_type raster_type;

    tp_b8 monochrome;

    // Padding between axes
    tp_u32 padding;

    // Margin around entire figure
    tp_u32 margin;

    tp_string8 title;

    // Stored row-major
    _tp_axes* axes;
} tp_figure;

static tp_figure* _tp_fig_init(
    _tp_arena* arena, const tp_figure_desc* fig_desc
) {
    tp_figure_desc desc = { 0 };
    if (fig_desc != NULL) {
        desc = *fig_desc;
    }

    if (
        desc.subplot_rows > TP_MAX_SUBPLOT_ROWS || 
        desc.subplot_cols > TP_MAX_SUBPLOT_COLS
    ) {
        TP_WARN(
            "[term-plot Warning] "
            "Clamping figure subplot rows and columns to maximum. "
            "If this is an issue, consider changing `TP_MAX_SUBPLOT_ROWS` "
            "and/or `TP_MAX_SUBPLOT_COLS` to a higher number.\n"
        );
    }

    tp_figure* fig = _TP_PUSH_STRUCT(arena, tp_figure);

    *fig = (tp_figure){
        .arena = arena,

        .subplot_rows = _TP_CLAMP(desc.subplot_rows, 1, TP_MAX_SUBPLOT_ROWS),
        .subplot_cols = _TP_CLAMP(desc.subplot_cols, 1, TP_MAX_SUBPLOT_COLS),

        .char_width = desc.char_width,
        .char_height = desc.char_height,

        .width_offset = desc.char_width_offset,
        .height_offset = desc.char_height_offset,

        .raster_type = desc.raster_type,

        .monochrome = desc.monochrome,

        .padding = desc.override_padding ? desc.custom_padding : 1,
        .margin = desc.override_margin ? desc.custom_margin : 1,

        .title = _tp_str8_copy(arena, desc.title),
    };

    fig->axes = _TP_PUSH_ARRAY(
        arena, _tp_axes, fig->subplot_rows * fig->subplot_cols
    );

    fig->width_fractions = _TP_PUSH_ARRAY_NZ(arena, tp_f64, fig->subplot_cols);
    fig->height_fractions = _TP_PUSH_ARRAY_NZ(arena, tp_f64, fig->subplot_rows);

    tp_f64 width_ratio_sum = 0.0;
    for (tp_u32 i = 0; i < fig->subplot_cols; i++) {
        width_ratio_sum += desc.width_ratios[i];
    }

    if (width_ratio_sum == 0) {
        tp_f64 def = 1.0 / (tp_f64)fig->subplot_cols;

        for (tp_u32 i = 0; i < fig->subplot_cols; i++) {
            fig->width_fractions[i] = def; 
        }
    } else {
        for (tp_u32 i = 0; i < fig->subplot_cols; i++) {
            fig->width_fractions[i] = desc.width_ratios[i] / width_ratio_sum;
        }
    }

    tp_f64 height_ratio_sum = 0.0;
    for (tp_u32 i = 0; i < fig->subplot_rows; i++) {
        height_ratio_sum += desc.height_ratios[i];
    }

    if (height_ratio_sum == 0) {
        tp_f64 def = 1.0 / (tp_f64)fig->subplot_rows;

        for (tp_u32 i = 0; i < fig->subplot_rows; i++) {
            fig->height_fractions[i] = def; 
        }
    } else {
        for (tp_u32 i = 0; i < fig->subplot_rows; i++) {
            fig->height_fractions[i] = desc.height_ratios[i] / height_ratio_sum;
        }
    }

    return fig;
}

tp_figure* tp_begin(const tp_figure_desc* fig_desc) {
    _tp_arena* arena = _tp_arena_create(
        TP_MEM_RESERVE_SIZE, TP_MEM_COMMIT_SIZE
    );

    return _tp_fig_init(arena, fig_desc);
}

void tp_reset(tp_figure* fig, const tp_figure_desc* fig_desc) {
    _tp_arena* arena = fig->arena;
    _tp_arena_clear(arena);

    fig = _tp_fig_init(arena, fig_desc);
}

void tp_end(tp_figure* fig) {
    if (fig == NULL) { return; }

    _tp_arena_destroy(fig->arena);
}

void tp_setup_axes(
    tp_figure* fig, tp_u32 suplot_row, tp_u32 suplot_col,
    const tp_axes_desc* desc
) {
    if (fig == NULL || desc == NULL) { return; }

    if (suplot_row >= fig->subplot_rows || suplot_col >= fig->subplot_cols) {
        TP_WARN(
            "[term-plot Warning] "
            "Ignoring out of bounds call to `tp_setup_axes`.\n"
        );

        return;
    }

    _tp_axes* axes = fig->axes + (suplot_row * fig->subplot_cols + suplot_col);

    // Not recreating the entirety of the axes struct in case there are 
    // already registered draw commands

    axes->flags = desc->flags;

    axes->xlabel = _tp_str8_copy(fig->arena, desc->xlabel);
    axes->ylabel = _tp_str8_copy(fig->arena, desc->ylabel);
    axes->title = _tp_str8_copy(fig->arena, desc->title);

    axes->bg_col = desc->bg_col;

    axes->xmin = desc->xmin;
    axes->xmax = desc->xmax;
    axes->ymin = desc->ymin;
    axes->ymax = desc->ymax;

    if (desc->num_xticks > 0 && desc->xticks != NULL) {
        axes->num_xticks = desc->num_xticks;
        axes->xticks = _TP_PUSH_ARRAY_NZ(fig->arena, tp_f64, axes->num_xticks);
        memcpy(axes->xticks, desc->xticks, sizeof(tp_f64) * axes->num_xticks);
    }

    if (desc->num_yticks > 0 && desc->yticks != NULL) {
        axes->num_yticks = desc->num_yticks;
        axes->yticks = _TP_PUSH_ARRAY_NZ(fig->arena, tp_f64, axes->num_yticks);
        memcpy(axes->yticks, desc->yticks, sizeof(tp_f64) * axes->num_yticks);
    }

    axes->desired_xtick_gap = desc->desired_xtick_gap;
    axes->desired_ytick_gap = desc->desired_ytick_gap;

    axes->legend_pos_x = _TP_CLAMP(desc->legend_pos_x, 0.0, 1.0);
    axes->legend_pos_y = _TP_CLAMP(desc->legend_pos_y, 0.0, 1.0);
}

// This will return `user_col` if it is non-zero, otherwise it will return the
// next palette color for the axes
static tp_rgb8 _tp_get_draw_col(_tp_axes* axes, tp_rgb8 user_col) {
    tp_rgb8 out = user_col;

    if (_tp_rgb8_eq(user_col, (tp_rgb8){ 0 })) {
        out = _tp_palette[axes->palette_index];

        axes->palette_index = (axes->palette_index + 1) %
            _TP_ARR_LEN(_tp_palette);
    } else {
        out = user_col;
    }

    return out;
}

static void _tp_plot_pointslike(
    tp_figure* fig,
    tp_u32 subplot_row, tp_u32 subplot_col,
    _tp_draw_cmd_kind kind,
    const tp_points_desc* points_desc
) {
    if (fig == NULL || points_desc == NULL) { return; }
    if (
        subplot_row >= fig->subplot_rows ||
        subplot_col >= fig->subplot_cols ||
        points_desc->ys == NULL
    ) {
        TP_WARN(
            "[term-plot Warning] "
            "Ignoring invalid plotting command. Check for out of bounds axes "
            "and/or invalid data pointers\n"
        );

        return;
    }

    _tp_axes* axes = fig->axes + (
        subplot_row * fig->subplot_cols + subplot_col
    );

    _tp_info_pointslike pointslike = (_tp_info_pointslike){
        .num_points = points_desc->num_points,

        .xs = _TP_PUSH_ARRAY_NZ(fig->arena, tp_f64, points_desc->num_points),
        .ys = _TP_PUSH_ARRAY_NZ(fig->arena, tp_f64, points_desc->num_points),

        .col = _tp_get_draw_col(axes, points_desc->col),
    };

    if (points_desc->xs == NULL) {
        for (tp_u32 i = 0; i < pointslike.num_points; i++) {
            pointslike.xs[i] = (tp_f64)i;
        }
    } else {
        memcpy(
            pointslike.xs, points_desc->xs,
            sizeof(tp_f64) * pointslike.num_points
        );
    }

    memcpy(
        pointslike.ys, points_desc->ys,
        sizeof(tp_f64) * pointslike.num_points
    );

    _tp_draw_cmd* cmd = _TP_PUSH_STRUCT_NZ(fig->arena, _tp_draw_cmd);

    *cmd = (_tp_draw_cmd){
        .kind = kind,

        .label = _tp_str8_copy(fig->arena, points_desc->label),

        // Note(Ian) this is definitely a bit of a hack, but if all the infos
        // are in the same union, than any `_tp_info_pointslike` in that union
        // will occupy the same place in memory
        .info.scatter = pointslike
    };

    _TP_SLL_PUSH_BACK(axes->first_draw, axes->last_draw, cmd);
}

void tp_plot_scatter(
    tp_figure* fig, tp_u32 subplot_row, tp_u32 subplot_col, 
    const tp_points_desc* points
) {
    _tp_plot_pointslike(
        fig, subplot_row, subplot_col, _TP_DRAW_SCATTER, points
    );
}

void tp_plot_lines(
    tp_figure* fig, tp_u32 subplot_row, tp_u32 subplot_col, 
    const tp_points_desc* points
) {
    _tp_plot_pointslike(
        fig, subplot_row, subplot_col, _TP_DRAW_LINES, points
    );
}

////////////////////////////////////////////////////////////////////////////////
// 
// Figure layout
// 
////////////////////////////////////////////////////////////////////////////////

// One for the text, one for padding
// Used for figure and axes titles
#define _TP_TITLE_ROWS 2

// Percent of terminal size that will pad on each side
// Value between 0 and 0.5
#define _TP_HELP_PADDING 0.1f

typedef struct {
    // Total drawable area
    // Stored row-major, only the first (fig->subplot_rows * fig->subplot_cols)
    // elements are used
    _tp_rect_u32 drawable[TP_MAX_SUBPLOTS];

    // Area of the actual graph
    // Stored row-major, only the first (fig->subplot_rows * fig->subplot_cols)
    // elements are used
    _tp_rect_u32 graphable[TP_MAX_SUBPLOTS];

    _tp_rect_u32 help_area;
    _tp_rect_u32 help_text;
} _tp_fig_layout;

typedef struct {
    tp_u32 top, bottom, left, right;
} _tp_fixed_size;

// When doing layout, some parts of the figure are allowed to grow and other 
// are fixed. This function calculates the fixed dimensions for a given set of
// axes in the figure
static _tp_fixed_size _tp_axes_fixed_size(
    tp_figure* fig,
    tp_u32 subplot_row, tp_u32 subplot_col
) {
    if (
        subplot_row >= fig->subplot_rows ||
        subplot_col >= fig->subplot_cols
    ) {
        return (_tp_fixed_size){ 0 };
    }

    tp_u32 axes_index = subplot_row * fig->subplot_cols + subplot_col;
    _tp_axes* axes = fig->axes + axes_index;

    _tp_fixed_size size = {
        // (y label & pad) + (y nums + pad) + y axis
        .left = 2 + (TP_Y_AXIS_NUM_CHARS + 1) + 1,

        // (title & y scale & pad)
        .top = _TP_TITLE_ROWS,

        // (x label & x scale & pad) + x nums + x axis
        .bottom = 2 + 1 + 1,
    };

    if (axes->ylabel.size == 0) { size.left--; }
    if (axes->flags & TP_AXES_NO_YNUMS) { size.left -= TP_Y_AXIS_NUM_CHARS; }

    if (axes->flags & TP_AXES_NO_XNUMS) { size.bottom--; }

    return size;
}

// Fills in `_tp_fig_layout` with the current layout given `draw_area` 
// This function ignores fig->char_width/char_height, so callers need to 
// compute `draw_area` externally from the figure size and current terminal 
// size
// 
// Returns true if there is enough space
static tp_b32 _tp_layout_axes(
    tp_figure* fig, _tp_fig_layout* layout,
    _tp_rect_u32 fig_area,
    tp_b32 interactive, _tp_rect_u32 total_area
) {
    tp_u32 fixed_x = 2 * fig->margin + (fig->subplot_cols - 1) * fig->padding;
    tp_u32 fixed_y = 2 * fig->margin + (fig->subplot_rows - 1) * fig->padding;

    if (fig->title.size > 0) {
        fixed_y += _TP_TITLE_ROWS; 
    }

    if (fig_area.w <= fixed_x || fig_area.h <= fixed_y) {
        return _TP_FALSE;
    }

    tp_u32 remaining_width = fig_area.w - fixed_x;
    tp_u32 remaining_height = fig_area.h - fixed_y;

    _tp_fixed_size fixed_sizes[TP_MAX_SUBPLOT_ROWS * TP_MAX_SUBPLOT_COLS];

    for (tp_u32 row = 0; row < fig->subplot_rows; row++) {
        for (tp_u32 col = 0; col < fig->subplot_cols; col++) {
            tp_u32 idx = col + row * fig->subplot_cols;
            fixed_sizes[idx] = _tp_axes_fixed_size(fig, row, col);
        }
    }

    // Required fixed width for each columns
    tp_u32 fixed_widths[TP_MAX_SUBPLOT_COLS] = { 0 };

    // Required fixed height for each row
    tp_u32 fixed_heights[TP_MAX_SUBPLOT_COLS] = { 0 };

    for (tp_u32 col = 0; col < fig->subplot_cols; col++) {
        tp_u32 max_width = 0;

        for (tp_u32 row = 0; row < fig->subplot_rows; row++) {
            tp_u32 idx = col + row * fig->subplot_cols;

            max_width = _TP_MAX(
                max_width,
                fixed_sizes[idx].left + fixed_sizes[idx].right
            );
        }

        fixed_widths[col] = max_width;
    }

    for (tp_u32 row = 0; row < fig->subplot_rows; row++) {
        tp_u32 max_height = 0;

        for (tp_u32 col = 0; col < fig->subplot_cols; col++) {
            tp_u32 idx = col + row * fig->subplot_cols;

            max_height = _TP_MAX(
                max_height,
                fixed_sizes[idx].top + fixed_sizes[idx].bottom
            );
        }

        fixed_heights[row] = max_height;
    }

    tp_u32 widths[TP_MAX_SUBPLOT_COLS] = { 0 };
    tp_u32 heights[TP_MAX_SUBPLOT_COLS] = { 0 };

    // TODO: better distribution of area than flooring
    for (tp_u32 x = 0; x < fig->subplot_cols; x++) {
        widths[x] = (tp_u32)floor(
            (tp_f64)remaining_width * fig->width_fractions[x]
        );

        if (widths[x] <= fixed_widths[x]) {
            return _TP_FALSE;
        }
    }

    for (tp_u32 y = 0; y < fig->subplot_rows; y++) {
        heights[y] = (tp_u32)floor(
            (tp_f64)remaining_height * fig->height_fractions[y]
        );

        if (heights[y] < fixed_heights[y]) {
            return _TP_FALSE;
        }
    }

    memset(layout, 0, sizeof(_tp_fig_layout));

    tp_u32 cur_x = fig->margin;
    for (tp_u32 col = 0; col < fig->subplot_cols; col++) {
        tp_u32 cur_y = _TP_TITLE_ROWS + fig->margin;

        for (tp_u32 row = 0; row < fig->subplot_rows; row++) {
            tp_u32 idx = col + row * fig->subplot_cols;

            layout->drawable[idx] = (_tp_rect_u32){
                .x = cur_x + fig_area.x,
                .y = cur_y + fig_area.y,
                .w = widths[col],
                .h = heights[row],
            };

            _tp_fixed_size fs = fixed_sizes[idx];
            
            layout->graphable[idx] = (_tp_rect_u32){
                .x = cur_x + fig_area.x + fs.left,
                .y = cur_y + fig_area.y + fs.top,
                .w = widths[col] - (fs.left + fs.right),
                .h = heights[row] - (fs.top + fs.bottom),
            };

            cur_y += heights[row] + fig->padding;
        }

        cur_x += widths[col] + fig->padding;
    }

    if (interactive) {
        tp_f64 help_fraction = 1.0 - 2.0 * _TP_HELP_PADDING;

        layout->help_area = (_tp_rect_u32){
            .x = total_area.x + (tp_u32)((tp_f64)total_area.w * _TP_HELP_PADDING),
            .y = total_area.y + (tp_u32)((tp_f64)total_area.h * _TP_HELP_PADDING),
            .w = (tp_u32)((tp_f64)total_area.w * help_fraction),
            .h = (tp_u32)((tp_f64)total_area.h * help_fraction),
        };

        if (layout->help_area.w <= 4 || layout->help_area.h <= 2) { 
            return _TP_FALSE;
        }

        layout->help_text = (_tp_rect_u32){
            .x = layout->help_area.x + 2,
            .y = layout->help_area.y + 1,
            .w = layout->help_area.w - 4,
            .h = layout->help_area.h - 2,
        };
    }

    return _TP_TRUE;
}

////////////////////////////////////////////////////////////////////////////////
// 
// Draw target functions
// 
////////////////////////////////////////////////////////////////////////////////

typedef struct {
    tp_u32 width, height;

    // UTF-32 grid of codepoints
    // Row-major of size (width x height)
    tp_u32* codepoints;

    // Foreground colors
    // Row-major of size (width x height)
    tp_rgb8* fg_cols;

    // Background colors
    // Row-major of size (width x height)
    tp_rgb8* bg_cols;

    // A bitmask used for coloring of characters, stored row-major. 
    //
    // This is here because certain raster backends will draw to sub-character
    // units, while coloring can only happen on a per-character basis. The
    // bitmask helps these more advanced rasters keep track of the characters
    // that they have hit
    tp_u64* col_bitmask;
} _tp_draw_target;

static void _tp_draw_target_clear(_tp_draw_target* dt);

static _tp_draw_target _tp_draw_target_create(
    _tp_arena* arena, _tp_dim_u32 dim
) {
    tp_u32 size = dim.width * dim.height;

    _tp_draw_target out = {
        .width = dim.width,
        .height = dim.height,

        .codepoints = _TP_PUSH_ARRAY_NZ(arena, tp_u32, size),
        .fg_cols = _TP_PUSH_ARRAY_NZ(arena, tp_rgb8, size),
        .bg_cols = _TP_PUSH_ARRAY_NZ(arena, tp_rgb8, size),
        .col_bitmask = _TP_PUSH_ARRAY_NZ(arena, tp_u64, (size + 63) / 64),
    };

    _tp_draw_target_clear(&out);
    
    return out;
}

static void _tp_draw_target_clear(_tp_draw_target* dt) {
    tp_u32 size = dt->width * dt->height;

    for (tp_u32 i = 0; i < size; i++) {
        dt->codepoints[i] = (tp_u32)' ';
    }

    for (tp_u32 i = 0; i < size; i++) {
        dt->fg_cols[i] = (tp_rgb8){ 255, 255, 255 };
    }

    for (tp_u32 i = 0; i < size; i++) {
        dt->bg_cols[i] = (tp_rgb8){ 0, 0, 0 };
    }

    memset(dt->col_bitmask, 0, sizeof(tp_u64) * ((size + 63) / 64));
}

// Returns the number of bytes it would take to encode the draw target
static tp_u64 _tp_draw_target_encode_size(
    _tp_draw_target* dt,
    tp_newline_style newline_style, tp_b8 trailing_newline,
    tp_b8 with_color
) {
    if (dt->width == 0 || dt->height == 0) {
        return 0;
    }

    // Primary utf8 stream size
    tp_u64 size = _tp_utf8_from_utf32_size(
        dt->codepoints, dt->width * dt->height
    );

    // Newline size
    size +=
        (newline_style == TP_NEWLINE_LF ? 1 : 2) *
        (trailing_newline ? dt->height : dt->height - 1);

    // Ansi color sizes
    if (with_color) {
        // Setup size (foreground + background)
        size += 2 * _TP_ANSI_COL_SIZE;

        tp_rgb8 prev_fg = dt->fg_cols[0];
        tp_rgb8 prev_bg = dt->bg_cols[0];

        for (tp_u32 i = 1; i < dt->width * dt->height; i++) {
            if (!_tp_rgb8_eq(prev_fg, dt->fg_cols[i])) {
                size += _TP_ANSI_COL_SIZE;
                prev_fg = dt->fg_cols[i];
            }

            if (!_tp_rgb8_eq(prev_bg, dt->bg_cols[i])) {
                size += _TP_ANSI_COL_SIZE;
                prev_bg = dt->bg_cols[i];
            }
        }

        size += sizeof(_TP_ANSI_RESET) - 1;
    }

    return size;
}

// Encodes the draw_target to a utf8 code with ansi codes
static void _tp_draw_target_encode(
    _tp_draw_target* dt,
    tp_newline_style newline_style, tp_b8 trailing_newline,
    tp_b8 with_color, tp_u8* out
) {
    if (dt->width == 0 || dt->height == 0) {
        return;
    }

    tp_u64 pos = 0;

    if (with_color) {
        _tp_ansi_from_rgb8(dt->fg_cols[0], _TP_TRUE, out + pos);
        pos += _TP_ANSI_COL_SIZE;

        _tp_ansi_from_rgb8(dt->bg_cols[0], _TP_FALSE, out + pos);
        pos += _TP_ANSI_COL_SIZE;
    }

    tp_rgb8 prev_fg = dt->fg_cols[0];
    tp_rgb8 prev_bg = dt->bg_cols[0];

    for (tp_u32 y = 0; y < dt->height; y++) {
        for (tp_u32 x = 0; x < dt->width; x++) {
            tp_u32 index = x + y * dt->width;

            if (with_color) {
                tp_rgb8 fg = dt->fg_cols[index];
                if (!_tp_rgb8_eq(prev_fg, fg)) {
                    _tp_ansi_from_rgb8(fg, _TP_TRUE, out + pos);
                    pos += _TP_ANSI_COL_SIZE;
                    prev_fg = fg;
                }

                tp_rgb8 bg = dt->bg_cols[index];
                if (!_tp_rgb8_eq(prev_bg, bg)) {
                    _tp_ansi_from_rgb8(bg, _TP_FALSE, out + pos);
                    pos += _TP_ANSI_COL_SIZE;
                    prev_bg = bg;
                }
            }

            tp_u32 cp_len = _tp_utf8_encode(dt->codepoints[index], out + pos);
            pos += cp_len;
        }

        if (y < dt->height - 1) {
            switch (newline_style) {
                case TP_NEWLINE_LF: {
                    out[pos++] = '\n';
                } break;

                case TP_NEWLINE_CRLF: {
                    out[pos++] = '\r';
                    out[pos++] = '\n';
                } break;
            }
        }
    }

    if (with_color) {
        memcpy(out + pos, _TP_ANSI_RESET, sizeof(_TP_ANSI_RESET) - 1);
        out += sizeof(_TP_ANSI_RESET) - 1;
    }

    if (trailing_newline) {
        switch (newline_style) {
            case TP_NEWLINE_LF: {
                out[pos++] = '\n';
            } break;

            case TP_NEWLINE_CRLF: {
                out[pos++] = '\r';
                out[pos++] = '\n';
            } break;
        }
    }
}

// Colors the foreground in the given area in accordance with the `col_bitmask`
// inside the draw target. 
//
// Only looks at the first `area.w * area.h` bits within the `col_bitmask`
static void _tp_draw_target_color_fg(
    _tp_draw_target* dt, tp_rgb8 fg, _tp_rect_u32 area
) {
    tp_u32 num = (area.w * area.h + 63) / 64;

    for (tp_u32 i = 0; i < num; i++) {
        tp_u64 cur_bits = dt->col_bitmask[i];

        while (cur_bits > 0) {
            tp_u32 bit_pos = 63 - _tp_clz_u64(cur_bits);
            cur_bits &= ~((tp_u64)1 << bit_pos);

            tp_u32 index = (i * 64) + bit_pos;

            div_t pos = div((tp_i32)index, (tp_i32)area.w);
            tp_u32 x = (tp_u32)pos.rem;
            tp_u32 y = (tp_u32)pos.quot;

            tp_u32 out_index = (x + area.x) + (y + area.y) * dt->width;
            tp_rgb8 existing = dt->fg_cols[out_index];

            dt->fg_cols[out_index] = (tp_rgb8){
                (tp_u8)_TP_MIN(0xff, (tp_u32)existing.r + fg.r),
                (tp_u8)_TP_MIN(0xff, (tp_u32)existing.g + fg.g),
                (tp_u8)_TP_MIN(0xff, (tp_u32)existing.b + fg.b),
            };
        }
    }
}

////////////////////////////////////////////////////////////////////////////////
// 
// Raster backend implementations
// 
////////////////////////////////////////////////////////////////////////////////

static void _tp_braille_draw_clear(
    _tp_draw_target* dt, _tp_rect_u32 graphable
) {
    for (tp_u32 ly = 0; ly < graphable.h; ly++) {
        for (tp_u32 lx = 0; lx < graphable.w; lx++) {
            tp_u32 index = (graphable.x + lx) + (graphable.y + ly) * dt->width;

            dt->codepoints[index] = 0x2800;
        }
    }
}

static void _tp_braille_draw_point(
    _tp_draw_target* dt, _tp_rect_u32 graphable,
    tp_i32 dot_x, tp_i32 dot_y
) {
    // Note(Ian) Bounds checking is done in the drawing code. It does not need
    // to be done in the raster backend

    static const tp_u8 braille_pattern[] = {
        0x1, 0x8,
        0x2, 0x10,
        0x4, 0x20,
        0x40, 0x80,
    };

    tp_u32 char_x = (tp_u32)dot_x / 2;
    tp_u32 char_y = (tp_u32)dot_y / 4;

    tp_u32 lx = (tp_u32)dot_x % 2;
    tp_u32 ly = (tp_u32)dot_y % 4;

    tp_u32 index = (graphable.x + char_x) + (graphable.y + char_y) * dt->width;
    dt->codepoints[index] |= braille_pattern[lx + ly * 2];

    tp_u32 bit_index = char_x + char_y * graphable.w;
    dt->col_bitmask[bit_index / 64] |= (tp_u64)1 << (bit_index % 64);
}

static void _tp_ascii_draw_clear(_tp_draw_target* dt, _tp_rect_u32 graphable) {
    for (tp_u32 ly = 0; ly < graphable.h; ly++) {
        for (tp_u32 lx = 0; lx < graphable.w; lx++) {
            tp_u32 index = (graphable.x + lx) + (graphable.y + ly) * dt->width;

            dt->codepoints[index] = ' ';
        }
    }
}

static void _tp_ascii_draw_point(
    _tp_draw_target* dt, _tp_rect_u32 graphable,
    tp_i32 x, tp_i32 y
) {
    // Note(Ian) Bounds checking is done in the drawing code. It does not need
    // to be done in the raster backend

    tp_u32 index = (graphable.x + (tp_u32)x) +
        (graphable.y + (tp_u32)y) * dt->width;

    dt->codepoints[index] = (tp_u32)'#';

    tp_u32 bit_index = (tp_u32)x + (tp_u32)y * graphable.w;
    dt->col_bitmask[bit_index / 64] |= (tp_u64)1 << (bit_index % 64);
}

////////////////////////////////////////////////////////////////////////////////
// 
// Draw context functions --- Primary graph rendering
// 
////////////////////////////////////////////////////////////////////////////////

typedef void (_tp_draw_clear_func)(_tp_draw_target* dt, _tp_rect_u32 graphable);

// This function does not have to do bounds checking, that it done beforehand
typedef void (_tp_draw_point_func)(
    _tp_draw_target* dt, _tp_rect_u32 graphable,
    tp_i32 x, tp_i32 y
);

typedef struct {
    tp_f64 xmin, xmax;
    tp_f64 ymin, ymax;
} _tp_axes_bounds;

static const _tp_axes_bounds _tp_def_axes_bounds = {
    .xmin = INFINITY, .xmax = -INFINITY,
    .ymin = INFINITY, .ymax = -INFINITY,
};

typedef struct {
    // How many times more dense the raster grid is from the character grid
    // For example, braille's `raster_xmult` and `raster_ymult` would equal 2
    // and 4 respectively
    tp_u32 raster_xmult;
    tp_u32 raster_ymult;

    _tp_draw_clear_func* raster_clear;
    _tp_draw_point_func* raster_point;

    // Stored row-major, only the first (fig->subplot_rows * fig->subplot_cols)
    // elements are used
    _tp_axes_bounds bounds[TP_MAX_SUBPLOTS];
} _tp_draw_context;

static _tp_axes_bounds _tp_pointslike_bounds(
    const _tp_info_pointslike* pointslike
) {
    _tp_axes_bounds cur = _tp_def_axes_bounds;

    for (tp_u32 i = 0; i < pointslike->num_points; i++) {
        tp_f64 x = pointslike->xs[i];
        tp_f64 y = pointslike->ys[i];

        if (!isfinite(x) || !isfinite(y)) { continue; }

        cur.xmin = _TP_MIN(cur.xmin, x);
        cur.xmax = _TP_MAX(cur.xmax, x);

        cur.ymin = _TP_MIN(cur.ymin, y);
        cur.ymax = _TP_MAX(cur.ymax, y);
    }

    if (cur.xmin == cur.xmax) {
        cur.xmin -= 0.5;
        cur.xmax += 0.5;
    }

    if (cur.ymin == cur.ymax) {
        cur.ymin -= 0.5;
        cur.ymax += 0.5;
    }

    tp_f64 xdim = cur.xmax - cur.xmin;
    tp_f64 ydim = cur.ymax - cur.ymin;

    tp_f64 xmargin = xdim * 0.05;
    tp_f64 ymargin = ydim * 0.05;

    cur.xmin -= xmargin;
    cur.xmax += xmargin;
    cur.ymin -= ymargin;
    cur.ymax += ymargin;

    return cur;
}

static void _tp_expand_bounds(
    _tp_axes_bounds* bounds, const _tp_draw_cmd* cmd
) {
    _tp_axes_bounds cur = _tp_def_axes_bounds;

    switch (cmd->kind) {
        case _TP_DRAW_NONE: break;

        case _TP_DRAW_LINES: {
            cur = _tp_pointslike_bounds(&cmd->info.lines);
        } break;
            
        case _TP_DRAW_SCATTER: {
            cur = _tp_pointslike_bounds(&cmd->info.scatter);
        } break;
    }

    bounds->xmin = _TP_MIN(bounds->xmin, cur.xmin);
    bounds->xmax = _TP_MAX(bounds->xmax, cur.xmax);
    bounds->ymin = _TP_MIN(bounds->ymin, cur.ymin);
    bounds->ymax = _TP_MAX(bounds->ymax, cur.ymax);
}

// Computes the bounds for each subplot in the figure and write the results to 
// `draw_context`
static void _tp_compute_bounds(
    const tp_figure* fig, _tp_draw_context* draw_context
) {
    for (tp_u32 i = 0; i < fig->subplot_rows * fig->subplot_cols; i++) {
        _tp_axes* axes = fig->axes + i;

        tp_b8 override_x = axes->xmin == 0.0 && axes->xmax == 0.0;
        tp_b8 override_y = axes->ymin == 0.0 && axes->ymax == 0.0;

        draw_context->bounds[i] = (_tp_axes_bounds){
            .xmin = axes->xmin, .xmax = axes->xmax,
            .ymin = axes->ymin, .ymax = axes->ymax,
        };

        if (override_x || override_y) {
            _tp_axes_bounds computed = _tp_def_axes_bounds;

            if (axes->first_draw == NULL) {
                computed = (_tp_axes_bounds){
                    .xmin = 0.0, .xmax = 1.0,
                    .ymin = 0.0, .ymax = 1.0,
                };
            } else {
                for (
                    _tp_draw_cmd* cmd = axes->first_draw;
                    cmd != NULL; cmd = cmd->next
                ) {
                    _tp_expand_bounds(&computed, cmd);
                }
            }

            if (override_x) {
                draw_context->bounds[i].xmin = computed.xmin;
                draw_context->bounds[i].xmax = computed.xmax;
            }

            if (override_y) {
                draw_context->bounds[i].ymin = computed.ymin;
                draw_context->bounds[i].ymax = computed.ymax;
            }
        }
    }
}

// For each of the bounds in the draw context, this function will ensure that
// min < max for xmin, xmax, ymin, and ymax. It will also ensure all bounds are
// finite
static void _tp_ensure_bound_properties(
    const tp_figure* fig, _tp_draw_context* context
) {
    for (tp_u32 row = 0; row < fig->subplot_rows; row++) {
        for (tp_u32 col = 0; col < fig->subplot_cols; col++) {
            tp_u32 index = col + row * fig->subplot_cols;
            _tp_axes_bounds* bounds = context->bounds + index;

            if (!isfinite(bounds->xmin) || !isfinite(bounds->xmax)) {
                bounds->xmin = 0.0;
                bounds->xmax = 1.0;
            }

            if (!isfinite(bounds->ymin) || !isfinite(bounds->ymax)) {
                bounds->ymin = 0.0;
                bounds->ymax = 1.0;
            }

            if (bounds->xmax < bounds->xmin) {
                tp_f64 temp = bounds->xmin;
                bounds->xmin = bounds->xmax;
                bounds->xmax = temp;
            }

            if (bounds->ymax < bounds->ymin) {
                tp_f64 temp = bounds->ymin;
                bounds->ymin = bounds->ymax;
                bounds->ymax = temp;
            }
        }
    }
}

static void _tp_draw_context_init(
    const tp_figure* fig, _tp_draw_context* draw_context
) {
    memset(draw_context, 0, sizeof(_tp_draw_context));

    switch (fig->raster_type) {
        case TP_RASTER_BRAILLE: {
            *draw_context = (_tp_draw_context){ 
                .raster_xmult = 2,
                .raster_ymult = 4,

                .raster_clear = _tp_braille_draw_clear,
                .raster_point = _tp_braille_draw_point,
            };
        } break;

        case TP_RASTER_ASCII: {
            *draw_context = (_tp_draw_context){ 
                .raster_xmult = 1,
                .raster_ymult = 1,

                .raster_clear = _tp_ascii_draw_clear,
                .raster_point = _tp_ascii_draw_point,
            };
        } break;

        case _TP_RASTER_COUNT: break;
    }

    _tp_compute_bounds(fig, draw_context);
    _tp_ensure_bound_properties(fig, draw_context);
}

typedef struct {
    tp_f64 xscale;
    tp_f64 yscale;
    tp_f64 xoff;
    tp_f64 yoff;
} _tp_bound_transforms;

// Computes transform parameters such that 
//
// x * xscale + xoff
// y * yscale + yoff
//
// transform a given (x, y) from graph space to dot space, where dot space is
// +y down and generally a direct factor of the character dimensions of the 
// draw area
static _tp_bound_transforms _tp_get_bound_transforms(
    const _tp_axes_bounds* bounds,
    tp_f64 xdots, tp_f64 ydots
) {
    tp_f64 xscale = xdots / (bounds->xmax - bounds->xmin);
    tp_f64 yscale = -(ydots / (bounds->ymax - bounds->ymin));

    tp_f64 xoff = -bounds->xmin * xscale;
    tp_f64 yoff = -bounds->ymax * yscale;

    return (_tp_bound_transforms){
        .xscale = xscale,
        .yscale = yscale,
        .xoff = xoff,
        .yoff = yoff,
    };
}

static void _tp_draw_scatter(
    _tp_draw_target* dt,
    const _tp_draw_context* context,
    const _tp_info_pointslike* pointslike,
    const _tp_bound_transforms* bt,
    _tp_rect_u32 graphable
) {
    tp_i32 xmax = (tp_i32)(graphable.w * context->raster_xmult);
    tp_i32 ymax = (tp_i32)(graphable.h * context->raster_ymult);

    for (tp_u32 i = 0; i < pointslike->num_points; i++) {
        tp_f64 x = pointslike->xs[i];
        tp_f64 y = pointslike->ys[i];

        if (!isfinite(x) || !isfinite(y)) { continue; }

        tp_i32 dot_x = (tp_i32)(x * bt->xscale + bt->xoff);
        tp_i32 dot_y = (tp_i32)(y * bt->yscale + bt->yoff);

        if (0 <= dot_x && dot_x < xmax && 0 <= dot_y && dot_y < ymax) {
            context->raster_point(dt, graphable, dot_x, dot_y);
        }
    }
}

typedef struct {
    tp_i32 x0, y0, x1, y1;
} _tp_clipped_line;

// Liang-Barsky algorithm
//
// Returns false if the line is completely outside the viewport
// The viewport is assumed to be from (0, 0) to (xmax, ymax)
static tp_b32 _tp_clip_line(
    tp_i32 xmax, tp_i32 ymax,
    _tp_clipped_line* line
) {
    // Liang-Barsky clips to <= xmax or ymax, reducing by one to avoid hitting
    // the bounds of the drawable area
    xmax--; ymax--;

    tp_i32 dx = line->x1 - line->x0;
    tp_i32 dy = line->y1 - line->y0;

    tp_i32 q0 = line->x0;
    tp_i32 q1 = xmax - line->x0;
    tp_i32 q2 = line->y0;
    tp_i32 q3 = ymax - line->y0;

    if ((dx == 0 && (q0 < 0 || q1 < 0)) || (dy == 0 && (q2 < 0 || q3 < 0))) {
        return _TP_FALSE;
    }

    tp_f64 t0 = 0.0, t1 = 1.0;

    if (dx != 0) {
        tp_f64 r0 = (tp_f64)q0 / -dx;
        tp_f64 r1 = (tp_f64)q1 / dx;

        if (dx > 0) {
            t0 = _TP_MAX(t0, r0);
            t1 = _TP_MIN(t1, r1);
        } else {
            t0 = _TP_MAX(t0, r1);
            t1 = _TP_MIN(t1, r0);
        }
    }

    if (dy != 0) {
        tp_f64 r2 = (tp_f64)q2 / -dy;
        tp_f64 r3 = (tp_f64)q3 / dy;

        if (dy > 0) {
            t0 = _TP_MAX(t0, r2);
            t1 = _TP_MIN(t1, r3);
        } else {
            t0 = _TP_MAX(t0, r3);
            t1 = _TP_MIN(t1, r2);
        }
    }

    // Start point is greater than end point
    if (t0 > t1) { return _TP_FALSE; }

    line->x1 = line->x0 + (tp_i32)(t1 * dx);
    line->y1 = line->y0 + (tp_i32)(t1 * dy);
    line->x0 = line->x0 + (tp_i32)(t0 * dx);
    line->y0 = line->y0 + (tp_i32)(t0 * dy);

    // Note(Ian) I had some edge cases that hit x <= 0, so I am doing this as a
    // precaution. I am not sure if the original issue was with my 
    // implementation of the algorithm or with floating point rounding
    line->x0 = _TP_CLAMP(line->x0, 0, xmax);
    line->y0 = _TP_CLAMP(line->y0, 0, ymax);
    line->x1 = _TP_CLAMP(line->x1, 0, xmax);
    line->y1 = _TP_CLAMP(line->y1, 0, ymax);

    return _TP_TRUE;
}

static void _tp_draw_lines(
    _tp_draw_target* dt,
    const _tp_draw_context* context,
    const _tp_info_pointslike* pointslike,
    const _tp_bound_transforms* bt,
    _tp_rect_u32 graphable
) {
    tp_i32 xmax = (tp_i32)(graphable.w * context->raster_xmult);
    tp_i32 ymax = (tp_i32)(graphable.h * context->raster_ymult);

    tp_f64 x0f = pointslike->xs[0];
    tp_f64 y0f = pointslike->ys[0];
    tp_b32 p0_finite = isfinite(x0f) && isfinite(y0f);

    tp_i32 x0 = (tp_i32)(x0f * bt->xscale + bt->xoff);
    tp_i32 y0 = (tp_i32)(y0f * bt->yscale + bt->yoff);

    for (tp_u32 i = 1; i < pointslike->num_points; i++) {
        tp_f64 x1f = pointslike->xs[i];
        tp_f64 y1f = pointslike->ys[i];
        tp_b32 p1_finite = isfinite(x1f) && isfinite(y1f);

        tp_i32 x1 = (tp_i32)(x1f * bt->xscale + bt->xoff);
        tp_i32 y1 = (tp_i32)(y1f * bt->yscale + bt->yoff);

        if (!p0_finite || !p1_finite) {
            goto loop_end;
        }

        _tp_clipped_line clipped = { x0, y0, x1, y1 };
        if (!_tp_clip_line(xmax, ymax, &clipped)) {
            goto loop_end;
        }

        tp_i32 dx = _TP_ABS(clipped.x1 - clipped.x0);
        tp_i32 dy = _TP_ABS(clipped.y1 - clipped.y0);
        tp_i32 sx = clipped.x0 < clipped.x1 ? 1 : -1;
        tp_i32 sy = clipped.y0 < clipped.y1 ? 1 : -1;

        tp_i32 x = clipped.x0;
        tp_i32 y = clipped.y0;

        tp_i32 err = (dx > dy ? dx : -dy) / 2;
        for (tp_u32 worstcase = 0; worstcase < 0xffffff; worstcase++) {
            context->raster_point(dt, graphable, x, y);

            if (x == clipped.x1 && y == clipped.y1) { break; }

            tp_i32 new_err = err;
            if (err > -dx) { 
                new_err -= dy;
                x += sx;
            }

            if (err < dy) {
                new_err += dx;
                y += sy;
            }

            err = new_err;
        }

    loop_end:
        x0f = x1f;
        y0f = y1f;
        x0 = x1;
        y0 = y1;
        p0_finite = p1_finite;
    }
}

////////////////////////////////////////////////////////////////////////////////
// 
// High level drawing functions
// 
////////////////////////////////////////////////////////////////////////////////

// Draws the given text horizontally centered within the draw area at
// the given y offset
//
// If there is not enough space to fit the text, it will be clipped and show 
// the first `area.w` codepoints
static void _tp_draw_hcenter_text(
    _tp_draw_target* dt, _tp_rect_u32 area,
    tp_string8 text, tp_u32 y_off, tp_rgb8 fg_col
) {
    if (text.size == 0) { return; }

    y_off = _TP_MIN(y_off, area.h - 1);

    tp_u32 text_width = _tp_str8_width(text);
    tp_u32 fig_mid = area.w / 2;

    tp_u32 draw_offset = text_width / 2 > fig_mid ?
        0 : fig_mid - text_width / 2;
    text_width = _TP_MIN(text_width, area.w - draw_offset);

    tp_u32* out_codes = dt->codepoints + (
        (area.x + draw_offset) + (area.y + y_off) * dt->width
    );

    _tp_utf32_from_utf8(text, out_codes, text_width);

    for (tp_u32 i = 0; i < text_width; i++) {
        tp_u32 index = (area.x + draw_offset + i) +
            (area.y + y_off) * dt->width;

        dt->fg_cols[index] = fg_col;
    }
}

// Draws the given text vertically centered within the draw area at the given
// x offset
//
// If there is not enough space to fit the text, it will be clipped and show 
// the first `area.h` codepoints
static void _tp_draw_vcenter_text(
    _tp_draw_target* dt, _tp_rect_u32 area,
    tp_string8 text, tp_u32 x_off, tp_rgb8 fg_col
) {
    if (text.size == 0) { return; }

    x_off = _TP_MIN(x_off, area.w - 1);

    tp_u32 text_height = _tp_str8_width(text);
    tp_u32 fig_mid = area.h / 2;

    tp_u32 draw_offset = text_height / 2 > fig_mid ?
        0 : fig_mid - text_height / 2;
    text_height = _TP_MIN(text_height, area.h - draw_offset);

    tp_u64 byte_pos = 0;
    tp_u32 cur_len = 1;
    for (
        tp_u32 y_off = 0;
        y_off < text_height && byte_pos < text.size && cur_len > 0;
        y_off++, byte_pos += cur_len
    ) {
        tp_u32 codepoint = ' ';
        cur_len = _tp_utf8_decode(
            text.str + byte_pos, text.size - byte_pos, &codepoint
        );

        tp_u32 index = (area.x + x_off) +
            (area.y + draw_offset + y_off) * dt->width;

        dt->codepoints[index] = codepoint;
        dt->fg_cols[index] = fg_col;
    }
}

static _tp_dim_u32 _tp_calc_draw_size(tp_figure* fig, tp_b32 clamp_to_term) {
    _tp_dim_u32 fig_size = { fig->char_width, fig->char_height };
    _tp_dim_u32 term_size = _tp_get_termsize();

    if (fig_size.width == 0 && fig_size.height == 0) {
        fig_size = term_size;
    }

    fig_size.width = (tp_u32)_TP_MAX(
        0, (tp_i32)fig_size.width + fig->width_offset
    );

    fig_size.height = (tp_u32)_TP_MAX(
        0, (tp_i32)fig_size.height + fig->height_offset
    );

    if (clamp_to_term) {
        fig_size.width = _TP_MIN(fig_size.width, term_size.width);
        fig_size.height = _TP_MIN(fig_size.height, term_size.height);
    }

    return fig_size;
}

static tp_f64* _tp_compute_auto_ticks(
    _tp_arena* arena, tp_f64 start, tp_f64 end,
    tp_u32 desired_count, tp_u32* count
) {
    if (start == end) { 
        *count = 0;
        return NULL;
    }

    if (end < start) {
        tp_f64 temp = start;
        start = end;
        end = temp;
    }

    tp_f64 unrounded_step = (end - start) / (tp_f64)desired_count;

    tp_f64 step_base = pow(10.0, floor(log10(unrounded_step)));

    tp_u32 factors[] = { 1, 2, 5, 10 };
    tp_f64 step = step_base;

    for (tp_u32 i = 0; i < _TP_ARR_LEN(factors); i++) {
        tp_f64 s = step_base * factors[i];

        if (_TP_ABS(s - unrounded_step) < _TP_ABS(step - unrounded_step)) {
            step = s;
        }
    }

    tp_f64 tick_base = start - fmod(start, step);

    *count = (tp_u32)ceil((end-tick_base) / step);

    // Sometimes, tick_base will be less than start
    // This does not really matter, because the tick drawing will skip OOB 
    // ticks, but I figure I might as well filter it here. 
    if (tick_base < start) {
        *count -= 1;
        tick_base += step;
    }

    tp_f64* ticks = _TP_PUSH_ARRAY(arena, tp_f64, *count);

    for (tp_u32 i = 0; i < *count; i++) {
        ticks[i] = tick_base + (tp_f64)i * step;
    }

    return ticks;
}

// Formats numbers to be displayed in a string of a desired length
//  
// `fmt` must be some variation of "%*.*g"
static tp_i32 _tp_format_num(
    tp_u8* num_cstr, const char* fmt, tp_i32 width, tp_f64 x
) {
    // This is kind of a stupid way to do this, but I do not have the patience 
    // right now to think of something better
    for (tp_i32 prec = width - 1; prec >= 0; prec--) {
        tp_i32 len = TP_SNPRINTF(
            (char*)num_cstr, (tp_u32)width + 1,
            fmt, width, prec, x
        );

        if (len == width) {
            return len;
        }
    }

    return -1;
}

#define _TP_AXIS_NUM_CHARS _TP_MAX(TP_X_AXIS_NUM_CHARS, TP_Y_AXIS_NUM_CHARS)

static tp_f64 _tp_offset_ticks(tp_f64* ticks, tp_u32 num_ticks, tp_b32 yaxis) {
    if (num_ticks <= 0) { return 0.0; }

    tp_u8 str0[_TP_AXIS_NUM_CHARS + 1] = { 0 };
    tp_u8 str1[_TP_AXIS_NUM_CHARS + 1] = { 0 };

    tp_i32 width = yaxis ? TP_Y_AXIS_NUM_CHARS : TP_X_AXIS_NUM_CHARS;

    tp_i32 len0 = _tp_format_num(str0, "%*.*g", width, ticks[0]);
    for (tp_u32 i = 1; i < num_ticks; i++) {
        tp_i32 len1 = _tp_format_num(str1, "%*.*g", width, ticks[i]);

        if (len0 != len1) { goto loop_end;}

        tp_b32 equal = _TP_TRUE;
        for (tp_i32 j = 0; j < len0; j++) {
            if (str0[j] != str1[j]) { 
                equal = _TP_FALSE;
                break;
            }
        }

        if (equal) { 
            return ticks[0];
        }

loop_end:
        len0 = len1;
        memcpy(str0, str1, sizeof(str0));
    }

    return 0.0;
}

static void _tp_draw_legend(
    const _tp_axes* axes, _tp_draw_target* dt,
    _tp_rect_u32 graphable
) {
    tp_u32 legend_width = 0;
    tp_u32 legend_height = 0;

    for (_tp_draw_cmd* cmd = axes->first_draw; cmd != NULL; cmd = cmd->next) {
        if (cmd->label.size > 0) {
            tp_u32 cur_width = _tp_str8_width(cmd->label);

            legend_width = _TP_MAX(legend_width, cur_width + 1);
            legend_height++;
        }
    }

    if (legend_width == 0 || legend_height == 0) {
        return;
    }

    legend_width = _TP_MIN(legend_width, graphable.w);
    legend_height = _TP_MIN(legend_height, graphable.h);

    tp_u32 leftover_x = graphable.w - legend_width;
    tp_u32 leftover_y = graphable.h - legend_height;

    tp_u32 offset_x = (tp_u32)((tp_f64)leftover_x * axes->legend_pos_x);
    tp_u32 offset_y = (tp_u32)((tp_f64)leftover_y * axes->legend_pos_y);

    tp_u32 y = graphable.y + offset_y;
    for (
        _tp_draw_cmd* cmd = axes->first_draw;
        cmd != NULL && y < graphable.y + graphable.h;
        cmd = cmd->next
    ) {
        if (cmd->label.size == 0) { continue; }

        tp_u32 sym = (tp_u32)' ';
        tp_rgb8 fg_col = { 255, 255, 255 };

        switch (cmd->kind) {
            case _TP_DRAW_NONE: break;

            case _TP_DRAW_SCATTER: {
                sym = (tp_u32)'*';
                fg_col = cmd->info.scatter.col;
            } break;

            case _TP_DRAW_LINES: {
                sym = (tp_u32)'-';
                fg_col = cmd->info.lines.col;
            } break;
        }

        tp_u32 draw_start = (graphable.x + offset_x) + y * dt->width;

        dt->codepoints[draw_start] = sym;
        dt->fg_cols[draw_start] = fg_col;

        draw_start++;

        tp_u32 width = _tp_utf32_from_utf8(
            cmd->label, dt->codepoints + draw_start, legend_width - 1
        );

        for (tp_u32 i = 0; i < width; i++) {
            dt->fg_cols[draw_start + i] = (tp_rgb8){ 255, 255, 255 };
        }

        y++;
    }
}

static void _tp_draw_axes(
    const tp_figure* fig, _tp_draw_target* dt, 
    tp_u32 axes_row, tp_u32 axes_col,
    const _tp_fig_layout* layout,
    const _tp_draw_context* context
) {
    tp_u32 axes_index = axes_col + axes_row * fig->subplot_cols;
    const _tp_axes* axes = fig->axes + axes_index;

    _tp_rect_u32 drawable = layout->drawable[axes_index];
    _tp_rect_u32 graphable = layout->graphable[axes_index];
    _tp_axes_bounds bounds = context->bounds[axes_index];

    _tp_draw_hcenter_text(
        dt, drawable, axes->title, 0, (tp_rgb8){ 255, 255, 255}
    );
    
    tp_u32 origin = 0x2517; // '┗'
    tp_u32 xbar = 0x2501; // '━'
    tp_u32 ybar = 0x2503; // '┃'
    tp_u32 xtick = 0x252f; // '┯'
    tp_u32 ytick = 0x2528; // '┨'

    if (fig->raster_type == TP_RASTER_ASCII) {
        origin = (tp_u32)'o';
        xbar = (tp_u32)'-';
        ybar = (tp_u32)'|';
        xtick = (tp_u32)'+';
        ytick = (tp_u32)'+';
    }

    // This is the horizontal position that the y axis is drawn to
    tp_u32 yaxis_x = graphable.x >= 1 ? graphable.x - 1 : 0;

    // This is the vertical position that the x axis is drawn to
    tp_u32 xaxis_y = _TP_MIN(
        graphable.y + graphable.h,
        drawable.y + drawable.h - 1
    );

    // Drawing base axes
    {
        for (tp_u32 ly = 0; ly < graphable.h; ly++) {
            tp_u32 index = yaxis_x + (graphable.y + ly) * dt->width;
            dt->codepoints[index] = ybar;
        }

        for (tp_u32 lx = 0; lx < graphable.w + 1; lx++) {
            tp_u32 index = (yaxis_x + lx) + xaxis_y * dt->width;
            dt->codepoints[index] = xbar;
        }

        tp_u32 origin_index = yaxis_x + xaxis_y * dt->width; 
        dt->codepoints[origin_index] = origin;
    }

    if (axes->xlabel.size > 0) {
        _tp_rect_u32 xlabel_area = {
            .x = graphable.x, .w = graphable.w,
            .y = drawable.y, .h = drawable.h,
        };

        _tp_draw_hcenter_text(
            dt, xlabel_area, axes->xlabel, xaxis_y + 2,
            (tp_rgb8){ 200, 200, 200 }
        );
    }

    if (axes->ylabel.size > 0) {
        _tp_rect_u32 ylabel_area = {
            .x = drawable.x, .w = drawable.w,
            .y = graphable.y, .h = graphable.h
        };

        _tp_draw_vcenter_text(
            dt, ylabel_area, axes->ylabel, 0,
            (tp_rgb8){ 200, 200, 200 }
        );
    }

    // Axis transforms (for x and y ticks)
    _tp_bound_transforms ax_t = _tp_get_bound_transforms(
        &bounds, graphable.w, graphable.h
    );

    tp_b8 has_xticks = (axes->flags & TP_AXES_NO_XTICKS) != TP_AXES_NO_XTICKS;
    tp_b8 has_yticks = (axes->flags & TP_AXES_NO_YTICKS) != TP_AXES_NO_YTICKS;
    tp_b8 has_xnums = (axes->flags & TP_AXES_NO_XNUMS) != TP_AXES_NO_XNUMS;
    tp_b8 has_ynums = (axes->flags & TP_AXES_NO_YNUMS) != TP_AXES_NO_YNUMS;

    // Used to allocate the automatic ticks
    _tp_arena_temp temp_arena = _tp_arena_temp_begin(fig->arena);

    // Drawing x ticks
    if (has_xticks || has_xnums) {
        tp_u32 num_xticks = axes->num_xticks;
        tp_f64* xticks = axes->xticks;

        if (num_xticks == 0 || xticks == NULL) {
            tp_u32 desired_gap = axes->desired_xtick_gap == 0 ?
                14 : axes->desired_xtick_gap;

            xticks = _tp_compute_auto_ticks(
                temp_arena.arena, bounds.xmin, bounds.xmax,
                graphable.w / desired_gap, &num_xticks
            );
        }

        tp_f64 xtick_off = _tp_offset_ticks(xticks, num_xticks, _TP_FALSE);
        tp_u32 prev_draw_end_x = 0;

        // +1 for null terminator
        tp_u8 num_cstr[TP_X_AXIS_NUM_CHARS + 1] = { 0 };

        for (tp_u32 i = 0; i < num_xticks; i++) {
            tp_i32 x = (tp_i32)(xticks[i] * ax_t.xscale + ax_t.xoff);

            if (x < 0 || x > (tp_i32)graphable.w) { continue; }

            if (has_xticks) {
                tp_u32 index = (graphable.x + (tp_u32)x) + xaxis_y * dt->width;
                dt->codepoints[index] = xtick;
            }

            if (has_xnums) {
                tp_i32 written = _tp_format_num(
                    num_cstr, "%*.*g", TP_X_AXIS_NUM_CHARS, xticks[i] - xtick_off
                );
                if (written <= 0 || written > TP_X_AXIS_NUM_CHARS) { continue; }

                tp_i32 width = TP_X_AXIS_NUM_CHARS;
                for (tp_i32 j = 0; j < written && num_cstr[j] == ' '; j++) {
                    width--;
                }

                tp_i32 unclamped_start_x = (tp_i32)graphable.x + x - width/2;
                tp_u32 draw_start_x = (tp_u32)_TP_MAX(
                    unclamped_start_x, (tp_i32)drawable.x
                );

                if (
                    draw_start_x <= prev_draw_end_x + 1 ||
                    (tp_u32)width > drawable.x + drawable.w - draw_start_x
                ) {
                    continue; 
                }

                tp_u32 draw_start = draw_start_x + (xaxis_y + 1) * dt->width;
                for (tp_u32 j = 0; j < (tp_u32)width; j++) {
                    dt->codepoints[draw_start + j] =
                        num_cstr[TP_X_AXIS_NUM_CHARS - width + (tp_i32)j];
                }

                prev_draw_end_x = draw_start_x + (tp_u32)width;
            }
        }

        if (has_xnums && xtick_off != 0.0) {
            // +/- + x. + 10 digits + e+/-123 + '\0'
            tp_u8 offset_str[1 + 2 + 10 + 5 + 1] = { 0 };
            tp_i32 width = (tp_i32)_TP_MIN(sizeof(offset_str) - 1, graphable.w);

            tp_i32 len = _tp_format_num(offset_str, "%+*.*e", width, xtick_off);
            if (len > 0) {
                tp_string8 str = {
                    .str = offset_str,
                    .size = (tp_u64)len
                };

                while (str.size > 0 && str.str[0] == ' ') {
                    str.str++;
                    str.size--;
                }

                tp_u32 draw_start =
                    (graphable.x + graphable.w - (tp_u32)str.size) +
                    (xaxis_y + 2) * dt->width;

                for (tp_u64 i = 0; i < str.size; i++) {
                    dt->codepoints[draw_start + i] = str.str[i];
                }
            }
        }
    }

    // Drawing y ticks
    if (has_yticks || has_ynums) {
        tp_u32 num_yticks = axes->num_yticks;
        tp_f64* yticks = axes->yticks;

        if (num_yticks == 0 || yticks == NULL) {
            tp_u32 desired_gap = axes->desired_ytick_gap == 0 ?
                4 : axes->desired_ytick_gap;

            yticks = _tp_compute_auto_ticks(
                temp_arena.arena, bounds.ymin, bounds.ymax,
                graphable.h / desired_gap, &num_yticks
            );
        }

        tp_f64 ytick_off = _tp_offset_ticks(yticks, num_yticks, _TP_TRUE);
        tp_u32 draw_num_start = yaxis_x >= drawable.x + TP_Y_AXIS_NUM_CHARS + 1
            ? yaxis_x - TP_Y_AXIS_NUM_CHARS - 1 : drawable.x;

        // +1 for null terminator
        tp_u8 num_cstr[TP_Y_AXIS_NUM_CHARS + 1] = { 0 };

        for (tp_u32 i = 0; i < num_yticks; i++) {
            tp_i32 y = (tp_i32)(yticks[i] * ax_t.yscale + ax_t.yoff);

            if (y < 0 || y >= (tp_i32)graphable.h) { continue; }

            if (has_yticks) {
                tp_u32 index = yaxis_x + (graphable.y + (tp_u32)y) * dt->width;
                dt->codepoints[index] = ytick;
            }

            if (has_ynums) {
                tp_i32 written = _tp_format_num(
                    num_cstr, "%*.*g", TP_Y_AXIS_NUM_CHARS,
                    yticks[i] - ytick_off
                );
                if (written <= 0 || written > TP_Y_AXIS_NUM_CHARS) { continue; }

                tp_u32 draw_start = draw_num_start +
                    (graphable.y + (tp_u32)y) * dt->width;

                for (tp_i32 j = 0; j < written; j++) {
                    dt->codepoints[draw_start + (tp_u32)j] = num_cstr[j];
                }
            }
        }

        if (has_ynums && ytick_off != 0.0) {
            // +/- + x. + 10 digits + e+/-123 + '\0'
            tp_u8 offset_str[1 + 2 + 10 + 5 + 1] = { 0 };
            tp_i32 width = (tp_i32)_TP_MIN(sizeof(offset_str) - 1, graphable.w);

            tp_i32 len = _tp_format_num(offset_str, "%+*.*e", width, ytick_off);
            if (len > 0) {
                tp_string8 str = {
                    .str = offset_str,
                    .size = (tp_u64)len
                };

                while (str.size > 0 && str.str[0] == ' ') {
                    str.str++;
                    str.size--;
                }

                tp_u32 draw_start = (drawable.x) + (drawable.y + 1) * dt->width;

                for (tp_u64 i = 0; i < str.size; i++) {
                    dt->codepoints[draw_start + i] = str.str[i];
                }
            }
        }
    }

    _tp_arena_temp_end(temp_arena);

    context->raster_clear(dt, graphable);

    for (tp_u32 ly = 0; ly < graphable.h; ly++) {
        for (tp_u32 lx = 0; lx < graphable.w; lx++) {
            tp_u32 index = (graphable.x + lx) + (graphable.y + ly) * dt->width;

            dt->bg_cols[index] = axes->bg_col;
            dt->fg_cols[index] = (tp_rgb8){ 0 };
        }
    }

    _tp_bound_transforms transforms = _tp_get_bound_transforms(
        &bounds,
        context->raster_xmult * graphable.w,
        context->raster_ymult * graphable.h
    );

    if (!fig->monochrome) {
        memset(dt->col_bitmask, 0, (graphable.w * graphable.h + 7) / 8);
    }

    for (_tp_draw_cmd* cmd = axes->first_draw; cmd != NULL; cmd = cmd->next) {
        tp_b8 color_pass = !fig->monochrome;
        tp_rgb8 fg_col = { 0 };

        switch (cmd->kind) {
            case _TP_DRAW_NONE: break;

            case _TP_DRAW_SCATTER: {
                fg_col = cmd->info.scatter.col;

                _tp_draw_scatter(
                    dt, context,
                    &cmd->info.scatter, &transforms, graphable
                );
            } break;

            case _TP_DRAW_LINES: {
                fg_col = cmd->info.lines.col;

                _tp_draw_lines(
                    dt, context,
                    &cmd->info.lines, &transforms, graphable
                );
            } break;
        }

        if (color_pass) {
            _tp_draw_target_color_fg(dt, fg_col, graphable);

            memset(dt->col_bitmask, 0, (graphable.w * graphable.h + 7) / 8);
        }
    }

    if ((axes->flags & TP_AXES_LEGEND) == TP_AXES_LEGEND) {
        _tp_draw_legend(axes, dt, graphable);
    }
}

static void _tp_draw_figure(
    const tp_figure* fig, _tp_draw_target* dt,
    const _tp_fig_layout* layout, const _tp_draw_context* context,
    _tp_rect_u32 area
) {
    _tp_draw_hcenter_text(
        dt, area, fig->title, fig->margin,
        (tp_rgb8){ 255, 255, 255 }
    );

    for (tp_u32 row = 0; row < fig->subplot_rows; row++) {
        for (tp_u32 col = 0; col < fig->subplot_cols; col++) {
            _tp_draw_axes(fig, dt, row, col, layout, context);
        }
    }
}

////////////////////////////////////////////////////////////////////////////////
// 
// Static rendering functions
// 
////////////////////////////////////////////////////////////////////////////////

tp_string8 tp_render_utf8(
    tp_figure* fig,
    tp_newline_style newline_style, tp_b32 trailing_newline,
    const tp_allocator* allocator
) {
    tp_string8 out = { 0 };

    _tp_arena_temp temp_arena = _tp_arena_temp_begin(fig->arena);

    _tp_dim_u32 fig_size = _tp_calc_draw_size(fig, _TP_FALSE);
    _tp_rect_u32 draw_area = {
        .w = fig_size.width,
        .h = fig_size.height,
    };

    _tp_draw_target draw_target = _tp_draw_target_create(
        temp_arena.arena, fig_size
    );

    _tp_fig_layout layout;
    if (!_tp_layout_axes(
        fig, &layout, draw_area, _TP_FALSE, (_tp_rect_u32){ 0 }
    )) {
        TP_WARN(
            "[term-plot Warning] "
            "Failed to layout figure, expand figure size to properly render\n"
        );
        goto end;
    }

    _tp_draw_context draw_context = { 0 };
    _tp_draw_context_init(fig, &draw_context);

    _tp_draw_figure(fig, &draw_target, &layout, &draw_context, draw_area);

    tp_u64 rendered_size = _tp_draw_target_encode_size(
        &draw_target, newline_style,
        (tp_b8)trailing_newline, !fig->monochrome
    );

    if (allocator == NULL) {
        out.str = (tp_u8*)malloc(rendered_size);
    } else {
        out.str = (tp_u8*)allocator->alloc_fn(
            rendered_size, allocator->user_data
        );
    }

    if (out.str != NULL) {
        out.size = rendered_size;

        _tp_draw_target_encode(
            &draw_target, newline_style, (tp_b8)trailing_newline,
            !fig->monochrome, out.str
        );
    }

end:
    _tp_arena_temp_end(temp_arena);

    return out;
}

void tp_show(tp_figure* fig, tp_b32 trailing_newline) {
    _tp_arena_temp temp_arena = _tp_arena_temp_begin(fig->arena);

    _tp_dim_u32 fig_size = _tp_calc_draw_size(fig, _TP_FALSE);
    _tp_rect_u32 draw_area = {
        .w = fig_size.width,
        .h = fig_size.height,
    };

    _tp_draw_target draw_target = _tp_draw_target_create(
        temp_arena.arena, fig_size
    );

    _tp_fig_layout layout;
    if (!_tp_layout_axes(
        fig, &layout, draw_area, _TP_FALSE, (_tp_rect_u32){ 0 }
    )) {
        TP_WARN(
            "[term-plot Warning] "
            "Failed to layout figure, expand figure size to properly render\n"
        );
        goto end;
    }

    _tp_draw_context draw_context = { 0 };
    _tp_draw_context_init(fig, &draw_context);

    _tp_draw_figure(fig, &draw_target, &layout, &draw_context, draw_area);

    tp_u64 rendered_size = _tp_draw_target_encode_size(
        &draw_target, TP_NEWLINE_LF,
        (tp_b8)trailing_newline, !fig->monochrome
    );

    tp_string8 rendered = {
        .size = rendered_size,
        .str = _TP_PUSH_ARRAY_NZ(temp_arena.arena, tp_u8, rendered_size),
    };

    _tp_draw_target_encode(
        &draw_target, TP_NEWLINE_LF, (tp_b8)trailing_newline,
        !fig->monochrome, rendered.str
    );

    tp_enable_utf8_output();
    _tp_term_write(rendered);

end:
    _tp_arena_temp_end(temp_arena);
}

void tp_show_and_end(tp_figure* fig, tp_b32 trailing_newline) {
    tp_show(fig, trailing_newline);
    tp_end(fig);
}

////////////////////////////////////////////////////////////////////////////////
// 
// Interactive functions
// 
////////////////////////////////////////////////////////////////////////////////

#if defined(_TP_PLAT_UNKNOWN)

void tp_show_interactive(tp_figure* fig) {
    TP_WARN(
        "[term-plot Warning] "
        "Unable to show figure interactively, unknown platform"
    );

    tp_show(fig, _TP_TRUE);
}

#else 

////////////////////////////////////////////////////////////////////////////////
// 
// Interactive event handling
// 
////////////////////////////////////////////////////////////////////////////////

typedef enum {
    _TP_EVENT_NONE = 0,
    _TP_EVENT_UNKNOWN,

    // In the TUI, multiple different keys can map to the same action, so I am 
    // just processing directly from stdin keys --> actions rather than having
    // two separate passes
    _TP_EVENT_KEY_ACTION,

    _TP_EVENT_MOUSE_DOWN,
    _TP_EVENT_MOUSE_MOVE,
    _TP_EVENT_MOUSE_UP,
    _TP_EVENT_SCROLL_UP,
    _TP_EVENT_SCROLL_DOWN,
} _tp_event_kind;

#define _TP_KEY_ACTION_XLIST \
    X(NONE) \
    X(QUIT) \
    X(HELP) \
    X(CONFIRM) \
    X(CANCEL) \
    X(UP) \
    X(DOWN) \
    X(LEFT) \
    X(RIGHT) \
    X(HARD_UP) \
    X(HARD_DOWN) \
    X(HARD_LEFT) \
    X(HARD_RIGHT) \
    X(PAN_MODE) \
    X(ZOOM_IN) \
    X(ZOOM_OUT) \
    X(ZOOM_IN_BIG) \
    X(ZOOM_OUT_BIG) \
    X(ZOOM_MODE) \
    X(RESET_VIEW)

typedef enum {
#define X(action) _TP_KEY_ACTION_##action, 
    _TP_KEY_ACTION_XLIST
#undef X
} _tp_key_action;

typedef struct {
    _tp_event_kind kind;
    _tp_key_action key_action;

    // (0, 0) based, not 1 based
    tp_u32 mouse_x;
    tp_u32 mouse_y;

    // This is literally the Cb button/modifer code as defined by the xterm 
    // mouse protocol
    //
    // In short, the low two bits encode left middle and right as 0, 1, and 2
    // respectively. Modifiers add +4, +8, +16, and +32. Scrolling adds +64 
    // for up and +65 for down
    tp_u32 mb_bits;
} _tp_event;

static tp_b32 _tp_next_event(_tp_event* event) {
    tp_u8 c = _tp_term_read_char();

    if (c == 0) {
        *event = (_tp_event){ 0 };
        return _TP_FALSE;
    }

    if (c != 0x1b) {
        *event = (_tp_event){
            .kind = _TP_EVENT_KEY_ACTION,
        };

        switch (c) {
            case 'q':
                event->key_action = _TP_KEY_ACTION_QUIT;
                break;

            case '?':
                event->key_action = _TP_KEY_ACTION_HELP;
                break;

            case '\r':
                event->key_action = _TP_KEY_ACTION_CONFIRM;
                break;

            case 'h':
                event->key_action = _TP_KEY_ACTION_LEFT;
                break;
            case 'j':
                event->key_action = _TP_KEY_ACTION_DOWN;
                break;
            case 'k':
                event->key_action = _TP_KEY_ACTION_UP;
                break;
            case 'l':
                event->key_action = _TP_KEY_ACTION_RIGHT;
                break;

            case 'H':
                event->key_action = _TP_KEY_ACTION_HARD_LEFT;
                break;
            case 'J':
                event->key_action = _TP_KEY_ACTION_HARD_DOWN;
                break;
            case 'K':
                event->key_action = _TP_KEY_ACTION_HARD_UP;
                break;
            case 'L':
                event->key_action = _TP_KEY_ACTION_HARD_RIGHT;
                break;

            case 'p':
                event->key_action = _TP_KEY_ACTION_PAN_MODE;
                break;

            case 'i':
                event->key_action = _TP_KEY_ACTION_ZOOM_IN;
                break;
            case 'o':
                event->key_action = _TP_KEY_ACTION_ZOOM_OUT;
                break;
            case 'I':
                event->key_action = _TP_KEY_ACTION_ZOOM_IN_BIG;
                break;
            case 'O':
                event->key_action = _TP_KEY_ACTION_ZOOM_OUT_BIG;
                break;
            case 'z':
                event->key_action = _TP_KEY_ACTION_ZOOM_MODE;
                break;

            case 'r':
            case 'R':
                event->key_action = _TP_KEY_ACTION_RESET_VIEW;
                break;

            default:
                event->kind = _TP_EVENT_UNKNOWN;
                break;
        }

        return _TP_TRUE;
    }

    // Here, the first c is 0x1b
    // Everything beyond this point is some kind of escape code
    c = _tp_term_read_char();

    if (c == 0) {
        *event = (_tp_event){
            .kind = _TP_EVENT_KEY_ACTION,
            .key_action = _TP_KEY_ACTION_CANCEL,
        };

        return _TP_TRUE;
    }

    if (c != '[') { goto unknown; }

    // Here, we are definitely in an escape code and have read "\x1b["
    c = _tp_term_read_char();

    tp_b8 ctrl_arrow = _TP_FALSE, mouse = _TP_FALSE;

    switch (c) {
        case 'A': 
            *event = (_tp_event){
                .kind = _TP_EVENT_KEY_ACTION,
                .key_action = _TP_KEY_ACTION_UP,
            };
            return _TP_TRUE;

        case 'B': 
            *event = (_tp_event){
                .kind = _TP_EVENT_KEY_ACTION,
                .key_action = _TP_KEY_ACTION_DOWN,
            };
            return _TP_TRUE;

        case 'C': 
            *event = (_tp_event){
                .kind = _TP_EVENT_KEY_ACTION,
                .key_action = _TP_KEY_ACTION_RIGHT,
            };
            return _TP_TRUE;

        case 'D': 
            *event = (_tp_event){
                .kind = _TP_EVENT_KEY_ACTION,
                .key_action = _TP_KEY_ACTION_LEFT,
            };
            return _TP_TRUE;

        case '1':
            ctrl_arrow = _TP_TRUE;
            break;

        case '<':
            mouse = _TP_TRUE;
            break;

        default: 
            goto unknown;
    }

    if (ctrl_arrow) {
        if (_tp_term_read_char() != ';') { goto unknown; }
        if (_tp_term_read_char() != '5') { goto unknown; }

        c = _tp_term_read_char();
        *event = (_tp_event){
            .kind = _TP_EVENT_KEY_ACTION,
        };

        switch (c) {
            case 'A':
                event->key_action = _TP_KEY_ACTION_HARD_UP;
                break;
            case 'B':
                event->key_action = _TP_KEY_ACTION_HARD_DOWN;
                break;
            case 'C':
                event->key_action = _TP_KEY_ACTION_HARD_RIGHT;
                break;
            case 'D':
                event->key_action = _TP_KEY_ACTION_HARD_LEFT;
                break;

            default:
                goto unknown;
        }

        return _TP_TRUE;
    }

    if (mouse) {
        tp_u32 cb = 0, cx = 0, cy = 0;

        c = _tp_term_read_char();
        for (; '0' <= c && c <= '9'; c = _tp_term_read_char()) {
            cb *= 10;
            cb += c - '0';
        }

        if (c != ';') { goto unknown; }

        c = _tp_term_read_char();
        for (; '0' <= c && c <= '9'; c = _tp_term_read_char()) {
            cx *= 10;
            cx += c - '0';
        }

        if (c != ';') { goto unknown; }

        c = _tp_term_read_char();
        for (; '0' <= c && c <= '9'; c = _tp_term_read_char()) {
            cy *= 10;
            cy += c - '0';
        }

        if (c != 'm' && c != 'M') { goto unknown; }

        event->mb_bits = cb;
        event->mouse_x = cx - 1;
        event->mouse_y = cy - 1;

        if (c == 'm') {
            event->kind = _TP_EVENT_MOUSE_UP;
            return _TP_TRUE;
        }

        // c must be 'M' here

        tp_u32 scroll = cb & ~((tp_u32)0x3c);
        if (scroll == 64) {
            event->kind = _TP_EVENT_SCROLL_UP;
        } else if (scroll == 65) {
            event->kind = _TP_EVENT_SCROLL_DOWN;
        } else {
            if (cb & (1 << 5)) {
                // +32 means motion
                event->kind = _TP_EVENT_MOUSE_MOVE;
            } else {
                event->kind = _TP_EVENT_MOUSE_DOWN;
            }
        }

        return _TP_TRUE;
    }

unknown:
    *event = (_tp_event){
        .kind = _TP_EVENT_UNKNOWN,
    };
    return _TP_TRUE;
}

////////////////////////////////////////////////////////////////////////////////
// 
// Interactive context functions 
// 
////////////////////////////////////////////////////////////////////////////////

typedef enum {
    _TP_IMODE_NORMAL = 0,
    _TP_IMODE_HELP,
    _TP_IMODE_PAN,
    _TP_IMODE_ZOOM,

    __TP_IMODE_COUNT
} _tp_interact_mode;

typedef struct {
    _tp_interact_mode mode;

    // Used for reset view action
    _tp_axes_bounds orig_bounds[TP_MAX_SUBPLOTS];

    _tp_event_kind last_event_kind;

    tp_u32 focus_row;
    tp_u32 focus_col;

    // 0 -> Initial zoom mode
    // 1 -> First corner confirmed
    tp_u32 zoom_index;
    _tp_v2_f64 zoom_cursor;
    _tp_v2_f64 zoom_box_start;

    tp_u32 help_scroll;

    _tp_v2_f64 drag_start;

    tp_b8 dragging;
    tp_b8 draw_focus;
} _tp_interact_context;

// Transform screen character coordinates to local subplot coordinates
static _tp_v2_f64 _tp_screen_to_plot(
    _tp_v2_f64 pos, _tp_rect_u32 graphable,
    _tp_axes_bounds bounds
) {
    tp_f64 xsize = bounds.xmax - bounds.xmin;
    tp_f64 ysize = bounds.ymax - bounds.ymin;

    return (_tp_v2_f64){
        bounds.xmin + (pos.x - graphable.x) * (xsize / graphable.w),
        bounds.ymax - (pos.y - graphable.y) * (ysize / graphable.h),
    };
}

#define _TP_INTERACT_LITTLE_ZOOM_IN 0.1
#define _TP_INTERACT_LITTLE_ZOOM_OUT (-0.1/0.9)
#define _TP_INTERACT_BIG_ZOOM_IN 0.25
#define _TP_INTERACT_BIG_ZOOM_OUT (-0.25/0.75)

// Zooms in or out of a given subplot
// If x or y zoom_factor is positive, this zooms in
// If x or y zoom_factor is negative, this zooms out
static void _tp_interact_zoom(
    const tp_figure* fig, _tp_draw_context* draw_context,
    tp_u32 subplot_row, tp_u32 subplot_col,
    tp_f64 x_zoom_factor, tp_f64 y_zoom_factor
) {
    tp_u32 row = _TP_MIN(subplot_row, fig->subplot_rows);
    tp_u32 col = _TP_MIN(subplot_col, fig->subplot_cols);

    _tp_axes_bounds* bounds = draw_context->bounds +
        (col + row * fig->subplot_cols);

    tp_f64 xdiff = x_zoom_factor / 2.0 * (bounds->xmax - bounds->xmin);
    tp_f64 ydiff = y_zoom_factor / 2.0 * (bounds->ymax - bounds->ymin);

    bounds->xmin += xdiff;
    bounds->xmax -= xdiff;

    bounds->ymin += ydiff;
    bounds->ymax -= ydiff;
}

// Zooms in while keeping `screen_anchor` in the same on screen location
static void _tp_interact_zoom_anchored(
    const tp_figure* fig, const _tp_fig_layout* layout, 
    _tp_draw_context* draw_context,
    tp_u32 subplot_row, tp_u32 subplot_col,
    tp_f64 x_zoom_factor, tp_f64 y_zoom_factor,
    _tp_v2_f64 screen_anchor
) {
    tp_u32 row = _TP_MIN(subplot_row, fig->subplot_rows);
    tp_u32 col = _TP_MIN(subplot_col, fig->subplot_cols);
    tp_u32 index = col + row * fig->subplot_cols;

    _tp_rect_u32 graphable = layout->graphable[index];
    _tp_axes_bounds* bounds = draw_context->bounds + index;

    _tp_v2_f64 start_pos = _tp_screen_to_plot(
        screen_anchor, graphable, *bounds
    );

    tp_f64 xdiff = x_zoom_factor / 2.0 * (bounds->xmax - bounds->xmin);
    tp_f64 ydiff = y_zoom_factor / 2.0 * (bounds->ymax - bounds->ymin);

    bounds->xmin += xdiff;
    bounds->xmax -= xdiff;
    bounds->ymin += ydiff;
    bounds->ymax -= ydiff;

    _tp_v2_f64 end_pos = _tp_screen_to_plot(
        screen_anchor, graphable, *bounds
    );

    tp_f64 xoff = start_pos.x - end_pos.x;
    tp_f64 yoff = start_pos.y - end_pos.y;

    bounds->xmin += xoff;
    bounds->xmax += xoff;
    bounds->ymin += yoff;
    bounds->ymax += yoff;
}

#define _TP_PAN_AMOUNT 1.0
#define _TP_PAN_BIG_AMOUNT_X 10.0
#define _TP_PAN_BIG_AMOUNT_Y 5.0

// `pan_amount` is in on screen characters
static void _tp_interact_pan_horz(
    const tp_figure* fig, _tp_draw_context* draw_context,
    const _tp_fig_layout* layout,
    tp_u32 subplot_row, tp_u32 subplot_col,
    tp_f64 pan_amount
) {
    tp_u32 row = _TP_MIN(subplot_row, fig->subplot_rows);
    tp_u32 col = _TP_MIN(subplot_col, fig->subplot_cols);
    tp_u32 index = col + row * fig->subplot_cols;

    _tp_rect_u32 graphable = layout->graphable[index];
    _tp_axes_bounds* bounds = draw_context->bounds + index;

    tp_f64 xsize = bounds->xmax - bounds->xmin;
    tp_f64 xdiff = pan_amount * (xsize / (tp_f64)graphable.w);

    bounds->xmin += xdiff;
    bounds->xmax += xdiff;
}

// `pan_amount` is in on screen characters
static void _tp_interact_pan_vert(
    const tp_figure* fig, _tp_draw_context* draw_context,
    const _tp_fig_layout* layout,
    tp_u32 subplot_row, tp_u32 subplot_col,
    tp_f64 pan_amount
) {
    tp_u32 row = _TP_MIN(subplot_row, fig->subplot_rows);
    tp_u32 col = _TP_MIN(subplot_col, fig->subplot_cols);
    tp_u32 index = col + row * fig->subplot_cols;

    _tp_rect_u32 graphable = layout->graphable[index];
    _tp_axes_bounds* bounds = draw_context->bounds + index;

    tp_f64 ysize = bounds->ymax - bounds->ymin;
    tp_f64 ydiff = -pan_amount * (ysize / (tp_f64)graphable.h);

    bounds->ymin += ydiff;
    bounds->ymax += ydiff;
}

// Moves the zoom cursor `step` character units in x, panning the screen as 
// necessary
static void _tp_interact_zoom_cursor_xstep(
    const tp_figure* fig, _tp_draw_context* draw_context,
    const _tp_fig_layout* layout, _tp_interact_context* interact,
    tp_f64 step
) {
    tp_u32 frow = _TP_MIN(interact->focus_row, fig->subplot_rows);
    tp_u32 fcol = _TP_MIN(interact->focus_col, fig->subplot_cols);
    tp_u32 index = fcol + frow * fig->subplot_cols;

    _tp_rect_u32 graphable = layout->graphable[index];
    _tp_axes_bounds* bounds = draw_context->bounds + index;

    tp_f64 xsize = bounds->xmax - bounds->xmin;
    tp_f64 scale = xsize / (tp_f64)graphable.w;

    interact->zoom_cursor.x += scale * step;

    if (interact->zoom_cursor.x < bounds->xmin) {
        tp_f64 diff = interact->zoom_cursor.x - bounds->xmin;
        bounds->xmin += diff;
        bounds->xmax += diff;
    }

    if (interact->zoom_cursor.x > bounds->xmax - 0.5 * scale) {
        tp_f64 diff = 0.5 * scale + interact->zoom_cursor.x - bounds->xmax;
        bounds->xmin += diff;
        bounds->xmax += diff;
    }
}

// Moves the zoom cursor `step` character units in y, panning the screen as 
// necessary
static void _tp_interact_zoom_cursor_ystep(
    const tp_figure* fig, _tp_draw_context* draw_context,
    const _tp_fig_layout* layout, _tp_interact_context* interact,
    tp_f64 step
) {
    tp_u32 frow = _TP_MIN(interact->focus_row, fig->subplot_rows);
    tp_u32 fcol = _TP_MIN(interact->focus_col, fig->subplot_cols);
    tp_u32 index = fcol + frow * fig->subplot_cols;

    _tp_rect_u32 graphable = layout->graphable[index];
    _tp_axes_bounds* bounds = draw_context->bounds + index;

    tp_f64 ysize = bounds->ymax - bounds->ymin;
    tp_f64 scale = ysize / (tp_f64)graphable.h;

    interact->zoom_cursor.y += scale * step;

    if (interact->zoom_cursor.y < bounds->ymin + 0.5 * scale) {
        tp_f64 diff = -0.5 * scale + interact->zoom_cursor.y - bounds->ymin;
        bounds->ymin += diff;
        bounds->ymax += diff;
    }

    if (interact->zoom_cursor.y > bounds->ymax) {
        tp_f64 diff = interact->zoom_cursor.y - bounds->ymax;
        bounds->ymin += diff;
        bounds->ymax += diff;
    }
}

// Finds the subplot that the mouse is over
// 
// If `touching_x` and `touching_y` are non-NULL, this function will also check
// if the mouse is over the x or y axis, and write the results to those 
// variables
static tp_b32 _tp_overlapping_subplot(
    const tp_figure* fig,
    const _tp_fig_layout* layout,
    tp_u32 mouse_x, tp_u32 mouse_y,
    tp_u32* subplot_row, tp_u32* subplot_col,
    tp_b8* touching_x, tp_b8* touching_y
) {
    for (tp_u32 row = 0; row < fig->subplot_rows; row++) {
        for (tp_u32 col = 0; col < fig->subplot_cols; col++) {
            tp_u32 index = col + row * fig->subplot_cols;
            _tp_rect_u32 graphable = layout->graphable[index];
            _tp_rect_u32 drawable = layout->drawable[index];

            tp_b8 touching = _TP_FALSE;
            tp_b8 touch_x = _TP_FALSE;
            tp_b8 touch_y = _TP_FALSE;

            tp_b8 x_overlap = graphable.x <= mouse_x &&
                mouse_x <= graphable.x + graphable.w;

            tp_b8 y_overlap = graphable.y <= mouse_y &&
                mouse_y <= graphable.y + graphable.h;

            if (x_overlap && y_overlap) {
                touch_x = _TP_TRUE;
                touch_y = _TP_TRUE;
                touching = _TP_TRUE;
            } else if (
                drawable.x <= mouse_x &&
                mouse_x <= graphable.x &&
                y_overlap
            ) {
                touch_y = _TP_TRUE;
                touching = _TP_TRUE;
            } else if (
                graphable.y + graphable.h <= mouse_y &&
                mouse_y <= drawable.y + drawable.h &&
                x_overlap
            ) {
                touch_x = _TP_TRUE;
                touching = _TP_TRUE;
            }

            if (touching) {
                *subplot_row = row;
                *subplot_col = col;

                if (touching_x != NULL) { *touching_x = touch_x; }
                if (touching_y != NULL) { *touching_y = touch_y; }

                return _TP_TRUE;
            }
        }
    }

    return _TP_FALSE;
}

static _tp_v2_f64 _tp_zoom_start_cursor(
    const tp_figure* fig, const _tp_draw_context* draw_context,
    tp_u32 subplot_row, tp_u32 subplot_col
) {
    tp_u32 row = _TP_MIN(subplot_row, fig->subplot_rows);
    tp_u32 col = _TP_MIN(subplot_col, fig->subplot_cols);
    tp_u32 index = col + row * fig->subplot_cols;

    _tp_axes_bounds bounds = draw_context->bounds[index];

    return (_tp_v2_f64){
        0.5 * (bounds.xmin + bounds.xmax),
        0.5 * (bounds.ymin + bounds.ymax),
    };
}

static void _tp_interact_reset_view(
    const tp_figure* fig, _tp_draw_context* draw_context, 
    const _tp_interact_context* interact,
    tp_u32 subplot_row, tp_u32 subplot_col
) {
    tp_u32 row = _TP_MIN(subplot_row, fig->subplot_rows);
    tp_u32 col = _TP_MIN(subplot_col, fig->subplot_cols);
    tp_u32 index = col + row * fig->subplot_cols;

    draw_context->bounds[index] = interact->orig_bounds[index];
}

static void _tp_interact_enter_zoom_mode(
    const tp_figure* fig, const _tp_draw_context* draw_context,
    _tp_interact_context* interact
) {
    interact->draw_focus = _TP_FALSE;
    interact->mode = _TP_IMODE_ZOOM;
    interact->zoom_index = 0;
    interact->zoom_cursor = _tp_zoom_start_cursor(
        fig, draw_context,
        interact->focus_row, interact->focus_col
    );
}

typedef void (_tp_interact_dispatch_func)(
    _tp_event* event, _tp_interact_context* interact,
    const tp_figure* fig, _tp_draw_context* draw_context,
    const _tp_fig_layout* layout, tp_b32* should_draw
);

static void _tp_interact_dispatch_normal(
    _tp_event* event, _tp_interact_context* interact,
    const tp_figure* fig, _tp_draw_context* draw_context,
    const _tp_fig_layout* layout, tp_b32* should_draw
) {
    // Being extra careful to exit dragging mode
    if (!(
        event->kind == _TP_EVENT_MOUSE_MOVE &&
        (event->mb_bits & 0x3) == 0
    )) {
        interact->dragging = _TP_FALSE;
    }

    if (event->kind == _TP_EVENT_KEY_ACTION) {
        *should_draw = _TP_TRUE;
        interact->draw_focus = _TP_TRUE;

        switch (event->key_action) {
            case _TP_KEY_ACTION_HELP:
                interact->mode = _TP_IMODE_HELP;
                break;

            case _TP_KEY_ACTION_PAN_MODE:
                interact->mode = _TP_IMODE_PAN;
                break;

            case _TP_KEY_ACTION_ZOOM_MODE:
                _tp_interact_enter_zoom_mode(fig, draw_context, interact);
                break;

            case _TP_KEY_ACTION_CANCEL:
                interact->draw_focus = _TP_FALSE;
                break;

            case _TP_KEY_ACTION_UP: 
                interact->focus_row = interact->focus_row > 0 ?
                    interact->focus_row - 1 : 0;
                break;
            case _TP_KEY_ACTION_DOWN: 
                interact->focus_row = _TP_MIN(
                    interact->focus_row + 1, fig->subplot_rows - 1
                );
                break;
            case _TP_KEY_ACTION_LEFT: 
                interact->focus_col = interact->focus_col > 0 ?
                    interact->focus_col - 1 : 0;
                break;
            case _TP_KEY_ACTION_RIGHT: 
                interact->focus_col = _TP_MIN(
                    interact->focus_col + 1, fig->subplot_cols - 1
                );
                break;

            case _TP_KEY_ACTION_HARD_UP:
                interact->focus_row = 0;
                break;
            case _TP_KEY_ACTION_HARD_DOWN:
                interact->focus_row = fig->subplot_rows - 1;
                break;
            case _TP_KEY_ACTION_HARD_LEFT:
                interact->focus_col = 0;
                break;
            case _TP_KEY_ACTION_HARD_RIGHT:
                interact->focus_col = fig->subplot_cols - 1;
                break;

            case _TP_KEY_ACTION_ZOOM_IN: 
                _tp_interact_zoom(
                    fig, draw_context,
                    interact->focus_row, interact->focus_col,
                    _TP_INTERACT_LITTLE_ZOOM_IN,
                    _TP_INTERACT_LITTLE_ZOOM_IN
                );
                break;
            case _TP_KEY_ACTION_ZOOM_OUT: 
                _tp_interact_zoom(
                    fig, draw_context,
                    interact->focus_row, interact->focus_col,
                    _TP_INTERACT_LITTLE_ZOOM_OUT,
                    _TP_INTERACT_LITTLE_ZOOM_OUT
                );
                break;
            case _TP_KEY_ACTION_ZOOM_IN_BIG: 
                _tp_interact_zoom(
                    fig, draw_context,
                    interact->focus_row, interact->focus_col,
                    _TP_INTERACT_BIG_ZOOM_IN,
                    _TP_INTERACT_BIG_ZOOM_IN
                );
                break;
            case _TP_KEY_ACTION_ZOOM_OUT_BIG: 
                _tp_interact_zoom(
                    fig, draw_context,
                    interact->focus_row, interact->focus_col,
                    _TP_INTERACT_BIG_ZOOM_OUT,
                    _TP_INTERACT_BIG_ZOOM_OUT
                );
                break;

            case _TP_KEY_ACTION_RESET_VIEW: 
                _tp_interact_reset_view(
                    fig, draw_context, interact,
                    interact->focus_row, interact->focus_col
                );
                break;

            default:
                *should_draw = _TP_FALSE;
                break;
        }
    } else if (
        event->kind == _TP_EVENT_SCROLL_DOWN ||
        event->kind == _TP_EVENT_SCROLL_UP
    ) {
        tp_u32 subplot_row = 0, subplot_col = 0;
        tp_b8 over_x = _TP_FALSE, over_y = _TP_FALSE;

        if (!_tp_overlapping_subplot(
            fig, layout,
            event->mouse_x, event->mouse_y,
            &subplot_row, &subplot_col,
            &over_x, &over_y
        )) {
            goto end; 
        };

        *should_draw = _TP_TRUE;
        interact->focus_row = subplot_row;
        interact->focus_col = subplot_col;

        _tp_v2_f64 screen_mouse = {
            (tp_f64)event->mouse_x + 0.5,
            (tp_f64)event->mouse_y + 0.5
        };

        tp_f64 zoom_amount = event->kind == _TP_EVENT_SCROLL_DOWN ? 
            _TP_INTERACT_LITTLE_ZOOM_OUT : _TP_INTERACT_LITTLE_ZOOM_IN;

        _tp_interact_zoom_anchored(
            fig, layout, draw_context,
            subplot_row, subplot_col,
            over_x ? zoom_amount : 0,
            over_y ? zoom_amount : 0,
            screen_mouse
        );
    } else if (event->kind == _TP_EVENT_MOUSE_DOWN) {
        // Only take left button down
        if ((event->mb_bits & 0x3) != 0) { goto end; }

        tp_u32 subplot_row = 0, subplot_col = 0;

        if (!_tp_overlapping_subplot(
            fig, layout,
            event->mouse_x, event->mouse_y,
            &subplot_row, &subplot_col,
            NULL, NULL
        )) {
            goto end; 
        };

        interact->dragging = _TP_TRUE;
        interact->focus_row = subplot_row;
        interact->focus_col = subplot_col;
        *should_draw = _TP_TRUE;

        tp_u32 subplot_index = subplot_col + subplot_row * fig->subplot_cols;

        _tp_v2_f64 screen_mouse = { event->mouse_x, event->mouse_y };

        interact->drag_start = _tp_screen_to_plot(
            screen_mouse,
            layout->graphable[subplot_index],
            draw_context->bounds[subplot_index]
        );
    } else if (event->kind == _TP_EVENT_MOUSE_MOVE) {
        if (
            // Only take left button down
            (event->mb_bits & 0x3) != 0 ||
            interact->focus_row >= fig->subplot_rows ||
            interact->focus_col >= fig->subplot_cols
        ) {
            goto end;
        }

        *should_draw = _TP_TRUE;

        tp_u32 subplot_index = interact->focus_col +
            interact->focus_row * fig->subplot_cols;

        _tp_v2_f64 screen_mouse = { event->mouse_x, event->mouse_y };

        _tp_v2_f64 mouse_pos = _tp_screen_to_plot(
            screen_mouse,
            layout->graphable[subplot_index],
            draw_context->bounds[subplot_index]
        );

        tp_f64 xoff = interact->drag_start.x - mouse_pos.x;
        tp_f64 yoff = interact->drag_start.y - mouse_pos.y;

        draw_context->bounds[subplot_index].xmin += xoff;
        draw_context->bounds[subplot_index].xmax += xoff;
        draw_context->bounds[subplot_index].ymin += yoff;
        draw_context->bounds[subplot_index].ymax += yoff;
    }

end:
    if (
        event->kind != _TP_EVENT_UNKNOWN &&
        event->kind != _TP_EVENT_KEY_ACTION &&
        interact->last_event_kind == _TP_EVENT_KEY_ACTION
    ) {
        // Going from using the keyboard to using the mouse, redraw to get
        // rid of the focus highlight
        *should_draw = _TP_TRUE;
        interact->draw_focus = _TP_FALSE;
    }
}

static const tp_string8 _tp_help_text = TP_STR8(
    "Help Menu (exit menu with Escape)\n"
    "---------------------------------\n"
    "\n"
    "Keyboard Input\n"
    "-\n"
    "\n"
    "q      - Quit\n"
    "?      - Help\n"
    "Escape - Cancel / Back\n"
    "\n"
    "The arrows keys and hjkl serve as the primary navigation buttons. In normal "
    "mode, they shift navigate which subplot is currently selected. In pan mode, "
    "they shift the view. In zoom mode, they are used to move the bounds of the "
    "desired zoom box. In help mode, j/k + down/up will scroll.\n"
    "\n"
    "Holding CTRL and pressing one of the arrow keys or shift and hjkl will perform"
    "a jump navigation. In normal mode, this goes to the furthest subplot in the "
    "desired direction. In pan and zoom mode, these simply move in larger increments.\n"
    "\n"
    "i   - Transiently zoom in on focused subplot\n"
    "o   - Transiently zoom out on focused subplot\n"
    "I   - Transiently big zoom in on focused subplot\n"
    "O   - Transiently big zoom out on focused subplot\n"
    "r/R - Reset view of current subplot\n"
    "\n"
    "p - Toggles pan mode\n"
    "z - Toggle through zoom mode. After the first z press, you will have a cursor "
    "in the subplot that you can move with the navigation keys. Pressing z again will "
    "confirm one corner of the zoom box and allow you to navigate for the other corner. "
    "Pressing z a third time will confirm the zoom and set you back to normal mode. You "
    "can press Esc at any time to cancel the zoom.\n"
    "\n"
    "Mouse Input\n"
    "-\n"
    "\n"
    "You can click and drag to pan a subplot, and you can scroll in and out to "
    "zoom on any subplot. If you scroll in or out with your mouse hovering over "
    "the x or y axis, you will only zoom along that axis. Using any mouse input "
    "will immediately kick you back to normal mode (unless you are in help mode), "
    "regardless of your previous state. You can also use the mouse to scroll the "
    "help menu."
);

static const tp_rgb8 _tp_help_bg = { 0x10, 0x10, 0x10 };
static const tp_rgb8 _tp_help_border = { 0x30, 0x30, 0x30 };

static void _tp_interact_dispatch_help(
    _tp_event* event, _tp_interact_context* interact,
    const tp_figure* fig, _tp_draw_context* draw_context,
    const _tp_fig_layout* layout, tp_b32* should_draw
) {
    (void)fig; (void)draw_context;

    tp_b8 scroll_up = _TP_FALSE, scroll_down = _TP_FALSE;

    if (event->kind == _TP_EVENT_KEY_ACTION) {
        switch (event->key_action) {
            case _TP_KEY_ACTION_CANCEL: 
                interact->mode = _TP_IMODE_NORMAL;
                break;

            case _TP_KEY_ACTION_UP: 
                scroll_up = _TP_TRUE;
                break;

            case _TP_KEY_ACTION_DOWN: 
                scroll_down = _TP_TRUE;
                break;

            case _TP_KEY_ACTION_HARD_UP:
                *should_draw = _TP_TRUE;
                interact->help_scroll = 0;
                break;

            case _TP_KEY_ACTION_HARD_DOWN:
                *should_draw = _TP_TRUE;

                interact->help_scroll = 0xffffffff;
                // This clamps the scroll to the maximum
                _tp_str8_scroll_substr(
                    _tp_help_text, &interact->help_scroll,
                    layout->help_text.w
                );
                break;

            default: break;
        }
    }

    if (event->kind == _TP_EVENT_SCROLL_UP) { scroll_up = _TP_TRUE; }
    if (event->kind == _TP_EVENT_SCROLL_DOWN) { scroll_down = _TP_TRUE; }

    if (scroll_up) {
        *should_draw = _TP_TRUE;

        interact->help_scroll = interact->help_scroll == 0 ? 
            0 : interact->help_scroll - 1;
    }

    if (scroll_down) {
        *should_draw = _TP_TRUE;

        interact->help_scroll += 1;
        // This clamps the scroll to the maximum
        _tp_str8_scroll_substr(
            _tp_help_text, &interact->help_scroll,
            layout->help_text.w
        );
    }
}

static void _tp_interact_dispatch_pan(
    _tp_event* event, _tp_interact_context* interact,
    const tp_figure* fig, _tp_draw_context* draw_context,
    const _tp_fig_layout* layout, tp_b32* should_draw
) {
    if (event->kind == _TP_EVENT_KEY_ACTION) {
        interact->draw_focus = _TP_TRUE;
        *should_draw = _TP_TRUE;

        switch (event->key_action) {
            case _TP_KEY_ACTION_CANCEL:
                interact->mode = _TP_IMODE_NORMAL;
                break;

            case _TP_KEY_ACTION_HELP:
                interact->mode = _TP_IMODE_HELP;
                break;

            case _TP_KEY_ACTION_ZOOM_MODE:
                _tp_interact_enter_zoom_mode(fig, draw_context, interact);
                break;

            case _TP_KEY_ACTION_RESET_VIEW: 
                _tp_interact_reset_view(
                    fig, draw_context, interact,
                    interact->focus_row, interact->focus_col
                );
                break;

            case _TP_KEY_ACTION_LEFT:
                _tp_interact_pan_horz(
                    fig, draw_context, layout,
                    interact->focus_row, interact->focus_col,
                    -1.0 * _TP_PAN_AMOUNT
                );
                break;
            case _TP_KEY_ACTION_RIGHT:
                _tp_interact_pan_horz(
                    fig, draw_context, layout,
                    interact->focus_row, interact->focus_col,
                    _TP_PAN_AMOUNT
                );
                break;
            case _TP_KEY_ACTION_UP:
                _tp_interact_pan_vert(
                    fig, draw_context, layout,
                    interact->focus_row, interact->focus_col,
                    -1.0 * _TP_PAN_AMOUNT
                );
                break;
            case _TP_KEY_ACTION_DOWN:
                _tp_interact_pan_vert(
                    fig, draw_context, layout,
                    interact->focus_row, interact->focus_col,
                    _TP_PAN_AMOUNT
                );
                break;

            case _TP_KEY_ACTION_HARD_LEFT:
                _tp_interact_pan_horz(
                    fig, draw_context, layout,
                    interact->focus_row, interact->focus_col,
                    -1.0 * _TP_PAN_BIG_AMOUNT_X
                );
                break;
            case _TP_KEY_ACTION_HARD_RIGHT:
                _tp_interact_pan_horz(
                    fig, draw_context, layout,
                    interact->focus_row, interact->focus_col,
                    _TP_PAN_BIG_AMOUNT_X
                );
                break;
            case _TP_KEY_ACTION_HARD_UP:
                _tp_interact_pan_vert(
                    fig, draw_context, layout,
                    interact->focus_row, interact->focus_col,
                    -1.0 * _TP_PAN_BIG_AMOUNT_Y
                );
                break;
            case _TP_KEY_ACTION_HARD_DOWN:
                _tp_interact_pan_vert(
                    fig, draw_context, layout,
                    interact->focus_row, interact->focus_col,
                    _TP_PAN_BIG_AMOUNT_Y
                );
                break;

            case _TP_KEY_ACTION_ZOOM_IN: 
                _tp_interact_zoom(
                    fig, draw_context,
                    interact->focus_row, interact->focus_col,
                    _TP_INTERACT_LITTLE_ZOOM_IN,
                    _TP_INTERACT_LITTLE_ZOOM_IN
                );
                break;
            case _TP_KEY_ACTION_ZOOM_OUT: 
                _tp_interact_zoom(
                    fig, draw_context,
                    interact->focus_row, interact->focus_col,
                    _TP_INTERACT_LITTLE_ZOOM_OUT,
                    _TP_INTERACT_LITTLE_ZOOM_OUT
                );
                break;
            case _TP_KEY_ACTION_ZOOM_IN_BIG: 
                _tp_interact_zoom(
                    fig, draw_context,
                    interact->focus_row, interact->focus_col,
                    _TP_INTERACT_BIG_ZOOM_IN,
                    _TP_INTERACT_BIG_ZOOM_IN
                );
                break;
            case _TP_KEY_ACTION_ZOOM_OUT_BIG: 
                _tp_interact_zoom(
                    fig, draw_context,
                    interact->focus_row, interact->focus_col,
                    _TP_INTERACT_BIG_ZOOM_OUT,
                    _TP_INTERACT_BIG_ZOOM_OUT
                );
                break;

            default:
                *should_draw = _TP_FALSE;
                break;
        }
    } else if (event->kind != _TP_EVENT_UNKNOWN) {
        *should_draw = _TP_TRUE;
        interact->mode = _TP_IMODE_NORMAL;
        interact->draw_focus = _TP_FALSE;
    }
}

static void _tp_interact_dispatch_zoom(
    _tp_event* event, _tp_interact_context* interact,
    const tp_figure* fig, _tp_draw_context* draw_context,
    const _tp_fig_layout* layout, tp_b32* should_draw
) {
    if (event->kind == _TP_EVENT_KEY_ACTION) {
        *should_draw = _TP_TRUE;

        switch (event->key_action) {
            case _TP_KEY_ACTION_CANCEL:
                interact->mode = _TP_IMODE_NORMAL;
                goto cancel_zoom;
                break;

            case _TP_KEY_ACTION_HELP:
                interact->mode = _TP_IMODE_HELP;
                goto cancel_zoom;
                break;

            case _TP_KEY_ACTION_PAN_MODE:
                interact->mode = _TP_IMODE_PAN;
                goto cancel_zoom;
                break;

            case _TP_KEY_ACTION_ZOOM_MODE:
                if (interact->zoom_index <= 0) {
                    interact->zoom_box_start = interact->zoom_cursor;
                    interact->zoom_index++;
                } else if (
                    interact->zoom_box_start.x != interact->zoom_cursor.x && 
                    interact->zoom_box_start.y != interact->zoom_cursor.y 
                ){
                    tp_u32 frow = _TP_MIN(interact->focus_row, fig->subplot_rows);
                    tp_u32 fcol = _TP_MIN(interact->focus_col, fig->subplot_cols);
                    tp_u32 index = fcol + frow * fig->subplot_cols;

                    _tp_rect_u32 graphable = layout->graphable[index];
                    _tp_axes_bounds* bounds = &draw_context->bounds[index];

                    if (interact->zoom_cursor.x < interact->zoom_box_start.x) {
                        bounds->xmin = interact->zoom_cursor.x;
                        bounds->xmax = interact->zoom_box_start.x;
                    } else {
                        bounds->xmin = interact->zoom_box_start.x;
                        bounds->xmax = interact->zoom_cursor.x;
                    }

                    if (interact->zoom_cursor.y < interact->zoom_box_start.y) {
                        bounds->ymin = interact->zoom_cursor.y;
                        bounds->ymax = interact->zoom_box_start.y;
                    } else {
                        bounds->ymin = interact->zoom_box_start.y;
                        bounds->ymax = interact->zoom_cursor.y;
                    }

                    // Accounting for the size of the cursor itself
                    tp_f64 xoff = (bounds->xmax - bounds->xmin) /
                        (tp_f64)graphable.w;
                    tp_f64 yoff = (bounds->ymax - bounds->ymin) /
                        (tp_f64)graphable.h;

                    bounds->xmax += xoff;
                    bounds->ymin -= yoff;

                    interact->zoom_index = 0;
                    interact->mode = _TP_IMODE_NORMAL;
                 }
                break;

            case _TP_KEY_ACTION_RESET_VIEW:
                _tp_interact_reset_view(
                    fig, draw_context, interact,
                    interact->focus_row, interact->focus_row
                );

                interact->zoom_index = 0;
                interact->zoom_cursor = _tp_zoom_start_cursor(
                    fig, draw_context,
                    interact->focus_row, interact->focus_row
                );
                break;

            case _TP_KEY_ACTION_LEFT:
                _tp_interact_zoom_cursor_xstep(
                    fig, draw_context, layout,
                    interact, -_TP_PAN_AMOUNT
                );
                break;
            case _TP_KEY_ACTION_RIGHT:
                _tp_interact_zoom_cursor_xstep(
                    fig, draw_context, layout,
                    interact, _TP_PAN_AMOUNT
                );
                break;
            case _TP_KEY_ACTION_UP:
                _tp_interact_zoom_cursor_ystep(
                    fig, draw_context, layout,
                    interact, _TP_PAN_AMOUNT
                );
                break;
            case _TP_KEY_ACTION_DOWN:
                _tp_interact_zoom_cursor_ystep(
                    fig, draw_context, layout,
                    interact, -_TP_PAN_AMOUNT
                );
                break;

            case _TP_KEY_ACTION_HARD_LEFT:
                _tp_interact_zoom_cursor_xstep(
                    fig, draw_context, layout,
                    interact, -_TP_PAN_BIG_AMOUNT_X
                );
                break;
            case _TP_KEY_ACTION_HARD_RIGHT:
                _tp_interact_zoom_cursor_xstep(
                    fig, draw_context, layout,
                    interact, _TP_PAN_BIG_AMOUNT_X
                );
                break;
            case _TP_KEY_ACTION_HARD_UP:
                _tp_interact_zoom_cursor_ystep(
                    fig, draw_context, layout,
                    interact, _TP_PAN_BIG_AMOUNT_Y
                );
                break;
            case _TP_KEY_ACTION_HARD_DOWN:
                _tp_interact_zoom_cursor_ystep(
                    fig, draw_context, layout,
                    interact, -_TP_PAN_BIG_AMOUNT_Y
                );
                break;

            default:
                *should_draw = _TP_FALSE;
                break;
        }
    } else if (event->kind != _TP_EVENT_UNKNOWN) { 
        interact->mode = _TP_IMODE_NORMAL;
        goto cancel_zoom;
    }

    return;

cancel_zoom:
    *should_draw = _TP_TRUE;
    interact->draw_focus = _TP_FALSE;
    interact->zoom_index = 0;
}

static _tp_interact_dispatch_func* _tp_interact_funcs[__TP_IMODE_COUNT] = {
    [_TP_IMODE_NORMAL] = _tp_interact_dispatch_normal,
    [_TP_IMODE_HELP] = _tp_interact_dispatch_help,
    [_TP_IMODE_PAN] = _tp_interact_dispatch_pan,
    [_TP_IMODE_ZOOM] = _tp_interact_dispatch_zoom,
};

static const tp_string8 _tp_mode_displays[] = {
    [_TP_IMODE_NORMAL] = TP_STR8("Normal"),
    [_TP_IMODE_HELP] = TP_STR8("Help"),
    [_TP_IMODE_PAN] = TP_STR8("Pan"),
    [_TP_IMODE_ZOOM] = TP_STR8("Zoom"),
};

static const tp_string8 _tp_info_str = TP_STR8(
    "Press q to quit | Press ? for help"
);

#define _TP_INTERACT_INFO_ROWS 2

tp_rgb8 _tp_interact_highlight_col(tp_rgb8 c, tp_i8 diff) {
    return (tp_rgb8){
        .r = (tp_u8)(c.r + (c.r < 128 ? diff : -diff)),
        .g = (tp_u8)(c.g + (c.g < 128 ? diff : -diff)),
        .b = (tp_u8)(c.b + (c.b < 128 ? diff : -diff)),
    };
}

// In this function, there must be at least _TP_INTERACT_INFO_ROWS in the draw
// target. Do not call this function if that is not the case
static void _tp_draw_interact_ui(
    _tp_draw_target* dt, _tp_interact_context* interact,
    const tp_figure* fig, const _tp_fig_layout* layout,
    const _tp_draw_context* draw_context
) {
    // Drawing mode string
    {
        tp_string8 mode_str = interact->mode < __TP_IMODE_COUNT ? 
            _tp_mode_displays[interact->mode] : (tp_string8){ 0 };

        tp_u32 mode_offset = mode_str.size >= dt->width ? 
            0 : dt->width - 1 - (tp_u32)mode_str.size;

        for (
            tp_u32 i = 0;
            i < mode_str.size && i + mode_offset < dt->width;
            i++
        ) {
            tp_u32 x = i + mode_offset;

            dt->codepoints[x + (dt->height - 1) * dt->width] = mode_str.str[i];
            dt->codepoints[x + (dt->height - 2) * dt->width] = 0x2501; // '━'
        }

        if (mode_offset >= 1) {
            dt->codepoints[
                (mode_offset - 1) + (dt->height - 2) * dt->width
            ] = 0x250f; // '┏'

            dt->codepoints[
                (mode_offset - 1) + (dt->height - 1) * dt->width
            ] = 0x2503; // '┃' 
        }
    }

    // Drawing info string
    {
        for (
            tp_u32 i = 0;
            i < (tp_u32)_tp_info_str.size && i < dt->width;
            i++
        ) {
            dt->codepoints[
                i + (dt->height - 1) * dt->width
            ] = _tp_info_str.str[i];

            dt->codepoints[i + (dt->height - 2) * dt->width] = 0x2501; // '━'
        }

        if (dt->width > _tp_info_str.size + 1) {
            dt->codepoints[
                _tp_info_str.size + (dt->height - 2) * dt->width
            ] = 0x2501; // '━'

            dt->codepoints[
                _tp_info_str.size + (dt->height - 1) * dt->width
            ] = ' ';

            dt->codepoints[
                (_tp_info_str.size + 1) + (dt->height - 2) * dt->width
            ] = 0x2513; // '┓' 

            dt->codepoints[
                (_tp_info_str.size + 1) + (dt->height - 1) * dt->width
            ] = 0x2503; // '┃' 
        }
    }

    if (interact->draw_focus) {
        // Highlight focused subplot
        tp_u32 f_row = _TP_MIN(interact->focus_row, fig->subplot_rows);
        tp_u32 f_col = _TP_MIN(interact->focus_col, fig->subplot_cols);

        tp_u32 axes_index = f_col + f_row * fig->subplot_cols;

        _tp_rect_u32 graphable = layout->graphable[axes_index];

        tp_rgb8 bg = fig->axes[axes_index].bg_col;
        tp_rgb8 new_bg = _tp_interact_highlight_col(bg, 50);

        for (tp_u32 ly = 0; ly < graphable.h; ly++) {
            for (tp_u32 lx = 0; lx < graphable.w; lx++) {
                tp_u32 index = (graphable.x + lx) +
                    (graphable.y + ly) * dt->width;

                dt->bg_cols[index] = new_bg;
            }
        }
    }

    if (interact->mode == _TP_IMODE_HELP) {
        _tp_rect_u32 area = layout->help_area;
        _tp_rect_u32 text_area = layout->help_text;

        // Top/bottom border
        for (tp_u32 lx = 0; lx < area.w; lx++) {
            tp_u32 index0 = (area.x + lx) + (area.y) * dt->width;
            tp_u32 index1 = (area.x + lx) + (area.y + area.h - 1) * dt->width;

            dt->codepoints[index0] = ' ';
            dt->bg_cols[index0] = _tp_help_border;
            dt->fg_cols[index0] = (tp_rgb8){ 0xff, 0xff, 0xff };

            dt->codepoints[index1] = ' ';
            dt->bg_cols[index1] = _tp_help_border;
            dt->fg_cols[index1] = (tp_rgb8){ 0xff, 0xff, 0xff };
        }

        // Left/right border
        for (tp_u32 ly = 0; ly < area.h; ly++) {
            tp_u32 index0 = (area.x) + (area.y + ly) * dt->width;
            tp_u32 index1 = (area.x + area.w - 1) + (area.y + ly) * dt->width;

            dt->codepoints[index0] = ' ';
            dt->bg_cols[index0] = _tp_help_border;
            dt->fg_cols[index0] = (tp_rgb8){ 0xff, 0xff, 0xff };

            dt->codepoints[index1] = ' ';
            dt->bg_cols[index1] = _tp_help_border;
            dt->fg_cols[index1] = (tp_rgb8){ 0xff, 0xff, 0xff };
        }

        // Primary background
        for (tp_u32 ly = 1; ly < area.h - 1; ly++) {
            for (tp_u32 lx = 1; lx < area.w - 1; lx++) {
                tp_u32 index = (area.x + lx) + (area.y + ly) * dt->width;
                dt->codepoints[index] = ' ';
                dt->bg_cols[index] = _tp_help_bg;
                dt->fg_cols[index] = (tp_rgb8){ 0xff, 0xff, 0xff };
            }
        }

        tp_string8 text = _tp_str8_scroll_substr(
            _tp_help_text, &interact->help_scroll, text_area.w
        );

        tp_u32 ly = 0;
        tp_u64 end = 0;
        for (
            tp_u64 start = 0;
            ly < text_area.h && text.size > 0;
            ly++, start = end + 1,
            text = _tp_str8_substr(text, start, text.size)
        ) {
            end = _tp_str8_index(text, '\n');
            tp_string8 line = _tp_str8_substr(text, 0, end);

            if (end > text_area.w) {
                end = _tp_str8_break_pos(text, text_area.w);

                // end+1 to include the break character in this line
                line = _tp_str8_substr(text, 0, end + 1);
            }

            for (tp_u32 lx = 0; lx < line.size; lx++) {
                tp_u32 index = (text_area.x + lx) +
                    (text_area.y + ly) * dt->width;

                dt->codepoints[index] = line.str[lx];
            }
        }
    } else if (interact->mode == _TP_IMODE_ZOOM) {
        tp_u32 frow = _TP_MIN(interact->focus_row, fig->subplot_rows);
        tp_u32 fcol = _TP_MIN(interact->focus_col, fig->subplot_cols);
        tp_u32 index = fcol + frow * fig->subplot_cols;

        _tp_rect_u32 graphable = layout->graphable[index];

        _tp_bound_transforms bt = _tp_get_bound_transforms(
            &draw_context->bounds[index],
            graphable.w, graphable.h
        );

        // Draw prospective box
        if (interact->zoom_index >= 1) {
            tp_f64 bx0f = interact->zoom_box_start.x * bt.xscale + bt.xoff;
            tp_f64 by0f = interact->zoom_box_start.y * bt.yscale + bt.yoff;
            tp_f64 bx1f = interact->zoom_cursor.x * bt.xscale + bt.xoff;
            tp_f64 by1f = interact->zoom_cursor.y * bt.yscale + bt.yoff;

            if (bx1f < bx0f) {
                tp_f64 temp = bx0f;
                bx0f = bx1f;
                bx1f = temp;
            }
            
            if (by1f < by0f) {
                tp_f64 temp = by0f;
                by0f = by1f;
                by1f = temp;
            }

            tp_u32 bx0 = (tp_u32)_TP_CLAMP(bx0f, 0, graphable.w) + graphable.x;
            tp_u32 by0 = (tp_u32)_TP_CLAMP(by0f, 0, graphable.h) + graphable.y;
            tp_u32 bx1 = (tp_u32)_TP_CLAMP(bx1f, 0, graphable.w) + graphable.x;
            tp_u32 by1 = (tp_u32)_TP_CLAMP(by1f, 0, graphable.h) + graphable.y;

            tp_rgb8 box_col = _tp_interact_highlight_col(
                fig->axes[index].bg_col, 50
            );

            for (tp_u32 y = by0; y <= by1; y++) {
                for (tp_u32 x = bx0; x <= bx1; x++) {
                    dt->bg_cols[x + y * dt->width] = box_col;
                }
            }
        }

        tp_f64 cursor_x = interact->zoom_cursor.x * bt.xscale + bt.xoff;
        tp_f64 cursor_y = interact->zoom_cursor.y * bt.yscale + bt.yoff;

        if (
            0 <= cursor_x && cursor_x < graphable.w &&
            0 <= cursor_y && cursor_y < graphable.h
        ) {
            tp_rgb8 cursor_col = _tp_interact_highlight_col(
                fig->axes[index].bg_col, 100
            );

            tp_u32 screen_x = graphable.x + (tp_u32)cursor_x;
            tp_u32 screen_y = graphable.y + (tp_u32)cursor_y;

            dt->bg_cols[screen_x + screen_y * dt->width] = cursor_col;
        }
    }
}

void tp_show_interactive(tp_figure* fig) {
    _tp_arena_temp temp_arena = _tp_arena_temp_begin(fig->arena);

    _tp_draw_context draw_context = { 0 };
    _tp_draw_context_init(fig, &draw_context);
    
    _tp_timing_init();
    _tp_term_context* term = _tp_term_enter_raw(temp_arena.arena);

    if (term == NULL) {
        TP_WARN(
            "[term-plot Warning] "
            "Unable to put terminal into raw mode, aborting interactive show"
        );

        goto end;
    }

    _tp_interact_context interact = {
        .mode = _TP_IMODE_NORMAL,
    };

    // Cache original bounds
    memcpy(
        interact.orig_bounds, draw_context.bounds,
        sizeof(interact.orig_bounds)
    );

    tp_enable_utf8_output();
    _tp_term_write(TP_STR8(
        "\x1b[?1049h" // Enable offscreen buffer
        "\x1b[?25l" // Hide cursor
        "\x1b[?1003h" // Enable mouse tracking
        "\x1b[?1006h" // Enable SGR formatting for mouse events
    ));

    // This arena is cleared when the figure's rendered size changes
    _tp_arena_temp termsize_arena = _tp_arena_temp_begin(fig->arena);
    _tp_dim_u32 draw_size = { 0 };
    _tp_rect_u32 fig_draw_area = { 0 };
    _tp_draw_target draw_target = { 0 };
    _tp_fig_layout layout = { 0 };
    tp_b32 layout_valid = _TP_FALSE;

    tp_b32 running = _TP_TRUE;
    while (running) {
        tp_u64 loop_start_us = _tp_time_us();
        // Forward declaring a default here
        tp_u64 loop_time_us = TP_LOOP_TIME_MS * 1000;

        tp_b32 should_draw = _TP_FALSE;

        _tp_event event = { 0 };
        _tp_interact_mode start_mode = interact.mode;
        while (_tp_next_event(&event)) {
            if (
                event.kind == _TP_EVENT_KEY_ACTION &&
                event.key_action == _TP_KEY_ACTION_QUIT
            ) {
                running = _TP_FALSE;
                continue;
            }

            if (interact.mode >= __TP_IMODE_COUNT) {
                interact.mode = _TP_IMODE_NORMAL;
            }

            _tp_interact_funcs[interact.mode](
                &event, &interact, fig, &draw_context,
                &layout, &should_draw
            );

            interact.last_event_kind = event.kind;
        }
        
        if (interact.mode != start_mode) { should_draw = _TP_TRUE; }

        // Recreating draw target and redoing figure layout if the figure size
        // has changed
        _tp_dim_u32 cur_draw_size = _tp_calc_draw_size(fig, _TP_TRUE);
        if (
            cur_draw_size.width != draw_size.width ||
            cur_draw_size.height != draw_size.height
        ) {
            should_draw = _TP_TRUE;

            _tp_arena_temp_end(termsize_arena);

            draw_size = cur_draw_size;

            if (draw_size.height < _TP_INTERACT_INFO_ROWS) {
                fig_draw_area = (_tp_rect_u32){ 0 };
            } else {
                fig_draw_area = (_tp_rect_u32){
                    .w = draw_size.width,
                    .h = draw_size.height - _TP_INTERACT_INFO_ROWS,
                };
            }

            draw_target = _tp_draw_target_create(
                termsize_arena.arena, draw_size
            );

            layout_valid = _tp_layout_axes(
                fig, &layout, fig_draw_area,
                _TP_TRUE, (_tp_rect_u32){
                    .w = draw_size.width,
                    .h = draw_size.height
                }
            );
        }

        if (!should_draw) { goto loop_end; }

        if (layout_valid) {
            // Make sure that no user transformation messed with the bounds
            _tp_ensure_bound_properties(fig, &draw_context);

            _tp_draw_target_clear(&draw_target);

            _tp_draw_figure(
                fig, &draw_target, &layout, &draw_context, fig_draw_area
            );

            _tp_draw_interact_ui(
                &draw_target, &interact, fig, &layout, &draw_context
            );

            tp_u64 rendered_size = _tp_draw_target_encode_size(
                &draw_target, TP_NEWLINE_CRLF,
                _TP_FALSE, !fig->monochrome
            );
            _tp_arena_temp render_arena = _tp_arena_temp_begin(fig->arena);

            tp_string8 rendered = {
                .size = rendered_size,
                .str = _TP_PUSH_ARRAY_NZ(
                    render_arena.arena, tp_u8, rendered_size
                ),
            };

            _tp_draw_target_encode(
                &draw_target, TP_NEWLINE_CRLF, _TP_FALSE,
                !fig->monochrome, rendered.str
            );

            _tp_term_write(TP_STR8("\x1b[H"));
            _tp_term_write(rendered);

            _tp_arena_temp_end(render_arena);
        } else {
            // Invalid layout
            _tp_term_write(TP_STR8(
                "\x1b[2J\x1b[H"
                "Unable to layout figure, terminal size is too small"
            ));
        }

loop_end:
        loop_time_us = _tp_time_us() - loop_start_us;
        if (loop_time_us < TP_LOOP_TIME_MS * 1000) {
            _tp_sleep_ms(TP_LOOP_TIME_MS - (tp_u32)(loop_time_us / 1000));
        }
    }

end:
    if (term) {
        _tp_term_write(TP_STR8(
            "\x1b[?1049l" // Disable offscreen buffer
            "\x1b[?25h" // Show cursor
            "\x1b[?1003l" // Disable mouse tracking
            "\x1b[?1006l" // Disable SGR formatting for mouse events
        ));

        _tp_term_exit_raw(term);
    }

    _tp_arena_temp_end(temp_arena);
}

#endif 

void tp_show_interactive_and_end(tp_figure* fig) {
    tp_show_interactive(fig);
    tp_end(fig);
}

#ifdef __cplusplus
}
#endif

#endif // TERM_PLOT_IMPLEMENTATION
