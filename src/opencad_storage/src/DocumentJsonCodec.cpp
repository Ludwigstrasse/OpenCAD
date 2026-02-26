#include <opencad/storage/DocumentJsonCodec.h>

#include <opencad/base/time/Time.h>
#include <opencad/core/Ids.h>
#include <opencad/core/features/BoxFeature.h>

#include <charconv>

namespace opencad::storage {

using opencad::base::json::JsonArray;
using opencad::base::json::JsonObject;
using opencad::base::json::JsonValue;

static JsonValue propertyToJson(const opencad::core::Property& p)
{
    JsonValue o = JsonValue::object();
    auto& m = o.asObject().values;

    const auto t = opencad::core::propertyType(p.value);
    switch (t) {
    case opencad::core::PropertyType::Null:
        m["t"] = "null";
        m["v"] = JsonValue(nullptr);
        break;
    case opencad::core::PropertyType::Bool:
        m["t"] = "bool";
        m["v"] = JsonValue(std::get<bool>(p.value));
        break;
    case opencad::core::PropertyType::Int:
        // Stored as string to avoid any consumer parsing as IEEE754 double.
        m["t"] = "int";
        m["v"] = std::to_string(std::get<std::int64_t>(p.value));
        break;
    case opencad::core::PropertyType::Double:
        m["t"] = "double";
        m["v"] = JsonValue(std::get<double>(p.value));
        break;
    case opencad::core::PropertyType::String:
        m["t"] = "string";
        m["v"] = JsonValue(std::get<std::string>(p.value));
        break;
    }

    m["flags"] = static_cast<std::int64_t>(static_cast<std::uint32_t>(p.flags));
    return o;
}

static std::int64_t getInt64Or(const JsonObject& o, std::string_view key, std::int64_t def)
{
    const auto* v = o.tryGet(key);
    if (!v)
        return def;
    if (v->isInt())
        return std::get<std::int64_t>(v->v);
    if (v->isDouble())
        return static_cast<std::int64_t>(std::get<double>(v->v));
    if (v->isString()) {
        std::int64_t out = def;
        const auto& s = v->asString();
        auto [p2, ec] = std::from_chars(s.data(), s.data() + s.size(), out);
        if (ec == std::errc() && p2 == s.data() + s.size())
            return out;
    }
    return def;
}

static std::string getStringOr(const JsonObject& o, std::string_view key, std::string def)
{
    const auto* v = o.tryGet(key);
    if (!v || !v->isString())
        return def;
    return v->asString();
}

static const JsonObject* getObject(const JsonObject& o, std::string_view key)
{
    const auto* v = o.tryGet(key);
    if (!v || !v->isObject())
        return nullptr;
    return &v->asObject();
}

static const JsonArray* getArray(const JsonObject& o, std::string_view key)
{
    const auto* v = o.tryGet(key);
    if (!v || !v->isArray())
        return nullptr;
    return &v->asArray();
}

static opencad::core::PropertyValue jsonToValue(const JsonObject& o)
{
    const std::string t = getStringOr(o, "t", "");
    const auto* v = o.tryGet("v");

    if (t == "bool")
        return (v && v->isBool()) ? opencad::core::PropertyValue{std::get<bool>(v->v)} : opencad::core::PropertyValue{};

    if (t == "double")
        return (v && v->isDouble()) ? opencad::core::PropertyValue{std::get<double>(v->v)}
                                    : (v && v->isInt()) ? opencad::core::PropertyValue{static_cast<double>(std::get<std::int64_t>(v->v))}
                                                       : opencad::core::PropertyValue{};

    if (t == "int") {
        if (!v)
            return opencad::core::PropertyValue{};
        if (v->isInt())
            return opencad::core::PropertyValue{std::get<std::int64_t>(v->v)};
        if (v->isString()) {
            const auto& s = v->asString();
            std::int64_t out = 0;
            auto [p2, ec] = std::from_chars(s.data(), s.data() + s.size(), out);
            return (ec == std::errc() && p2 == s.data() + s.size()) ? opencad::core::PropertyValue{out} : opencad::core::PropertyValue{};
        }
        return opencad::core::PropertyValue{};
    }

    if (t == "string")
        return (v && v->isString()) ? opencad::core::PropertyValue{v->asString()} : opencad::core::PropertyValue{};

    return opencad::core::PropertyValue{};
}

static opencad::core::Property jsonToProperty(const std::string& key, const JsonObject& o)
{
    opencad::core::Property p;
    p.key = key;
    p.value = jsonToValue(o);
    p.flags = static_cast<opencad::core::PropertyFlags>(static_cast<std::uint32_t>(getInt64Or(o, "flags", 0)));
    return p;
}

static JsonValue objectToJson(const opencad::core::DocumentObject& obj)
{
    JsonValue o = JsonValue::object();
    auto& m = o.asObject().values;

    m["id"] = opencad::core::toString(obj.id());
    m["type"] = obj.typeName();
    m["label"] = obj.label();

    JsonValue deps = JsonValue::array();
    auto& dv = deps.asArray().values;
    dv.reserve(obj.dependencies().size());
    for (const auto& d : obj.dependencies())
        dv.emplace_back(opencad::core::toString(d));
    m["deps"] = std::move(deps);

    JsonValue props = JsonValue::object();
    auto& pv = props.asObject().values;
    for (const auto& kv : obj.properties())
        pv[kv.first] = propertyToJson(kv.second);
    m["props"] = std::move(props);

    return o;
}

static std::shared_ptr<opencad::core::DocumentObject> makeObjectByType(const std::string& typeName)
{
    if (typeName == "PartDesign::Box")
        return std::make_shared<opencad::core::features::BoxFeature>();

    return std::make_shared<opencad::core::DocumentObject>(typeName);
}

opencad::base::json::JsonValue DocumentJsonCodec::encode(const opencad::core::Document& doc)
{
    JsonValue root = JsonValue::object();
    auto& rm = root.asObject().values;

    JsonValue meta = JsonValue::object();
    auto& mm = meta.asObject().values;
    mm["schema"] = "opencad.document.v2";
    mm["appVersion"] = std::string(OPENCAD_VERSION);
    mm["savedAtUtc"] = opencad::base::time::nowIsoUtcWithMs();
    rm["meta"] = std::move(meta);

    rm["name"] = doc.name();

    JsonValue objs = JsonValue::array();
    auto& arr = objs.asArray().values;
    arr.reserve(doc.creationOrder().size());
    for (const auto& id : doc.creationOrder()) {
        auto ptr = doc.object(id);
        if (!ptr)
            continue;
        arr.push_back(objectToJson(*ptr));
    }
    rm["objects"] = std::move(objs);

    return root;
}

opencad::base::Result<opencad::core::Document> DocumentJsonCodec::decode(const opencad::base::json::JsonValue& root)
{
    if (!root.isObject())
        return opencad::base::Status(opencad::base::StatusCode::CorruptData, "Root JSON is not an object");

    const auto& ro = root.asObject();

    opencad::core::Document doc;
    doc.setName(getStringOr(ro, "name", "Untitled"));

    const auto* objsArr = getArray(ro, "objects");
    if (!objsArr)
        return doc; // tolerate missing objects

    for (const auto& v : objsArr->values) {
        if (!v.isObject())
            continue;
        const auto& o = v.asObject();

        const std::string typeName = getStringOr(o, "type", "");
        if (typeName.empty())
            continue;

        auto ptr = makeObjectByType(typeName);

        // id
        const std::string idStr = getStringOr(o, "id", "");
        if (!idStr.empty()) {
            try {
                ptr->setIdForLoad(opencad::core::fromString(idStr));
            } catch (const std::exception& e) {
                return opencad::base::Status(opencad::base::StatusCode::CorruptData,
                                             std::string("Invalid object id: ") + e.what());
            }
        }

        ptr->setLabel(getStringOr(o, "label", ""));

        // deps
        std::vector<opencad::core::ObjectId> deps;
        if (const auto* da = getArray(o, "deps")) {
            deps.reserve(da->values.size());
            for (const auto& dv : da->values) {
                if (!dv.isString())
                    continue;
                try {
                    deps.push_back(opencad::core::fromString(dv.asString()));
                } catch (...) {
                    // Ignore invalid dep id to keep file load tolerant.
                }
            }
        }
        ptr->setDependencies(std::move(deps));

        // props
        if (const auto* po = getObject(o, "props")) {
            for (const auto& kv : po->values) {
                if (!kv.second.isObject())
                    continue;
                ptr->setProperty(jsonToProperty(kv.first, kv.second.asObject()));
            }
        }

        doc.addObject(std::move(ptr));
    }

    return doc;
}

} // namespace opencad::storage
