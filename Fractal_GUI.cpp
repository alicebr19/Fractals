/*
 * Fractal Recursion Problems
 * This recursive program defines the members of a class representing the
 * overall graphical user interface (GUI) for this part of the program.
 * See fractalgui.h for the class and member declarations.
 *
 */

#include "fractalgui.h"
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include "filelib.h"
#include "gthread.h"
#include "grid.h"
#include "gcolor.h"
#include "random.h"
#include "strlib.h"
#include "timer.h"
#include "fractals.h"

/*static*/ const int FractalGUI::WINDOW_WIDTH = 800;
/*static*/ const int FractalGUI::WINDOW_HEIGHT = 650;
/*static*/ const int FractalGUI::FLOOD_FILL_NUM_SHAPES = 100;
/*static*/ const int FractalGUI::FLOOD_FILL_MIN_RECT_SIZE = 20;
/*static*/ const int FractalGUI::FLOOD_FILL_MAX_RECT_SIZE = 100;
/*static*/ const int FractalGUI::DRAG_RECT_COLOR = 0xaa8822;
/*static*/ const int FractalGUI::MIN_ORDER = -10;
/*static*/ const int FractalGUI::MAX_ORDER = 50;

/*static*/ FractalGUI* FractalGUI::_instance = nullptr;

/*static*/ FractalGUI* FractalGUI::instance() {
    if (!_instance) {
        _instance = new FractalGUI();
        _instance->initialize();
    }
    return _instance;
}

FractalGUI::FractalGUI()
        : _window(nullptr),
          _sierpinskiButton(nullptr),
          _htreeButton(nullptr),
          _treeButton(nullptr),
          _mandelbrotButton(nullptr),
          _floodFillButton(nullptr),
          _floodFillRectsButton(nullptr),
          _diffButton(nullptr),
          _clearButton(nullptr),
          _colorChooser(nullptr),
          _xField(nullptr),
          _yField(nullptr),
          _sizeField(nullptr),
          _orderField(nullptr),
          _animationBox(nullptr),
          _loadingLabel(nullptr),
          _statusBar(nullptr),
          _dragRect(nullptr),
          _dragLineH(nullptr),
          _dragLineV(nullptr),
          _fillMode(false),
          _fillInProgress(false),
          _lastComplexRange("") {
    // empty
}

FractalGUI::~FractalGUI() {
    // empty
}

void FractalGUI::clear() {
    _window->clearCanvas();
    if (_dragRect) {
        delete _dragRect;
        _dragRect = nullptr;
    }
    if (_dragLineH) {
        delete _dragLineH;
        _dragLineH = nullptr;
    }
    if (_dragLineV) {
        delete _dragLineV;
        _dragLineV = nullptr;
    }
    _window->repaint();
}

void FractalGUI::doEnabling(bool enabled) {
    Vector<GInteractor*> interactors {
        _sierpinskiButton,
        _htreeButton,
        _treeButton,
        _mandelbrotButton,
        _floodFillButton,
        _floodFillRectsButton,
        _diffButton,
        _clearButton,
        _colorChooser,
        _xField,
        _yField,
        _sizeField,
        _orderField
    };
    for (GInteractor* interactor : interactors) {
        if (interactor) {
            interactor->setEnabled(enabled);
        }
    }
}

void FractalGUI::doFloodFill(double x, double y) {
    doEnabling(false);
    std::string colorStr = _colorChooser->getSelectedItem();
    int color = getColorMap()[colorStr];

    std::ostringstream out;
    out << "Flood fill: x=" << std::dec << x << " y=" << y
        << " color " << std::hex << std::setw(6) << std::setfill('0') << color
        << std::dec << " ...";
#ifdef LOADING_LABEL_ENABLED
    _loadingLabel->setVisible(true);
#endif // LOADING_LABEL_ENABLED
    std::string statusText = out.str();
    setStatusText(statusText);
    _window->setColor(0x0);   // black; drawTree should change it
    _fillInProgress = true;

#ifdef __APPLE__
    GThread::runInNewThreadAsync([this, x, y, color]() {
#endif // __APPLE__
        Timer timmy;
        timmy.start();

        int pixelsColored = floodFill(*_window, x, y, color);
        if (!_window->isAutoRepaint()) {
            _window->repaint();
        }

        _fillInProgress = false;
        long elapsed = timmy.stop();

        std::string newStatusText = integerToString(pixelsColored) + " pixels colored "
                + " (" + longToString(elapsed) + "ms)";
        setStatusText(newStatusText);
#ifdef LOADING_LABEL_ENABLED
        _loadingLabel->setVisible(false);
#endif // LOADING_LABEL_ENABLED

        doEnabling(true);
#ifdef __APPLE__
    });
#endif // __APPLE__
}

#ifdef H_TREE_ENABLED
void FractalGUI::doHTree() {
    if (!hasAllCoords()) {
        setStatusText("Error: You must set an x, y, size, and order first.", /* isError */ true);
        return;
    }
    _fillMode = false;
    doEnabling(false);
    int x = _xField->getValueAsInteger();
    int y = _yField->getValueAsInteger();
    int size = _sizeField->getValueAsInteger();
    int centerX = x + size / 2;
    int centerY = y + size / 2;
    int order = _orderField->getValueAsInteger();

    std::string statusText = "H-tree: centerX=" + integerToString(centerX)
            + " centerY=" + integerToString(centerY)
            + " size=" + integerToString(size)
            + " order=" + integerToString(order);
    setStatusText(statusText + " ...");
#ifdef LOADING_LABEL_ENABLED
    _loadingLabel->setVisible(true);
#endif // LOADING_LABEL_ENABLED
    _window->setColor(0x0);   // black; drawTree should change it

#ifdef __APPLE__
    GThread::runInNewThreadAsync([this, centerX, centerY, size, order, statusText]() {
#endif // __APPLE__
        Timer timmy;
        timmy.start();

        drawHTree(*_window, centerX, centerY, size, order);
        if (!_window->isAutoRepaint()) {
            _window->repaint();
        }

        long elapsed = timmy.stop();
        std::string newStatusText = statusText + " (" + longToString(elapsed) + "ms)";
        setStatusText(newStatusText);
        _loadingLabel->setVisible(false);
        doEnabling(true);
#ifdef __APPLE__
    });
#endif __APPLE__
}
#endif // H_TREE_ENABLED

#ifdef MANDELBROT_SET_ENABLED
void FractalGUI::doMandelbrot() {
    if (!hasAllCoords()) {
        setStatusText("Error: You must set an x, y, size, and order first.", /* isError */ true);
        return;
    }
    _fillMode = false;
    doEnabling(false);
    int x = _xField->getValueAsInteger();
    int y = _yField->getValueAsInteger();
    int size = _sizeField->getValueAsInteger();          // TODO: size => incX/Y?
    int iterations = _orderField->getValueAsInteger();   // "order" == iterations here
    std::string colorStr = _colorChooser->getSelectedItem();
    int color = getColorMap()[colorStr];

    // try to read and parse complex number range
    Complex min(-2, -1);
    Complex max(1, 1);
    if (!readComplexRange(min, max)) {
        return;
    }

    std::string statusText = "Mandelbrot Set: x=" + integerToString(x)
            + " y=" + integerToString(y)
            + " size=" + integerToString(size)
            + " iterations=" + integerToString(iterations)
            + " color=" + colorStr;
    setStatusText(statusText + " ...");
#ifdef LOADING_LABEL_ENABLED
    _loadingLabel->setVisible(true);
#endif // LOADING_LABEL_ENABLED
    _window->setColor(0x0);   // black

#ifdef __APPLE__
    GThread::runInNewThreadAsync([this, x, y, size, min, max, iterations, color, statusText]() {
#endif // __APPLE__
        Timer timmy;
        timmy.start();

        drawMandelbrotSet(*_window, x, y, size,
                          min, max,
                          iterations, color);
        if (!_window->isAutoRepaint()) {
            _window->repaint();
        }

        long elapsed = timmy.stop();
        std::string newStatusText = statusText + " (" + longToString(elapsed) + "ms)";
        setStatusText(newStatusText);
        _loadingLabel->setVisible(false);
        doEnabling(true);
#ifdef __APPLE__
    });
#endif __APPLE__
}
#endif // MANDELBROT_SET_ENABLED

void FractalGUI::doSierpinski() {
    if (!hasAllCoords()) {
        setStatusText("Error: You must set an x, y, size, and order first.", /* isError */ true);
        return;
    }
    _fillMode = false;
    doEnabling(false);
    int x = _xField->getValueAsInteger();
    int y = _yField->getValueAsInteger();
    int size = _sizeField->getValueAsInteger();
    int order = _orderField->getValueAsInteger();
    std::string statusText = "Sierpinski triangle: x=" + integerToString(x)
            + " y=" + integerToString(y)
            + " size=" + integerToString(size)
            + " order=" + integerToString(order);
    setStatusText(statusText + " ...");
#ifdef LOADING_LABEL_ENABLED
    _loadingLabel->setVisible(true);
#endif // LOADING_LABEL_ENABLED
    _window->setColor(0x0);   // black
    _window->setLineWidth(2);

#ifdef __APPLE__
    GThread::runInNewThreadAsync([this, x, y, size, order, statusText]() {
#endif // __APPLE__
        Timer timmy;
        timmy.start();

        drawSierpinskiTriangle(*_window, x, y, size, order);
        if (!_window->isAutoRepaint()) {
            _window->repaint();
        }

        long elapsed = timmy.stop();
        std::string newStatusText = statusText + " (" + longToString(elapsed) + "ms)";
        setStatusText(newStatusText);
        _loadingLabel->setVisible(false);
        doEnabling(true);
#ifdef __APPLE__
    });
#endif // __APPLE__
}

#ifdef TREE_ENABLED
void FractalGUI::doTree() {
    if (!hasAllCoords()) {
        setStatusText("Error: You must set an x, y, size, and order first.", /* isError */ true);
        return;
    }
    _fillMode = false;
    doEnabling(false);
    int x = _xField->getValueAsInteger();
    int y = _yField->getValueAsInteger();
    int size = _sizeField->getValueAsInteger();
    int order = _orderField->getValueAsInteger();

    std::string statusText = "Recursive tree: x=" + integerToString(x)
            + " y=" + integerToString(y)
            + " size=" + integerToString(size)
            + " order=" + integerToString(order);
    setStatusText(statusText + " ...");
#ifdef LOADING_LABEL_ENABLED
    _loadingLabel->setVisible(true);
#endif // LOADING_LABEL_ENABLED
    _window->setColor(0x0);   // black; drawTree should change it

#ifdef __APPLE__
    GThread::runInNewThreadAsync([this, x, y, size, order, statusText]() {
#endif // __APPLE__
        Timer timmy;
        timmy.start();

        drawTree(*_window, x, y, size, order);
        if (!_window->isAutoRepaint()) {
            _window->repaint();
        }

        long elapsed = timmy.stop();
        std::string newStatusText = statusText + " (" + longToString(elapsed) + "ms)";
        setStatusText(newStatusText);
        _loadingLabel->setVisible(false);
        doEnabling(true);
#ifdef __APPLE__
    });
#endif // __APPLE__
}
#endif // TREE_ENABLED

void FractalGUI::floodFill_addShapes() {
    // use buffered image to store individual pixels
    double canvasWidth = _window->getCanvasWidth();
    double canvasHeight = _window->getCanvasHeight();

    // draw several random shapes
    if (FLOOD_FILL_RANDOM_SEED > 0) {
        setRandomSeed(FLOOD_FILL_RANDOM_SEED);
    }

    Vector<std::string> colorVector = getColorMap().keys();
    for (int i = 0; i < FLOOD_FILL_NUM_SHAPES; i++) {
        double w = randomInteger(FLOOD_FILL_MIN_RECT_SIZE, FLOOD_FILL_MAX_RECT_SIZE);
        double h = randomInteger(FLOOD_FILL_MIN_RECT_SIZE, FLOOD_FILL_MAX_RECT_SIZE);
        double x = randomInteger(-w, canvasWidth);
        double y = randomInteger(-h, canvasHeight);
        int color = getColorMap()[randomElement(colorVector)];
        _window->setColor(color);
        _window->setFillColor(color);
        _window->fillRect(x, y, w, h);
    }
    if (!_window->isAutoRepaint()) {
        _window->repaint();
    }
}

const Map<std::string, int>& FractalGUI::getColorMap() {
    static Map<std::string, int> colorMap;
    if (colorMap.isEmpty()) {
        colorMap["Red"]    = 0x8c1515;   // Stanford red
        colorMap["Yellow"] = 0xeeee00;   // yellow
        colorMap["Blue"]   = 0x0000cc;   // blue
        colorMap["Green"]  = 0x00cc00;   // green
        colorMap["Purple"] = 0xcc00cc;   // purple
        colorMap["Orange"] = 0xff8800;   // orange
    }
    return colorMap;
}

bool FractalGUI::hasAllCoords() {
    return _xField->valueIsInt() && _yField->valueIsInt()
            && _sizeField->valueIsInt() && _orderField->valueIsInt();
}


/*
 * Helper to create one button in the GUI.
 */
static GButton* createButton(const std::string& cmd, const std::string& icon) {
    GButton* button = new GButton();
    if (!cmd.empty()) {
        button->setText(cmd);
    }
    button->setTextPosition(GInteractor::TEXT_UNDER_ICON);
    button->setActionCommand(cmd);
    button->setTooltip(cmd);
    if (!icon.empty()) {
        button->setIcon(icon);
    }
    return button;
}

void FractalGUI::initialize() {
    GObject::setAntiAliasing(false);
    _fillMode = false;
    _fillInProgress = false;
    _dragRect = nullptr;
    _dragLineH = nullptr;
    _dragLineV = nullptr;
    _lastComplexRange = "(-2-1i) .. (1+1i)";

    // create window
    _window = new GWindow(WINDOW_WIDTH, WINDOW_HEIGHT, /* visible */ false);
    _window->setResizable(true);
    _window->setTitle("CS 106B/X Fractals");
    _window->setExitOnClose(true);

    _window->setMouseListener([this](GEvent mouseEvent) {
        int mx = (int) mouseEvent.getX();
        int my = (int) mouseEvent.getY();
        if (mx < 0 || my < 0
                || mx >= _window->getCanvasWidth()
                || my >= _window->getCanvasHeight()) {
            return;
        }
        if (mouseEvent.getType() == MOUSE_MOVED) {
            if (!_fillInProgress) {
                int px = _window->getPixel(mx, my);
                std::string statusText = "(x=" + integerToString(mx) + ", y=" + integerToString(my)
                        + "), color=" + GColor::convertRGBToColor(px);
                setStatusText(statusText);
            }
        } else if (mouseEvent.getType() == MOUSE_PRESSED) {
            if (!mouseEvent.isLeftClick()) {
                if (_dragRect) {
                    _window->remove(_dragRect);
                    _window->remove(_dragLineH);
                    _window->remove(_dragLineV);
                    delete _dragRect;
                    delete _dragLineH;
                    delete _dragLineV;
                    _dragRect = nullptr;
                    _dragLineH = nullptr;
                    _dragLineV = nullptr;
                    _window->repaint();
                    return;
                }
            }

            _xField->setValue(mx);
            _yField->setValue(my);

            if (_fillMode && !_fillInProgress) {
                doFloodFill(mx, my);
            }
        } else if (mouseEvent.getEventType() == MOUSE_DRAGGED) {
            if (!_fillMode) {
                int x = _xField->getValueAsInteger();
                int y = _yField->getValueAsInteger();
                if (mx > x && my > y) {
                    int size = std::min(mx - x, my - y);
                    _sizeField->setValue(size);
                    if (_dragRect) {
                        _dragRect->setBounds(x, y, size, size);
                        _dragLineH->setStartPoint(x, y + size / 2);
                        _dragLineH->setEndPoint(x + size, y + size / 2);
                        _dragLineV->setStartPoint(x + size / 2, y);
                        _dragLineV->setEndPoint(x + size / 2, y + size);
                    } else {
                        _dragRect = new GRect(x, y, size, size);
                        _dragRect->setColor(DRAG_RECT_COLOR);
                        // dragRect->setLineWidth(2);
                        _dragLineH = new GLine(x, y + size / 2,
                                              x + size, y + size / 2);
                        _dragLineH->setColor(DRAG_RECT_COLOR);
                        _dragLineH->setLineStyle(GLine::LINE_DASH);
                        _dragLineV = new GLine(x + size / 2, y,
                                              x + size / 2, y + size);
                        _dragLineV->setColor(DRAG_RECT_COLOR);
                        _dragLineV->setLineStyle(GLine::LINE_DASH);
                        _window->add(_dragRect);
                        _window->add(_dragLineH);
                        _window->add(_dragLineV);
                    }
                }
            }
        } else if (mouseEvent.getEventType() == MOUSE_RELEASED) {
            if (!_fillMode && _dragRect) {
                _window->remove(_dragRect);
                _window->remove(_dragLineH);
                _window->remove(_dragLineV);
                delete _dragRect;
                delete _dragLineH;
                delete _dragLineV;
                _dragRect = nullptr;
                _dragLineH = nullptr;
                _dragLineV = nullptr;
            }
        }
    });

    // create controls
#ifdef SIERPINSKI_ENABLED
    _sierpinskiButton = createButton("S.Triangle", "triangle-icon.png");
    _sierpinskiButton->setActionListener([this]() {
        this->doSierpinski();
    });
#endif // SIERPINSKI_ENABLED

#ifdef H_TREE_ENABLED
    _htreeButton = createButton("H Tree", "h-icon.png");
    _htreeButton->setActionListener([this]() {
        this->doHTree();
    });
#endif // H_TREE_ENABLED

#ifdef TREE_ENABLED
    _treeButton = createButton("Tree", "tree-icon.png");
    _treeButton->setActionListener([this]() {
        this->doTree();
    });
#endif // TREE_ENABLED

#ifdef MANDELBROT_SET_ENABLED
    _mandelbrotButton = createButton("M.Set", "mandelbrot-icon.png");
    _mandelbrotButton->setActionListener([this]() {
        this->doMandelbrot();
    });
#endif // MANDELBROT_SET_ENABLED

#ifdef FLOOD_FILL_ENABLED
    _floodFillButton = createButton("Flood Fill", "paintbrush-icon.png");
    _floodFillButton->setActionListener([this]() {
        this->_fillMode = true;
    });
    _floodFillRectsButton = createButton("Rects", "");
    _floodFillRectsButton->setActionListener([this]() {
        this->setStatusText("Flood fill: adding rectangles");
        this->floodFill_addShapes();
        this->_fillMode = true;
    });
#endif // FLOOD_FILL_ENABLED

    _diffButton = createButton("Diff", "diff-icon.png");
    _diffButton->setActionListener([this](GEvent event) {
        if (event.isShiftKeyDown()) {
            // save current window to an image (probably for teacher only)
            std::string filename = GFileChooser::showSaveDialog();
            if (!filename.empty()) {
                if (!fileExists(filename)
                        || GOptionPane::showConfirmDialog("File " + getTail(filename) + " exists. Overwrite?")) {
                    _window->saveCanvasPixels(filename);
                    setStatusText("Graphical output saved to " + getTail(filename) + ".");
                }
            }
        } else {
            // pop up DiffImage tool
            std::string filename = GFileChooser::showOpenDialog(
                        /* parent */ this->_window->getWidget(),
                        "Choose image to compare to",
                        "output/");
            if (!filename.empty()) {
                this->_window->compareToImage(filename);
            }
        }
    });

    _clearButton = createButton("Clear", "recycle-icon.png");
    _clearButton->setActionListener([this]() {
        this->clear();
        this->_fillMode = false;
        this->setStatusText("Graphics cleared.");
    });

    _colorChooser = new GChooser();
    _colorChooser->setTooltip("Fill Color");
    _colorChooser->addItems(getColorMap().keys());
    _statusBar = new GLabel(" ");
    _animationBox = new GCheckBox("Animate?", /* checked */ true);
    _animationBox->setActionListener([this]() {
        this->_window->setAutoRepaint(this->_animationBox->isChecked());
    });

    // equalize width of west widgets
    Vector<GInteractor*> westInteractors {
        _sierpinskiButton,
        _htreeButton,
        _treeButton,
        _mandelbrotButton,
        _floodFillButton,
        _floodFillRectsButton,
        _diffButton,
        _clearButton,
        _colorChooser};

    double maxWidth = -1;
    for (GInteractor* interactor : westInteractors) {
        if (!interactor) { continue; }
        maxWidth = std::max(maxWidth, interactor->getWidth());
    }
    for (GInteractor* interactor : westInteractors) {
        if (!interactor) { continue; }
        interactor->setWidth(maxWidth);
    }

    int screenWidth  = std::max(500, static_cast<int>(GWindow::getScreenWidth()));
    int screenHeight = std::max(500, static_cast<int>(GWindow::getScreenHeight()));
    _xField = new GTextField(/* value */ 0, /* min */ 0, /* max */ screenWidth);
    _xField->setMaxLength(4);
    _xField->setPlaceholder("x");
    _yField = new GTextField(/* value */ 0, /* min */ 0, /* max */ screenHeight);
    _yField->setPlaceholder("y");
    _sizeField = new GTextField(/* value */ 0, /* min */ 0, /* max */ std::max(screenWidth, screenHeight));
    _sizeField->setPlaceholder("size");
    _loadingLabel = new GLabel();
    _loadingLabel->setIcon("progress.gif");
    _loadingLabel->setEnabled(false);
    _loadingLabel->setVisible(false);
    _orderField = new GTextField(/* value */ 0, /* min */ MIN_ORDER, /* max */ MAX_ORDER);
    _orderField->setMaxLength(2);
    _orderField->setValue(1);
    _orderField->setPlaceholder("order");

    // perform layout
    _window->addToRegion(new GLabel("x"), "North");
    _window->addToRegion(_xField, "North");
    _window->addToRegion(new GLabel("y"), "North");
    _window->addToRegion(_yField, "North");
    _window->addToRegion(new GLabel("size"), "North");
    _window->addToRegion(_sizeField, "North");
    _window->addToRegion(new GLabel("order"), "North");
    _window->addToRegion(_orderField, "North");
    _window->addToRegion(_animationBox, "North");
    _window->addToRegion(_loadingLabel, "North");
    _loadingLabel->setVisible(false);

#ifdef SIERPINSKI_ENABLED
    _window->addToRegion(_sierpinskiButton, "West");
#endif // SIERPINSKI_ENABLED

#ifdef H_TREE_ENABLED
    _window->addToRegion(_htreeButton, "West");
#endif // H_TREE_ENABLED

#ifdef TREE_ENABLED
    _window->addToRegion(_treeButton, "West");
#endif // TREE_ENABLED

#ifdef MANDELBROT_SET_ENABLED
    _window->addToRegion(_mandelbrotButton, "West");
#endif // MANDELBROT_SET_ENABLED

#ifdef FLOOD_FILL_ENABLED
    _window->addToRegion(_floodFillButton, "West");
    _window->addToRegion(_floodFillRectsButton, "West");
    _window->addToRegion(_colorChooser, "West");
#endif // FLOOD_FILL_ENABLED

    _window->addToRegion(_diffButton, "West");
    _window->addToRegion(_clearButton, "West");

    _window->addToRegion(_statusBar, "South");

    _loadingLabel->setVisible(false);

    _window->pack();
    _window->setWidth(WINDOW_WIDTH);
    _window->center();
    _window->setVisible(true);
}

#ifdef MANDELBROT_SET_ENABLED
bool FractalGUI::readComplexRange(Complex& min, Complex& max) {
    std::string complexRange = GOptionPane::showInputDialog(
                "Complex number range, in (min .. max) format?",
                /* title */ "",
                /* initial value */ _lastComplexRange);
    if (complexRange.empty()) {
        return false;   // canceled
    }

    // add a bit of spacing to the complex number string;
    // this seems to help with istream parsing inconsistencies on Mac OS
    complexRange = stringReplace(complexRange, "i", " i");
    complexRange = stringReplace(complexRange, "+", " +");
    complexRange = stringReplace(complexRange, "-", " -");

    std::string throwaway;   // for ".."
    std::istringstream rangeInput(complexRange);
    if (!(rangeInput >> min >> throwaway >> max) || min.real() >= max.real() || min.imag() >= max.imag()) {
        std::string status = "Error: Invalid complex number range; using default of "
                + min.toString() + " .. " + max.toString();
        setStatusText(status, /* isError */ true);
        std::cout << status << std::endl;
        return false;
    } else {
        _lastComplexRange = complexRange;
    }

    return true;
}
#endif // MANDELBROT_SET_ENABLED

void FractalGUI::setStatusText(const std::string& text, bool isError) {
    _statusBar->setColor(isError ? 0xbb0000 : 0x0);
    _statusBar->setText(text);
}

/*
 * Main function to run the program.
 */
int main() {
    FractalGUI::instance();
    return 0;
}
