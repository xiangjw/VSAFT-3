#pragma once

#include "DataLayerExport.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <QtGui/QColor>

namespace Model {

/**
 * @brief Boundary condition types
 */
enum class BCType { 
    NoFlow = 0, 
    ConstantHead = 1, 
    ConstantFlux = 2, 
    Well = 3 
};

/**
 * @brief Face-based boundary condition
 */
struct DATALAYER_API FaceBoundaryCondition {
    // Explicitly declare special members for proper DLL export
    FaceBoundaryCondition();
    ~FaceBoundaryCondition();
    FaceBoundaryCondition(const FaceBoundaryCondition&);
    FaceBoundaryCondition& operator=(const FaceBoundaryCondition&);
    FaceBoundaryCondition(FaceBoundaryCondition&&) noexcept;
    FaceBoundaryCondition& operator=(FaceBoundaryCondition&&) noexcept;

    long faceId{-1};
    BCType type{BCType::NoFlow};
    double value{0.0};  // Head (m) or Flux (m³/day)
    std::string name;
    QColor color{200, 100, 100};

    bool isValid() const;
    std::string validationMessage() const;
};

/**
 * @brief Node-based boundary condition (wells, point sources)
 */
struct DATALAYER_API NodeBoundaryCondition {
    // Explicitly declare special members for proper DLL export
    NodeBoundaryCondition();
    ~NodeBoundaryCondition();
    NodeBoundaryCondition(const NodeBoundaryCondition&);
    NodeBoundaryCondition& operator=(const NodeBoundaryCondition&);
    NodeBoundaryCondition(NodeBoundaryCondition&&) noexcept;
    NodeBoundaryCondition& operator=(NodeBoundaryCondition&&) noexcept;

    long nodeId{-1};
    BCType type{BCType::Well};
    double value{0.0};  // Pumping rate (m³/day) or head (m)
    std::string name;
    QColor color{100, 200, 100};

    bool isValid() const;
    std::string validationMessage() const;
};

/**
 * @brief Container for all boundary condition data
 */
class DATALAYER_API BoundaryConditionData {
public:
    BoundaryConditionData();
    ~BoundaryConditionData() = default;

    // Face BCs
    void addFaceBC(const FaceBoundaryCondition& bc);
    void updateFaceBC(long faceId, const FaceBoundaryCondition& bc);
    void removeFaceBC(long faceId);
    const FaceBoundaryCondition* getFaceBC(long faceId) const;
    const std::vector<FaceBoundaryCondition>& getAllFaceBCs() const { return faceBCs_; }
    
    // Node BCs
    void addNodeBC(const NodeBoundaryCondition& bc);
    void updateNodeBC(long nodeId, const NodeBoundaryCondition& bc);
    void removeNodeBC(long nodeId);
    const NodeBoundaryCondition* getNodeBC(long nodeId) const;
    const std::vector<NodeBoundaryCondition>& getAllNodeBCs() const { return nodeBCs_; }
    
    // Clear all
    void clearAll();
    void clearFaceBCs();
    void clearNodeBCs();
    
    // Statistics
    int getFaceBCCount() const { return static_cast<int>(faceBCs_.size()); }
    int getNodeBCCount() const { return static_cast<int>(nodeBCs_.size()); }
    
    // Validation
    bool isValid() const;
    std::string validationMessage() const;

private:
    std::vector<FaceBoundaryCondition> faceBCs_;
    std::vector<NodeBoundaryCondition> nodeBCs_;
    
    std::unordered_map<long, size_t> faceIndexMap_;  // faceId -> index in faceBCs_
    std::unordered_map<long, size_t> nodeIndexMap_;  // nodeId -> index in nodeBCs_
};

} // namespace Model
