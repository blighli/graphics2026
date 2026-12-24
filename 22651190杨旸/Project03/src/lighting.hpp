#pragma once
#include <array>
#include <string>
struct Exhibit;
class Lighting {
    std::array<bool,4> enabled{true,true,true,true};
    int level = 10;
public:
    bool key(int key);
    std::u32string status() const;
    void upload(unsigned program, const Exhibit& exhibit, bool verify=false) const;
};
