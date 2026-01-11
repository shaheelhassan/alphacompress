#ifndef COMPRESSOR_H
#define COMPRESSOR_H

#include <string>
#include <fstream>
#include <vector>
#include <functional>
#include <iostream>

// Abstract Base Class for Compression Algorithms
class Compressor {
public:
    virtual ~Compressor() {}
    virtual std::string getName() const = 0;
    
    // Returns true on success
    // progressCallback(bytes_processed, total_bytes)
    virtual bool compress(const std::string& inputFile, const std::string& outputFile, 
                         std::function<void(long long, long long)> progressCallback) = 0;

    virtual bool decompress(const std::string& inputFile, const std::string& outputFile, 
                           std::function<void(long long, long long)> progressCallback) = 0;
};

#endif
