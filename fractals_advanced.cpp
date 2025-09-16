/*
 * This file implements two recursive functions, drawSierpinskiTriangle which draws
 * concentric triangles of a given order inputted by the user, and floodFill, which
 * uses an image of many multi-colored rectangles and when the user clicks, whatever
 * color that pixel was, it will be replaced by the fill color.
 * Additional features added: color change for different levels of sierpinski triangles.
 * See lines 22, 25-29, 47, 67-87.
 *
 */

#include "fractals.h"
using namespace std;

/* Function Prototypes */
int nextPixel(GWindow& gw, int x, int y, int color, int& numPixels, int currColor);
int floodFill(GWindow& gw, int x, int y, int color);
void drawSierpinskiTriangle(GWindow& gw, double x, double y, double size, int order);
void drawFirstTriangle(GWindow& gw, double x, double y, double size);
int chooseColor(int order);

/* Constants for additional feature color changing in sierpinski*/
const int PINK = 0xFFAFAF;
const int CYAN = 0x00FFFF;
const int GREEN = 0x00FF00;
const int MAGENTA = 0xFF00FF;
const int PURPLE = 0xFF00FF;

/*
 * Function: drawSierpinskiTriangle
 * Usage:drawSierpinskiTriangle(window, x, y, size, order);
 * --------------------------------------------------------
 * Draws concentric triangles according to the Sierpinski rule, with the number of
 * inner triangles determined by the user's desired order.
 *
 */
void drawSierpinskiTriangle(GWindow& gw, double x, double y, double size, int order) {
    if(x<0 || y<0 || order<0) {
        throw "Error exception. Cannot produce a negative order Sierpinski Triangle.";
    }
    // throwing a string exception
    if (order < 1) {
        return;
    }
    if (order == 1) {
        drawFirstTriangle(gw, x, y, size);
    } else {
        int color = chooseColor(order);
        if(color > 0) {
            gw.setColor(color);
        }
        drawSierpinskiTriangle(gw, x, y, size/2, order - 1);
        drawSierpinskiTriangle(gw, x + size/2, y, size/2, order - 1);
        drawSierpinskiTriangle(gw, x + size/4, y +(size*sqrt(3))/4, size/2, order - 1);
    }
}

/*
 * Function: drawFirstTriangle()
 * -----------------------------
 * Draws the single triangle for order of 1.
 */
void drawFirstTriangle(GWindow& gw, double x, double y, double size) {
    gw.drawLine(x, y, x + size, y);
    gw.drawLine(x, y, x + (size/2), y + (size)*sqrt(3)/2);
    gw.drawLine(x + size, y, x + (size/2), y + (size)*sqrt(3)/2);
}

/*
 * Function: chooseColor()
 * -----------------------
 * This extra feature function takes in the triangle order entered and sets
 * a certain color for each level. It returns the int RGB enum value of the color,
 * declared as constant variables according to their names.
 */

int chooseColor(int order){
    if ((order % 10) == 0 ||(order % 10) == 1) {
      return MAGENTA;
    } else if ((order % 10) == 2 || (order % 10) == 3) {
       return CYAN;
    } else if ((order % 10) == 4 || (order % 10) == 5) {
       return PURPLE;
    } else if ((order % 10) == 6 || (order % 10) == 7) {
      return GREEN;
    } else if ((order % 10) == 8 || (order % 10) == 9) {
      return PINK;
    } else {
    return -1;
}
}


/*
 * Function:floodFill
 * Usage:floodFill(window, x, y, color);
 * ----------------------
 * Fills all squares of the currently clicked square's color with the user's desired fill color.
 * For parameters, this function takes a reference to the GUI window, gw, the x and y coordinates
 * of the user's mouseclick, and the desired fill color. The function returns (as an int) the number
 * of pixels that changed color. If the user clicks outside of the canvas it throws an error
 * exception, and if the user tries to fill a rectangle that is already the given fill color, the
 * function immediately returns 0. The function recursively executes the floodFill by calling a
 * helper function, nextPixel.
 */

int floodFill(GWindow& gw, int x, int y, int color) {
    int currColor = gw.getPixel(x,y); // get color of current pixel before fill
    int numPixels = 0;
    if(!gw.inCanvasBounds(x, y)) {
        throw "Error: string exception. Invalid user entry";
    }
    if(color == currColor) { // do not recurse or fill if pixel is already the fill color
        return 0;
    }
    // else, recurse on pixel and its neighbors
    return nextPixel(gw, x, y, color, numPixels, currColor);
}

/*
 * Function: nextPixel
 * -------------------
 * This helper function executes the recursive part of the floodFill function, taking as parameters
 * a reference to the GUI window, the x-y position of the user's mouse click, a counter for the number
 * of pixels that changed color, and the current color of the pixel clicked. If the user clicks on a
 * valid pixel (i.e. that is within the canvas bounds, with x-y coordinates greater than 0), this function
 * changes the pixel's color to the fill color entered, increments the number of pixels colored counter,
 * and explores the immediate surrounding pixels, recursing on the pixels below, above, to the left and
 * to the right of the current one. The floodfill stops when it reaches a pixel that is not the same
 * color as the first pixel clicked, and this function returns the number of pixels that changed color.
 */

int nextPixel(GWindow& gw, int x, int y, int color, int& numPixels, int currColor) {
    // if pixel clicked is a valid entry, proceed with floodFill
    if(currColor == gw.getPixel(x,y) && y<(gw.getCanvasHeight()-1) && x<(gw.getCanvasWidth()-1) && x>0 && y>0 ) {
        gw.setPixel(x, y, color); // change pixel color
        numPixels++;
        nextPixel(gw, x, y-1, color, numPixels, currColor); // recurse on neighbours
        nextPixel(gw, x-1, y, color, numPixels, currColor);
        nextPixel(gw, x, y+1, color, numPixels, currColor);
        nextPixel(gw, x+1, y, color, numPixels, currColor);
    }
    return numPixels;
}


