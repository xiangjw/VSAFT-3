#pragma once
#include <QString>
#include <QColor>

enum class SelectionMode { None, Node, Cell };
enum class Axis { X, Y, Z };

// Add ViewDirection enum for camera positioning
enum class ViewDirection { Top, Bottom, Front, Back, Left, Right };

struct ModelSettings {
    bool transient{false};
    double dt{1.0};
};

struct MaterialDef {
    int id{0};
    QString name{"Zone1"};
    double Kx{1e-5}, Ky{1e-5}, Kz{1e-6};
    double Ss{1e-5};
    double porosity{0.3};
    QColor color{QColor(51, 153, 204)}; // Default blue color
};

struct BoundaryConditionDef {
    int id{0};
    QString name{"BC 1"};
    QString type{"Specified Head"};  // "Specified Head", "Specified Flux", etc.
    double value{0.0};
    QColor color{QColor(255, 100, 100)}; // Default red color
};
