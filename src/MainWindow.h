#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>

class CADViewer;

/**
 * @brief Main application window
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override = default;

private slots:
    void createExampleGeometry();
    void createLoftExample();
    void createCircleExample();
    void clearAll();
    void resetView();

private:
    void setupUI();
    void createToolbar();
    
    CADViewer* m_viewer;
};

#endif // MAINWINDOW_H
