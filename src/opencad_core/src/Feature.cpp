#include <opencad/core/Feature.h>

namespace opencad::core {

Feature::Feature(std::string typeName) : DocumentObject(std::move(typeName)) {}

Feature::~Feature() = default;

opencad::base::Status Feature::execute(Document&)
{
    // Base feature does nothing. Concrete features override.
    return ok();
}

} // namespace opencad::core
