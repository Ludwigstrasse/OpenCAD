#include <opencad/core/DocumentObject.h>

namespace opencad::core {

DocumentObject::DocumentObject(std::string typeName) : _typeName(std::move(typeName)) {}

DocumentObject::~DocumentObject() = default;

const Property* DocumentObject::tryProperty(std::string_view key) const
{
    auto it = _props.find(std::string(key));
    if (it == _props.end())
        return nullptr;
    return &it->second;
}

Property* DocumentObject::tryProperty(std::string_view key)
{
    auto it = _props.find(std::string(key));
    if (it == _props.end())
        return nullptr;
    return &it->second;
}

void DocumentObject::setProperty(Property p)
{
    if (p.key.empty())
        return;
    _props[p.key] = std::move(p);
}

} // namespace opencad::core
