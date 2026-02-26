#include <opencad/storage/JsonCppDocumentCodec.h>

#include <opencad/base/time/Time.h>
#include <opencad/core/Ids.h>
#include <opencad/core/features/BoxFeature.h>

#include <json/json.h>

#include <algorithm>
#include <charconv>
#include <memory>
#include <string>
#include <vector>

namespace opencad::storage {

static Json::Value propertyToJson(const opencad::core::Property& p)
{
    Json::Value o(Json::objectValue);

    const auto t = opencad::core::propertyType(p.value);
    switch (t) {
    case opencad::core::PropertyType::Null:
        o["t"] = "null";
        o["v"] = Json::Value(Json::nullValue);
        break;
    case opencad::core::PropertyType::Bool:
        o["t"] = "bool";
        o["v"] = std::get<bool>(p.value);
        break;
    case opencad::core::PropertyType::Int:
        // Stored as string to avoid any consumer parsing as IEEE754 double.
        o["t"] = "int";
        o["v"] = std::to_string(std::get<std::int64_t>(p.value));
        break;
    case opencad::core::PropertyType::Double:
        o["t"] = "double";
        o["v"] = std::get<double>(p.value);
        break;
    case opencad::core::PropertyType::String:
        o["t"] = "string";
        o["v"] = std::get<std::string>(p.value);
        break;
    }

    o["flags"] = static_cast<Json::UInt64>(static_cast<std::uint32_t>(p.flags));
    return o;
}

static std::int64_t getInt64Or(const Json::Value& o, const char* key, std::int64_t def)
{
    const auto& v = o[key];
    if (v.isNull())
        return def;
    if (v.isInt64())
        return v.asInt64();
    if (v.isUInt64())
        return static_cast<std::int64_t>(v.asUInt64());
    if (v.isDouble())
        return static_cast<std::int64_t>(v.asDouble());
    if (v.isString()) {
        const auto s = v.asString();
        std::int64_t out = def;
        auto [p2, ec] = std::from_chars(s.data(), s.data() + s.size(), out);
        if (ec == std::errc() && p2 == s.data() + s.size())
            return out;
    }
    return def;
}

static std::string getStringOr(const Json::Value& o, const char* key, std::string def)
{
    const auto& v = o[key];
    if (!v.isString())
        return def;
    return v.asString();
}

static opencad::core::PropertyValue jsonToValue(const Json::Value& o)
{
    const std::string t = getStringOr(o, "t", "");
    const auto& v = o["v"];

    if (t == "bool")
        return v.isBool() ? opencad::core::PropertyValue{v.asBool()} : opencad::core::PropertyValue{};

    if (t == "double") {
        if (v.isDouble())
            return opencad::core::PropertyValue{v.asDouble()};
        if (v.isInt64() || v.isUInt64())
            return opencad::core::PropertyValue{static_cast<double>(v.asDouble())};
        return opencad::core::PropertyValue{};
    }

    if (t == "int") {
        if (v.isInt64())
            return opencad::core::PropertyValue{v.asInt64()};
        if (v.isUInt64())
            return opencad::core::PropertyValue{static_cast<std::int64_t>(v.asUInt64())};
        if (v.isString()) {
            const auto s = v.asString();
            std::int64_t out = 0;
            auto [p2, ec] = std::from_chars(s.data(), s.data() + s.size(), out);
            return (ec == std::errc() && p2 == s.data() + s.size()) ? opencad::core::PropertyValue{out}
                                                                    : opencad::core::PropertyValue{};
        }
        return opencad::core::PropertyValue{};
    }

    if (t == "string")
        return v.isString() ? opencad::core::PropertyValue{v.asString()} : opencad::core::PropertyValue{};

    return opencad::core::PropertyValue{};
}

static opencad::core::Property jsonToProperty(const std::string& key, const Json::Value& o)
{
    opencad::core::Property p;
    p.key = key;
    p.value = jsonToValue(o);
    p.flags = static_cast<opencad::core::PropertyFlags>(static_cast<std::uint32_t>(getInt64Or(o, "flags", 0)));
    return p;
}

static Json::Value objectToJson(const opencad::core::DocumentObject& obj)
{
    Json::Value o(Json::objectValue);
    o["id"] = opencad::core::toString(obj.id());
    o["type"] = obj.typeName();
    o["label"] = obj.label();

    Json::Value deps(Json::arrayValue);
    for (const auto& d : obj.dependencies())
        deps.append(opencad::core::toString(d));
    o["deps"] = std::move(deps);

    Json::Value props(Json::objectValue);
    {
        std::vector<std::string> keys;
        keys.reserve(obj.properties().size());
        for (const auto& kv : obj.properties())
            keys.push_back(kv.first);
        std::sort(keys.begin(), keys.end());
        for (const auto& k : keys)
            props[k] = propertyToJson(obj.properties().at(k));
    }
    o["props"] = std::move(props);

    return o;
}

static std::shared_ptr<opencad::core::DocumentObject> makeObjectByType(const std::string& typeName)
{
    if (typeName == "PartDesign::Box")
        return std::make_shared<opencad::core::features::BoxFeature>();

    return std::make_shared<opencad::core::DocumentObject>(typeName);
}

std::string JsonCppDocumentCodec::schemaId() const
{
    return "opencad.document.v3";
}

static std::string writeJson(const Json::Value& root, bool pretty)
{
    Json::StreamWriterBuilder b;
    b["commentStyle"] = "None";
    b["enableYAMLCompatibility"] = false;
    b["dropNullPlaceholders"] = false;
    b["emitUTF8"] = true;
    if (pretty) {
        b["indentation"] = "  ";
    } else {
        b["indentation"] = "";
    }
    return Json::writeString(b, root);
}

static Json::Value buildRootJson(const opencad::core::Document& doc)
{
    Json::Value root(Json::objectValue);

    Json::Value meta(Json::objectValue);
    meta["schema"] = "opencad.document.v3";
    meta["appVersion"] = std::string(OPENCAD_VERSION);
    meta["savedAtUtc"] = opencad::base::time::nowIsoUtcWithMs();
    root["meta"] = std::move(meta);

    root["name"] = doc.name();

    Json::Value objs(Json::arrayValue);
    for (const auto& id : doc.creationOrder()) {
        auto ptr = doc.object(id);
        if (!ptr)
            continue;
        objs.append(objectToJson(*ptr));
    }
    root["objects"] = std::move(objs);

    return root;
}

opencad::base::Result<std::string> JsonCppDocumentCodec::encodeToPrettyString(const opencad::core::Document& doc) const
{
    const Json::Value root = buildRootJson(doc);
    return writeJson(root, true);
}

opencad::base::Result<std::string> JsonCppDocumentCodec::encodeToCompactString(const opencad::core::Document& doc) const
{
    const Json::Value root = buildRootJson(doc);
    return writeJson(root, false);
}

opencad::base::Result<opencad::core::Document> JsonCppDocumentCodec::decodeFromString(std::string_view bytes) const
{
    Json::CharReaderBuilder b;
    b["collectComments"] = false;
    std::unique_ptr<Json::CharReader> r(b.newCharReader());

    Json::Value root;
    std::string errs;
    const char* begin = bytes.data();
    const char* end = bytes.data() + bytes.size();
    if (!r->parse(begin, end, &root, &errs)) {
        return opencad::base::Status(opencad::base::StatusCode::ParseError, "JsonCpp parse error: " + errs);
    }

    if (!root.isObject())
        return opencad::base::Status(opencad::base::StatusCode::CorruptData, "Root JSON is not an object");

    opencad::core::Document doc;
    doc.setName(getStringOr(root, "name", "Untitled"));

    const auto& objsArr = root["objects"];
    if (!objsArr.isArray())
        return doc; // tolerate missing objects

    for (const auto& v : objsArr) {
        if (!v.isObject())
            continue;

        const std::string typeName = getStringOr(v, "type", "");
        if (typeName.empty())
            continue;

        auto ptr = makeObjectByType(typeName);

        const std::string idStr = getStringOr(v, "id", "");
        if (!idStr.empty()) {
            try {
                ptr->setIdForLoad(opencad::core::fromString(idStr));
            } catch (const std::exception& e) {
                return opencad::base::Status(opencad::base::StatusCode::CorruptData, std::string("Invalid object id: ") + e.what());
            }
        }

        ptr->setLabel(getStringOr(v, "label", ""));

        // deps
        std::vector<opencad::core::ObjectId> deps;
        const auto& da = v["deps"];
        if (da.isArray()) {
            deps.reserve(da.size());
            for (const auto& dv : da) {
                if (!dv.isString())
                    continue;
                try {
                    deps.push_back(opencad::core::fromString(dv.asString()));
                } catch (...) {
                    return opencad::base::Status(opencad::base::StatusCode::CorruptData, "Invalid dependency id");
                }
            }
        }
        ptr->setDependencies(std::move(deps));

        // props
        const auto& po = v["props"];
        if (po.isObject()) {
            const auto members = po.getMemberNames();
            for (const auto& k : members) {
                const auto& pv = po[k];
                if (!pv.isObject())
                    continue;
                ptr->setProperty(jsonToProperty(k, pv));
            }
        }

        doc.addObject(ptr);
    }

    return doc;
}

} // namespace opencad::storage
