#ifndef LZW_COMPRESSOR_H
#define LZW_COMPRESSOR_H

#include "Compressor.h"
#include <unordered_map>
#include <iostream>

class LZWCompressor : public Compressor {
public:
    std::string getName() const override { return "LZW (Lempel-Ziv-Welch)"; }

    bool compress(const std::string& inputFile, const std::string& outputFile, 
                 std::function<void(long long, long long)> progressCallback) override {
        std::ifstream in(inputFile, std::ios::binary);
        std::ofstream out(outputFile, std::ios::binary);

        if (!in || !out) return false;

        // Get File Size
        in.seekg(0, std::ios::end);
        long long totalSize = in.tellg();
        in.seekg(0, std::ios::beg);

        std::unordered_map<std::string, int> dictionary;
        for (int i = 0; i < 256; i++) {
            dictionary[std::string(1, (char)i)] = i;
        }

        std::string p = "";
        char c;
        int code = 256;
        long long processed = 0;

        while (in.get(c)) {
            std::string pc = p + c;
            if (dictionary.count(pc)) {
                p = pc;
            } else {
                writeCode(out, dictionary[p]);
                if (code <= 32767) { // Limit dictionary size for simple implementation
                    dictionary[pc] = code++;
                }
                p = std::string(1, c);
            }
            processed++;
            if (processed % 1024 == 0) progressCallback(processed, totalSize);
        }

        if (!p.empty()) {
            writeCode(out, dictionary[p]);
        }
        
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

        std::unordered_map<int, std::string> dictionary;
        for (int i = 0; i < 256; i++) {
            dictionary[i] = std::string(1, (char)i);
        }

        int oldCode;
        if (!readCode(in, oldCode)) return true; // Empty file
        
        out.write(dictionary[oldCode].c_str(), dictionary[oldCode].length());

        int count = 256;
        int newCode;
        long long processed = 2; // Initial code read

        std::string s;
        std::string c;

        while (readCode(in, newCode)) {
            if (dictionary.count(newCode)) {
                s = dictionary[newCode];
            } else if (newCode == count) {
                s = dictionary[oldCode];
                s += c;
            } else {
                // Error or corruption
                break;
            }

            out.write(s.c_str(), s.length());
            
            c = s[0]; // First char
            if (count <= 32767) {
                dictionary[count++] = dictionary[oldCode] + c;
            }

            oldCode = newCode;
            
            processed += 2;
             if (processed % 1024 == 0) progressCallback(processed, totalSize);
        }
        progressCallback(totalSize, totalSize);
        return true;
    }

private:
    // Simple 16-bit code writer
    void writeCode(std::ofstream& out, int code) {
        unsigned char bytes[2];
        bytes[0] = (code >> 8) & 0xFF;
        bytes[1] = code & 0xFF;
        out.write((char*)bytes, 2);
    }

    // Simple 16-bit code reader
    bool readCode(std::ifstream& in, int& code) {
        unsigned char bytes[2];
        if (in.read((char*)bytes, 2)) {
            code = (bytes[0] << 8) | bytes[1];
            return true;
        }
        return false;
    }
};

#endif
