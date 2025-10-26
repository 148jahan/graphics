#include <GL/glut.h>
#include <math.h>

int xc = 320, yc = 240;   // Center of the circles
int numCircles = 10;      // Number of concentric circles
int radiusStep = 20;      // Difference in radius between circles

// Midpoint Circle Drawing Algorithm
void drawCircle(int xc, int yc, int r)
{
    int x = 0, y = r;
    int d = 1 - r;

    glBegin(GL_POINTS);
    while (x <= y)
    {
        glVertex2i(xc + x, yc + y);
        glVertex2i(xc - x, yc + y);
        glVertex2i(xc + x, yc - y);
        glVertex2i(xc - x, yc - y);
        glVertex2i(xc + y, yc + x);
        glVertex2i(xc - y, yc + x);
        glVertex2i(xc + y, yc - x);
        glVertex2i(xc - y, yc - x);

        x++;
        if (d < 0)
            d += 2 * x + 1;
        else
        {
            y--;
            d += 2 * (x - y) + 1;
        }
    }
    glEnd();
}

// Display Function
void display(void)
{
    glClear(GL_COLOR_BUFFER_BIT);

    for (int i = 0; i < numCircles; i++)
    {
        int r = (i + 1) * radiusStep;

        // Color gradient from Red to Blue
        float t = (float)i / (numCircles - 1);
        float red = 1.0f - t;
        float green = 0.2f * t;
        float blue = t;

        glColor3f(red, green, blue);
        glPointSize(1.0f + i * 0.7f); // Thickness increases gradually

        drawCircle(xc, yc, r);
    }

    glFlush();
}

// Initialization
void init(void)
{
    glClearColor(1.0, 1.0, 1.0, 1.0);  // White background
    glColor3f(1.0, 0.0, 0.0);          // Initial drawing color
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, 640, 0, 480);        // 2D coordinate system
}

// Main Function
int main(int argc, char **argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(640, 480);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Concentric Circles with Color Gradient");

    init();
    glutDisplayFunc(display);
    glutMainLoop();

    return 0;
}
