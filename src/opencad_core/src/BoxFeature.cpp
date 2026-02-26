#include <opencad/core/features/BoxFeature.h>

#include <opencad/core/Document.h>

#include <sstream>

namespace opencad::core::features {

static opencad::base::Result<double> readDouble(const opencad::core::DocumentObject& obj, std::string_view key)
{
    const auto* p = obj.tryProperty(key);
    if (!p)
        return opencad::base::Status(opencad::base::StatusCode::NotFound, "Missing property: " + std::string(key));

    if (const auto* v = std::get_if<double>(&p->value))
        return *v;

    if (const auto* i = std::get_if<std::int64_t>(&p->value))
        return static_cast<double>(*i);

    return opencad::base::Status(opencad::base::StatusCode::InvalidArgument,
                                 "Property has non-numeric type: " + std::string(key));
}

BoxFeature::BoxFeature() : Feature("PartDesign::Box")
{
    setLabel("Box");
    setProperty(opencad::core::Property{"Length", 10.0});
    setProperty(opencad::core::Property{"Width", 10.0});
    setProperty(opencad::core::Property{"Height", 10.0});
}

opencad::base::Status BoxFeature::execute(opencad::core::Document&)
{
    const auto Lr = readDouble(*this, "Length");
    if (!Lr.ok())
        return Lr.status();

    const auto Wr = readDouble(*this, "Width");
    if (!Wr.ok())
        return Wr.status();

    const auto Hr = readDouble(*this, "Height");
    if (!Hr.ok())
        return Hr.status();

    const double L = Lr.value();
    const double W = Wr.value();
    const double H = Hr.value();

    std::ostringstream oss;
    oss << "BOX(" << L << "," << W << "," << H << ")";

    setProperty(opencad::core::Property{"Output", oss.str()});
    return ok();
}

} // namespace opencad::core::features
