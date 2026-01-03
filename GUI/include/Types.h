#pragma once
#include <QString>
#include <QColor>

enum class SelectionMode { None, Node, Cell, Polygon };  // ← ADD Polygon
enum class Axis { X, Y, Z };

// Add ViewDirection enum for camera positioning
enum class ViewDirection { Top, Bottom, Front, Back, Left, Right };

struct ModelSettings {
    bool transient{false};
    double dt{1.0};
};

struct BoundaryConditionDef {
    int id{0};
    QString name{"BC 1"};
    QString type{"Specified Head"};  // "Specified Head", "Specified Flux", etc.
    double value{0.0};
    QColor color{QColor(255, 100, 100)}; // Default red color
};
