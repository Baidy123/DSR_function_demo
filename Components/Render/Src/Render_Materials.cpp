#include "Render_Materials.hpp"

#include "Shared_Log.hpp"
#include "Shared_Types.hpp"

#include <cstdlib>
#include <cstring>
#include <string>

namespace fc {

namespace {

float ParseFloat(const char* text, float fallback)
{
    if (text == nullptr || *text == '\0') {
        return fallback;
    }
    char* end = nullptr;
    const float value = std::strtof(text, &end);
    return end == text ? fallback : value;
}

int ParseInt(const char* text, int fallback)
{
    if (text == nullptr || *text == '\0') {
        return fallback;
    }
    char* end = nullptr;
    const long value = std::strtol(text, &end, 10);
    return end == text ? fallback : static_cast<int>(value);
}

/** @brief 去掉首尾空白（就地修改），返回新的起始指针。 */
char* Trim(char* text)
{
    while (*text == ' ' || *text == '\t' || *text == '\r') {
        ++text;
    }
    size_t length = std::strlen(text);
    while (length > 0) {
        const char last = text[length - 1];
        if (last != ' ' && last != '\t' && last != '\r') {
            break;
        }
        text[--length] = '\0';
    }
    return text;
}

} // namespace

const SurfaceMaterialDef& MaterialTable::At(int index) const
{
    if (index < 0 || index >= MAX_SURFACE_MATERIALS || !entries[index].defined) {
        return entries[0];
    }
    return entries[index];
}

MaterialTable DefaultMaterialTable()
{
    MaterialTable table;
    // 与 Resources/Materials/*.fmat 的默认值一致：材质文件缺失时画面仍可读。
    struct Preset {
        const char* name;
        float power;
        float specular;
        float metalness;
        float diffuse;
        float env;
    };
    const Preset presets[] = {
        {"plaster", 8.0f, 0.02f, 0.0f, 1.00f, 0.02f},
        {"wood", 18.0f, 0.08f, 0.0f, 1.00f, 0.05f},
        {"metal", 30.0f, 0.24f, 0.55f, 0.86f, 0.20f},
        {"polished", 88.0f, 0.78f, 0.88f, 0.82f, 0.58f},
        {"glass", 120.0f, 0.85f, 0.0f, 0.16f, 0.42f},
        {"plastic", 44.0f, 0.30f, 0.0f, 1.00f, 0.18f},
        {"cardboard", 6.0f, 0.01f, 0.0f, 1.00f, 0.03f},
        {"fabric", 5.0f, 0.015f, 0.0f, 1.00f, 0.04f},
        {"ceramic", 64.0f, 0.48f, 0.0f, 1.00f, 0.20f},
        {"rubber", 6.0f, 0.02f, 0.0f, 1.00f, 0.03f},
        {"liquid", 260.0f, 1.50f, 0.0f, 0.72f, 0.62f},
        {"emissive", 10.0f, 0.05f, 0.0f, 1.00f, 0.05f},
        {"tinted", 180.0f, 0.95f, 0.0f, 0.30f, 0.10f},
    };
    int index = 0;
    for (const Preset& preset : presets) {
        SurfaceMaterialDef& def = table.entries[index];
        def.name = preset.name;
        def.power = preset.power;
        def.specular = preset.specular;
        def.metalness = preset.metalness;
        def.diffuse = preset.diffuse;
        def.env = preset.env;
        def.defined = true;
        ++index;
    }
    table.count = index;
    return table;
}

MaterialTable ParseMaterialText(const std::string& text, int* outParsed)
{
    MaterialTable table = DefaultMaterialTable();
    int parsed = 0;
    std::string pendingName;
    int current = -1;

    std::string buffer = text;
    char* cursor = buffer.empty() ? nullptr : &buffer[0];
    while (cursor != nullptr && *cursor != '\0') {
        char* lineEnd = std::strchr(cursor, '\n');
        if (lineEnd != nullptr) {
            *lineEnd = '\0';
        }
        char* line = Trim(cursor);
        cursor = lineEnd != nullptr ? lineEnd + 1 : nullptr;

        if (*line == '\0' || *line == '#') {
            continue;
        }
        char* split = std::strchr(line, ' ');
        char* value = nullptr;
        if (split != nullptr) {
            *split = '\0';
            value = Trim(split + 1);
        }

        if (std::strcmp(line, "material") == 0) {
            pendingName = value != nullptr ? value : "";
            current = -1;
            continue;
        }
        if (std::strcmp(line, "index") == 0) {
            const int index = ParseInt(value, -1);
            if (index < 0 || index >= MAX_SURFACE_MATERIALS) {
                LogWarn("Material '%s' has an out-of-range index",
                        pendingName.c_str());
                current = -1;
                continue;
            }
            SurfaceMaterialDef def;
            def.name = pendingName;
            def.power = 8.0f;
            def.specular = 0.02f;
            def.metalness = 0.0f;
            def.diffuse = 1.0f;
            def.env = 0.02f;
            def.defined = true;
            table.entries[index] = def;
            current = index;
            ++parsed;
            continue;
        }
        if (current < 0 || value == nullptr) {
            continue;
        }
        SurfaceMaterialDef& def = table.entries[current];
        if (std::strcmp(line, "power") == 0) {
            def.power = ParseFloat(value, def.power);
        } else if (std::strcmp(line, "specular") == 0) {
            def.specular = ParseFloat(value, def.specular);
        } else if (std::strcmp(line, "metalness") == 0) {
            def.metalness = ParseFloat(value, def.metalness);
        } else if (std::strcmp(line, "diffuse") == 0) {
            def.diffuse = ParseFloat(value, def.diffuse);
        } else if (std::strcmp(line, "env") == 0) {
            def.env = ParseFloat(value, def.env);
        } else {
            LogWarn("Unknown material key '%s' in '%s'", line,
                    def.name.c_str());
        }
    }

    if (outParsed != nullptr) {
        *outParsed = parsed;
    }
    return table;
}

bool ResolveMaterialIndex(const std::string& name, int& outIndex)
{
    using M = SurfaceMaterial;
    // 主名与别名：别名让 `.fcm` 能写更自然的词（chrome / paper / cloth / tint）。
    struct Entry {
        const char* key;
        SurfaceMaterial material;
    };
    const Entry table[] = {
        {"plaster", M::PLASTER},   {"concrete", M::PLASTER},
        {"wood", M::WOOD},
        {"metal", M::METAL_MATTE}, {"steel", M::METAL_MATTE},
        {"chrome", M::METAL_POLISHED}, {"brass", M::METAL_POLISHED},
        {"polished", M::METAL_POLISHED},
        {"glass", M::GLASS},
        {"plastic", M::PLASTIC},
        {"cardboard", M::CARDBOARD}, {"paper", M::CARDBOARD},
        {"fabric", M::FABRIC},     {"cloth", M::FABRIC},
        {"ceramic", M::CERAMIC},   {"enamel", M::CERAMIC},
        {"rubber", M::RUBBER},     {"asphalt", M::RUBBER},
        {"liquid", M::LIQUID},     {"water", M::LIQUID},
        {"emissive", M::EMISSIVE}, {"lamp", M::EMISSIVE},
        {"tinted", M::TINTED},     {"tint", M::TINTED},
    };
    for (const Entry& entry : table) {
        if (name == entry.key) {
            outIndex = static_cast<int>(entry.material);
            return true;
        }
    }
    return false;
}

} // namespace fc
