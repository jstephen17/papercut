
#pragma once

#include <papercut/converter/ImageData.hpp>
#include <papercut/converter/ConversionSettings.hpp>

#include <string>
#include <vector>

class ASCIIConverter {
public:
    bool convert(
        const ImageData& image,
        const ConversionSettings& settings
    );

    bool saveToFile(const std::string& filepath) const;

    const std::vector<std::string>& getLines() const;

    int getColumns() const;
    int getRows() const;

    void clear();

private:
    std::vector<std::string> lines;

    int columns = 0;
    int rows = 0;
};
