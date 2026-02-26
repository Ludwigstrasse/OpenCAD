#include <opencad/base/platform/IFileSystem.h>

#include <fstream>
#include <sstream>

namespace opencad::base::platform {

namespace fs = std::filesystem;

class StdFileSystem final : public IFileSystem {
public:
    bool exists(const fs::path& p) const override
    {
        std::error_code ec;
        return fs::exists(p, ec);
    }

    Status createDirectories(const fs::path& p) override
    {
        std::error_code ec;
        fs::create_directories(p, ec);
        if (ec)
            return {StatusCode::IoError, "Failed to create directory: " + p.string()};
        return Status::Ok();
    }

    Result<std::string> readAllText(const fs::path& p) const override
    {
        std::ifstream in(p, std::ios::binary);
        if (!in)
            return Status(StatusCode::IoError, "Failed to open for read: " + p.string());
        std::ostringstream ss;
        ss << in.rdbuf();
        return ss.str();
    }

    Status writeAllTextAtomic(const fs::path& p, std::string_view bytes) override
    {
        std::error_code ec;
        fs::create_directories(p.parent_path(), ec);
        if (ec)
            return {StatusCode::IoError, "Failed to create directory: " + p.parent_path().string()};

        fs::path tmp = p;
        tmp += ".tmp";

        {
            std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
            if (!out)
                return {StatusCode::IoError, "Failed to open for write: " + tmp.string()};
            out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
            if (!out)
                return {StatusCode::IoError, "Failed to write: " + tmp.string()};
            out.flush();
            if (!out)
                return {StatusCode::IoError, "Failed to flush: " + tmp.string()};
        }

        fs::remove(p, ec);
        ec.clear();
        fs::rename(tmp, p, ec);
        if (ec) {
            fs::remove(tmp);
            return {StatusCode::IoError, "Failed to move temp file into place: " + p.string()};
        }
        return Status::Ok();
    }

    Result<std::vector<std::byte>> readAllBytes(const fs::path& p) const override
    {
        std::ifstream in(p, std::ios::binary);
        if (!in)
            return Status(StatusCode::IoError, "Failed to open for read: " + p.string());
        in.seekg(0, std::ios::end);
        const auto n = in.tellg();
        if (n < 0)
            return Status(StatusCode::IoError, "Failed to seek: " + p.string());
        in.seekg(0, std::ios::beg);

        std::vector<std::byte> buf;
        buf.resize(static_cast<std::size_t>(n));
        in.read(reinterpret_cast<char*>(buf.data()), static_cast<std::streamsize>(buf.size()));
        if (!in)
            return Status(StatusCode::IoError, "Failed to read: " + p.string());
        return buf;
    }

    Status writeAllBytesAtomic(const fs::path& p, std::span<const std::byte> bytes) override
    {
        std::error_code ec;
        fs::create_directories(p.parent_path(), ec);
        if (ec)
            return {StatusCode::IoError, "Failed to create directory: " + p.parent_path().string()};

        fs::path tmp = p;
        tmp += ".tmp";
        {
            std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
            if (!out)
                return {StatusCode::IoError, "Failed to open for write: " + tmp.string()};
            out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
            if (!out)
                return {StatusCode::IoError, "Failed to write: " + tmp.string()};
            out.flush();
            if (!out)
                return {StatusCode::IoError, "Failed to flush: " + tmp.string()};
        }

        fs::remove(p, ec);
        ec.clear();
        fs::rename(tmp, p, ec);
        if (ec) {
            fs::remove(tmp);
            return {StatusCode::IoError, "Failed to move temp file into place: " + p.string()};
        }
        return Status::Ok();
    }

    Result<std::vector<fs::path>> listDirectory(const fs::path& dir) const override
    {
        std::error_code ec;
        if (!fs::exists(dir, ec))
            return Status(StatusCode::IoError, "Directory does not exist: " + dir.string());

        std::vector<fs::path> out;
        for (const auto& e : fs::directory_iterator(dir, ec)) {
            if (ec)
                break;
            out.push_back(e.path());
        }
        if (ec)
            return Status(StatusCode::IoError, "Failed to list directory: " + dir.string());
        return out;
    }
};

std::shared_ptr<IFileSystem> makeStdFileSystem()
{
    return std::make_shared<StdFileSystem>();
}

} // namespace opencad::base::platform
