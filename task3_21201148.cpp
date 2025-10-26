/* liang_barsky_glut.c
   Compile:
     gcc liang_barsky_glut.c -o liang_barsky -lGL -lGLU -lglut
   Run:
     ./liang_barsky
   Input format (stdin):
     Enter xmin ymin xmax ymax
     Enter number of segments n
     Then n lines: x0 y0 x1 y1
*/

#include <GL/glut.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    double x, y;
} Point;

typedef struct {
    Point a, b;
} Segment;

double xmin_, ymin_, xmax_, ymax_;
Segment *segments = NULL;
int nseg = 0;

/* Liang-Barsky: returns 1 if visible (and gives clipped endpoints in outA/outB),
   returns 0 if rejected (completely outside) */
int liang_barsky_clip(double x0, double y0, double x1, double y1,
                      double xmin, double ymin, double xmax, double ymax,
                      double *ox0, double *oy0, double *ox1, double *oy1)
{
    double dx = x1 - x0;
    double dy = y1 - y0;
    double p[4], q[4];
    p[0] = -dx; q[0] = x0 - xmin;   // left
    p[1] =  dx; q[1] = xmax - x0;   // right
    p[2] = -dy; q[2] = y0 - ymin;   // bottom
    p[3] =  dy; q[3] = ymax - y0;   // top

    double u1 = 0.0, u2 = 1.0;

    for (int i = 0; i < 4; ++i) {
        if (p[i] == 0) {
            if (q[i] < 0) {
                return 0; // parallel and outside
            }
            // parallel and inside -> continue
        } else {
            double r = q[i] / p[i];
            if (p[i] < 0) {
                if (r > u2) return 0;
                if (r > u1) u1 = r;
            } else { // p[i] > 0
                if (r < u1) return 0;
                if (r < u2) u2 = r;
            }
        }
    }

    if (u1 > u2) return 0;

    *ox0 = x0 + u1 * dx;
    *oy0 = y0 + u1 * dy;
    *ox1 = x0 + u2 * dx;
    *oy1 = y0 + u2 * dy;
    return 1;
}

/* world bounds for ortho projection */
double wxmin, wxmax, wymin, wymax;

/* add small margin */
void compute_world_bounds() {
    if (nseg == 0) {
        wxmin = xmin_ - 10; wxmax = xmax_ + 10;
        wymin = ymin_ - 10; wymax = ymax_ + 10;
        return;
    }
    wxmin = xmin_; wxmax = xmax_;
    wymin = ymin_; wymax = ymax_;
    for (int i = 0; i < nseg; ++i) {
        double x0 = segments[i].a.x, y0 = segments[i].a.y;
        double x1 = segments[i].b.x, y1 = segments[i].b.y;
        if (x0 < wxmin) wxmin = x0;
        if (x1 < wxmin) wxmin = x1;
        if (y0 < wymin) wymin = y0;
        if (y1 < wymin) wymin = y1;
        if (x0 > wxmax) wxmax = x0;
        if (x1 > wxmax) wxmax = x1;
        if (y0 > wymax) wymax = y0;
        if (y1 > wymax) wymax = y1;
    }
    /* margin */
    double mx = (wxmax - wxmin) * 0.1;
    double my = (wymax - wymin) * 0.1;
    if (mx == 0) mx = 10;
    if (my == 0) my = 10;
    wxmin -= mx; wxmax += mx;
    wymin -= my; wymax += my;
}

/* draw a rectangle (clipping window) */
void draw_clip_window() {
    glBegin(GL_LINE_LOOP);
        glVertex2d(xmin_, ymin_);
        glVertex2d(xmax_, ymin_);
        glVertex2d(xmax_, ymax_);
        glVertex2d(xmin_, ymax_);
    glEnd();
}

void display(void) {
    glClear(GL_COLOR_BUFFER_BIT);

    /* draw clipping window */
    glLineWidth(2.0f);
    glColor3f(0.0f, 0.0f, 0.0f); // black border
    draw_clip_window();

    /* draw original lines (light gray) */
    glLineWidth(1.5f);
    glColor3f(0.6f, 0.6f, 0.6f);
    glBegin(GL_LINES);
    for (int i = 0; i < nseg; ++i) {
        glVertex2d(segments[i].a.x, segments[i].a.y);
        glVertex2d(segments[i].b.x, segments[i].b.y);
    }
    glEnd();

    /* draw clipped parts (red) */
    glLineWidth(3.0f);
    glColor3f(0.8f, 0.0f, 0.0f);
    glBegin(GL_LINES);
    for (int i = 0; i < nseg; ++i) {
        double cx0, cy0, cx1, cy1;
        if (liang_barsky_clip(segments[i].a.x, segments[i].a.y,
                              segments[i].b.x, segments[i].b.y,
                              xmin_, ymin_, xmax_, ymax_,
                              &cx0, &cy0, &cx1, &cy1)) {
            glVertex2d(cx0, cy0);
            glVertex2d(cx1, cy1);
        }
    }
    glEnd();

    glutSwapBuffers();
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    /* keep aspect - adjust ortho to fit world bounds */
    double aspect = (double)w / (double)h;
    double wwidth = wxmax - wxmin;
    double wheight = wymax - wymin;
    double worldAspect = wwidth / wheight;

    if (aspect > worldAspect) {
        /* window is wider -> extend x range */
        double extra = (aspect / worldAspect - 1.0) * wwidth * 0.5;
        glOrtho(wxmin - extra, wxmax + extra, wymin, wymax, -1.0, 1.0);
    } else {
        /* window is taller -> extend y range */
        double extra = (worldAspect / aspect - 1.0) * wheight * 0.5;
        glOrtho(wxmin, wxmax, wymin - extra, wymax + extra, -1.0, 1.0);
    }

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

/* simple keyboard: press ESC or q to quit */
void keyboard(unsigned char key, int x, int y) {
    if (key == 27 || key == 'q' || key == 'Q') {
        free(segments);
        exit(0);
    }
}

int main(int argc, char **argv) {
    printf("Enter clipping window xmin ymin xmax ymax (e.g. 50 50 300 200):\n");
    if (scanf("%lf %lf %lf %lf", &xmin_, &ymin_, &xmax_, &ymax_) != 4) {
        fprintf(stderr, "Invalid clipping window input.\n");
        return 1;
    }
    if (xmin_ > xmax_) { double t = xmin_; xmin_ = xmax_; xmax_ = t; }
    if (ymin_ > ymax_) { double t = ymin_; ymin_ = ymax_; ymax_ = t; }

    printf("Enter number of line segments:\n");
    if (scanf("%d", &nseg) != 1 || nseg < 0) {
        fprintf(stderr, "Invalid number of segments.\n");
        return 1;
    }
    if (nseg > 0) {
        segments = (Segment*) malloc(sizeof(Segment) * nseg);
        if (!segments) {
            fprintf(stderr, "Memory allocation failed.\n");
            return 1;
        }
    }

    printf("Enter each segment as: x0 y0 x1 y1 (one per line)\n");
    for (int i = 0; i < nseg; ++i) {
        if (scanf("%lf %lf %lf %lf",
                  &segments[i].a.x, &segments[i].a.y,
                  &segments[i].b.x, &segments[i].b.y) != 4) {
            fprintf(stderr, "Invalid segment input at index %d.\n", i);
            free(segments);
            return 1;
        }
    }

    /* compute world bounds for viewport */
    compute_world_bounds();

    /* init GLUT and create window */
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Liang-Barsky Line Clipping");

    /* background white */
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);

    glutMainLoop();

    /* never reached normally */
    if (segments) free(segments);
    return 0;
}
