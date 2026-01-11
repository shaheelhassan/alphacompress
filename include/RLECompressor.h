#ifndef RLE_COMPRESSOR_H
#define RLE_COMPRESSOR_H

#include "Compressor.h"

class RLECompressor : public Compressor {
public:
    std::string getName() const override { return "RLE (Run-Length Encoding)"; }

    bool compress(const std::string& inputFile, const std::string& outputFile, 
                 std::function<void(long long, long long)> progressCallback) override {
        std::ifstream in(inputFile, std::ios::binary);
        std::ofstream out(outputFile, std::ios::binary);

        if (!in || !out) return false;

        in.seekg(0, std::ios::end);
        long long totalSize = in.tellg();
        in.seekg(0, std::ios::beg);

        if (totalSize == 0) return true;

        char currentChar;
        char nextChar;
        in.get(currentChar);
        
        unsigned char count = 1;
        long long processed = 1;

        while (in.get(nextChar)) {
            if (nextChar == currentChar && count < 255) {
                count++;
            } else {
                out.put((char)count);
                out.put(currentChar);
                currentChar = nextChar;
                count = 1;
            }
            processed++;
            if (processed % 1024 == 0) // Update every 1KB
                progressCallback(processed, totalSize);
        }
        
        // Write last chunk
        out.put((char)count);
        out.put(currentChar);
        progressCallback(totalSize, totalSize);

        return true;
    }

    bool decompress(const std::string& inputFile, const std::string& outputFile, 
                   std::function<void(long long, long long)> progressCallback) override {
        std::ifstream in(inputFile, std::ios::binary);
        std::ofstream out(outputFile, std::ios::binary);

        if (!in || !out) return false;

        in.seekg(0, std::ios::end);
        long long totalSize = in.tellg();
        in.seekg(0, std::ios::beg);

        long long processed = 0;
        char countChar, valChar;

        while (in.get(countChar)) {
            if (!in.get(valChar)) break;
            
            unsigned char count = (unsigned char)countChar;
            for (int i = 0; i < count; ++i) {
                out.put(valChar);
            }
            
            processed += 2;
             if (processed % 1024 == 0)
                progressCallback(processed, totalSize);
        }
        progressCallback(totalSize, totalSize);
        return true;
    }
};

#endif
