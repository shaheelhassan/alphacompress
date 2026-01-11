#ifndef XOR_COMPRESSOR_H
#define XOR_COMPRESSOR_H

#include "Compressor.h"

class XORCompressor : public Compressor {
public:
    std::string getName() const override { return "XOR Cipher (Utility)"; }

    bool compress(const std::string& inputFile, const std::string& outputFile, 
                 std::function<void(long long, long long)> progressCallback) override {
        return process(inputFile, outputFile, progressCallback);
    }

    bool decompress(const std::string& inputFile, const std::string& outputFile, 
                   std::function<void(long long, long long)> progressCallback) override {
        return process(inputFile, outputFile, progressCallback);
    }

private:
    bool process(const std::string& inputFile, const std::string& outputFile, 
                 std::function<void(long long, long long)> progressCallback) {
        std::ifstream in(inputFile, std::ios::binary);
        std::ofstream out(outputFile, std::ios::binary);

        if (!in || !out) return false;

        in.seekg(0, std::ios::end);
        long long totalSize = in.tellg();
        in.seekg(0, std::ios::beg);

        char buffer[4096];
        long long processed = 0;
        
        while (in.read(buffer, sizeof(buffer)) || in.gcount() > 0) {
            std::streamsize count = in.gcount();
            for (int i = 0; i < count; ++i) {
                buffer[i] ^= 0x5A; // Simple Key
            }
            out.write(buffer, count);
            processed += count;
            progressCallback(processed, totalSize);
            if (in.eof()) break;
        }
        return true;
    }
};

#endif
