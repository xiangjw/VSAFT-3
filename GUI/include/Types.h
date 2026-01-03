#pragma once

#include <QColor>
#include "ModelSettings.h"  // ✅ Include from Model instead of duplicating

// ========== Enumerations ==========

enum class SelectionMode {
    None,
    Cell,
    Node,
    Polygon
};

enum class Axis {
    X, Y, Z
};

enum class ViewDirection {
    Top,
    Bottom,
    Front,
    Back,
    Left,
    Right
};

// ModelSettings and SimulationType are now defined in Model/include/ModelSettings.h

// ========== Color Utilities ==========

namespace ColorUtils {

/**
 * @brief Get a visually distinct color from a predefined palette
 * @param index Index in the color sequence (wraps around if exceeds palette size)
 * @return Distinct QColor
 */
inline QColor getDistinctColor(int index) {
    // Distinct color sequence for materials and BCs
    // Using primary and secondary colors to maximize visual distinction
    static const QColor distinctColors[] = {
        QColor(0, 0, 255),     QColor(64, 255, 0),    QColor(0, 255, 255),   QColor(255, 0, 0),     QColor(255, 0, 213),
        QColor(85, 0, 255),    QColor(255, 64, 0),    QColor(255, 255, 0),   QColor(0, 128, 255),   QColor(46, 139, 86),
        QColor(183, 0, 31),    QColor(170, 0, 255),   QColor(255, 128, 0),   QColor(102, 51, 51),   QColor(79, 99, 45),
        QColor(80, 117, 94),   QColor(255, 191, 0),   QColor(102, 102, 255), QColor(0, 0, 153),     QColor(221, 204, 255),
        QColor(153, 102, 255), QColor(51, 0, 153),    QColor(212, 127, 255), QColor(102, 0, 153),   QColor(255, 217, 249),
        QColor(255, 102, 230), QColor(153, 0, 128),   QColor(255, 204, 204), QColor(255, 102, 102), QColor(153, 0, 0),
        QColor(255, 140, 102), QColor(153, 38, 0),    QColor(255, 179, 102), QColor(153, 77, 0),    QColor(255, 242, 204),
        QColor(255, 217, 102), QColor(153, 115, 0),   QColor(255, 255, 204), QColor(255, 255, 102), QColor(153, 153, 0),
        QColor(217, 255, 204), QColor(179, 255, 153), QColor(38, 153, 0),    QColor(178, 255, 255), QColor(0, 153, 153),
        QColor(217, 236, 255), QColor(127, 191, 255), QColor(0, 77, 153),    QColor(252, 245, 151), QColor(189, 184, 107),
        QColor(51, 64, 29),    QColor(166, 83, 83),   QColor(64, 32, 32),    QColor(72, 217, 135),  QColor(30, 89, 55),
        QColor(255, 102, 128), QColor(115, 0, 19),    QColor(126, 184, 148), QColor(49, 71, 57)
    };
    
    static const int numColors = sizeof(distinctColors) / sizeof(distinctColors[0]);
    return distinctColors[index % numColors];
}

/**
 * @brief Get the total number of distinct colors available
 * @return Number of colors in the palette
 */
inline int getDistinctColorCount() {
    return 58;  // Total count from the array above
}

} // namespace ColorUtils
