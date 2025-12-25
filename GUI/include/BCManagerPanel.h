
#pragma once
#include <QWidget>
#include <vector>
#include "Types.h"


class QPushButton; class QComboBox; class QDoubleSpinBox; class QListWidget;

struct FaceBC {
    BCType type{BCType::Flux};
    double value{0.0};
    std::vector<long> surfaceFaceIds;
    std::vector<long> volumeCellIds;
};

struct NodeBC {
    BCType type{BCType::DirichletHead};
    double value{0.0}; // Head (m) or Well rate (m^3/s)
    std::vector<long> nodeIds;
};

class BCManagerPanel : public QWidget {
    Q_OBJECT
public:
    explicit BCManagerPanel(QWidget* parent = nullptr);

signals:
    void signalStartFacePicking();
    void signalStartNodePicking();
    void signalSelectFaceGroup(FaceGroup group);

public slots:
    void onFacePicked(long volumeCellId, long surfaceCellId);
    void onNodePicked(long pointId);

private:
    QPushButton* pickFaceBtn_{};
    QPushButton* pickNodeBtn_{};
    QComboBox* faceTypeCombo_{};
    QDoubleSpinBox* faceValueSpin_{};
    QComboBox* nodeTypeCombo_{};
    QDoubleSpinBox* nodeValueSpin_{};
    QListWidget* faceList_{};
    QListWidget* nodeList_{};

    QPushButton* grpTopBtn_{};
    QPushButton* grpBottomBtn_{};
    QPushButton* grpXMinBtn_{};
    QPushButton* grpXMaxBtn_{};
    QPushButton* grpYMinBtn_{};
    QPushButton* grpYMaxBtn_{};

    FaceBC currentFaceBC_;
    NodeBC currentNodeBC_;
    void rebuildLists();
};
