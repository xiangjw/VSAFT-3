#pragma once

#include "ModelExport.h"
#include <optional>
#include <variant>
#include <string>

namespace Model {

/**
 * @brief Node state for hydraulic and transport simulation
 * Represents the solution variables at a computational node
 * 
 * Design principles:
 * - std::optional for uninitialized values
 * - Separate computed vs prescribed values
 * - Validation built-in
 * - Modern C++20 features
 */
class MODEL_EXPORT State {
public:
    State() = default;
    ~State() = default;

    // ========== Hydraulic Variables ==========
    
    // Head (Dirichlet BC or computed solution)
    std::optional<double> head() const { return head_; }
    void setHead(double value) { head_ = value; }
    void clearHead() { head_.reset(); }
    bool hasHead() const { return head_.has_value(); }
    
    // Flux (Neumann BC or computed flux)
    std::optional<double> flux() const { return flux_; }
    void setFlux(double value) { flux_ = value; }
    void clearFlux() { flux_.reset(); }
    bool hasFlux() const { return flux_.has_value(); }
    
    // Pressure head (computed)
    std::optional<double> pressureHead() const { return pressureHead_; }
    void setPressureHead(double value) { pressureHead_ = value; }
    
    // Water content (for unsaturated flow)
    std::optional<double> waterContent() const { return waterContent_; }
    void setWaterContent(double value) { waterContent_ = value; }
    
    // ========== Transport Variables ==========
    
    // Concentration (Dirichlet BC or computed solution)
    std::optional<double> concentration() const { return concentration_; }
    void setConcentration(double value) { concentration_ = value; }
    void clearConcentration() { concentration_.reset(); }
    bool hasConcentration() const { return concentration_.has_value(); }
    
    // Solute flux (Neumann BC or computed)
    std::optional<double> soluteFlux() const { return soluteFlux_; }
    void setSoluteFlux(double value) { soluteFlux_ = value; }
    void clearSoluteFlux() { soluteFlux_.reset(); }
    bool hasSoluteFlux() const { return soluteFlux_.has_value(); }
    
    // ========== Velocity Field (computed) ==========
    
    struct Velocity {
        double vx{0.0};
        double vy{0.0};
        double vz{0.0};
        
        double magnitude() const;
    };
    
    std::optional<Velocity> velocity() const { return velocity_; }
    void setVelocity(const Velocity& v) { velocity_ = v; }
    void setVelocity(double vx, double vy, double vz) { 
        velocity_ = Velocity{vx, vy, vz}; 
    }
    
    // ========== Status & Validation ==========
    
    enum class Status {
        Uninitialized,  // No values set
        Initial,        // Initial condition set
        Converged,      // Solution converged
        NotConverged,   // Solution not converged
        BCApplied       // Boundary condition applied
    };
    
    Status status() const { return status_; }
    void setStatus(Status s) { status_ = s; }
    
    bool isValid() const;
    std::string validationMessage() const;
    
    // ========== Bulk Operations ==========
    
    // Reset to uninitialized state
    void clear();
    
    // Check if any value is set
    bool isEmpty() const;
    
    // Copy only hydraulic variables
    void copyHydraulic(const State& other);
    
    // Copy only transport variables
    void copyTransport(const State& other);

private:
    // Hydraulic
    std::optional<double> head_;
    std::optional<double> flux_;
    std::optional<double> pressureHead_;
    std::optional<double> waterContent_;
    
    // Transport
    std::optional<double> concentration_;
    std::optional<double> soluteFlux_;
    
    // Velocity
    std::optional<Velocity> velocity_;
    
    // Status
    Status status_{Status::Uninitialized};
};

// Helper to convert status to string
MODEL_EXPORT std::string statusToString(State::Status status);

} // namespace Model