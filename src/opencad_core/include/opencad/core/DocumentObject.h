#pragma once

#include <opencad/core/Ids.h>
#include <opencad/core/Property.h>

#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace opencad::core {

// FreeCAD-like concept: a Document holds a graph of DocumentObjects (features, datums, groups).
// Each object exposes a set of named properties.
class DocumentObject {
public:
    explicit DocumentObject(std::string typeName);
    virtual ~DocumentObject();

    const ObjectId& id() const { return _id; }
    // For persistence only. Do not call for new objects.
    void setIdForLoad(ObjectId id) { _id = id; }
    const std::string& typeName() const { return _typeName; }

    const std::string& label() const { return _label; }
    void setLabel(std::string l) { _label = std::move(l); }

    // Dependencies define the "history" / evaluation order.
    const std::vector<ObjectId>& dependencies() const { return _deps; }
    void setDependencies(std::vector<ObjectId> deps) { _deps = std::move(deps); }

    const std::unordered_map<std::string, Property>& properties() const { return _props; }

    const Property* tryProperty(std::string_view key) const;
    Property* tryProperty(std::string_view key);

    void setProperty(Property p);

protected:
    ObjectId _id{newObjectId()};
    std::string _typeName;
    std::string _label;
    std::vector<ObjectId> _deps;
    std::unordered_map<std::string, Property> _props;
};

} // namespace opencad::core
