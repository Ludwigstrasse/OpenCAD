#pragma once

#include <opencad/base/Status.h>
#include <opencad/core/DocumentObject.h>

#include <string>

namespace opencad::core {

class Document;

// Constraint-based CAD concept: a feature is an executable node that produces geometry from parameters.
class Feature : public DocumentObject {
public:
    explicit Feature(std::string typeName);
    ~Feature() override;

    // Execute the feature. On failure, return a non-OK status.
    virtual opencad::base::Status execute(Document& doc);

protected:
    static opencad::base::Status ok() { return opencad::base::Status::Ok(); }

    static opencad::base::Status fail(opencad::base::StatusCode code, std::string message)
    {
        return opencad::base::Status(code, std::move(message));
    }
};

} // namespace opencad::core
