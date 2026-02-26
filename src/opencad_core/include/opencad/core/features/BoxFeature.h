#pragma once

#include <opencad/core/Feature.h>

namespace opencad::core::features {

// A tiny, dependency-free example feature that demonstrates:
// - typed parameters (properties)
// - history execution hook (execute)
// In a real CAD kernel this would create an OCCT B-Rep box.
class BoxFeature final : public opencad::core::Feature {
public:
    BoxFeature();

    opencad::base::Status execute(opencad::core::Document& doc) override;
};

} // namespace opencad::core::features
