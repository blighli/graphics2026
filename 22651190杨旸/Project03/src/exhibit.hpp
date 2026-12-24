#pragma once
#include "model.hpp"
#include <memory>

struct Image {
    int width = 0, height = 0;
    std::unique_ptr<unsigned char, void(*)(void*)> pixels;
    explicit Image(const fs::path& path);
};

struct Batch;
struct Exhibit {
    int id;
    std::string chinese, english, type;
    fs::path path;
    float yaw, pitch, scale;
    glm::vec3 low, high;
    glm::vec3 silkMin{1e20f},silkMax{-1e20f};
    glm::mat4 transform{1};
    std::vector<std::unique_ptr<Batch>> batches;
    Exhibit(int number, std::string cn, std::string en, std::string category,
            fs::path file, float horizontal, float vertical, float size);
    ~Exhibit();
    void drawDepth() const;
    void draw(unsigned program, bool verify) const;
};

class Gallery {
    std::vector<std::unique_ptr<Exhibit>> items;
    int index = 0;
    bool enabled = false, paused = false;
public:
    float angle = 0;
    bool complete = false;
    std::unique_ptr<Exhibit> fullScroll;
    void toggleScroll();
    Gallery();
    const Exhibit& permanent(size_t i) const { return *items.at(i); }
    const Exhibit& current() const { return index == 1 && complete ? *fullScroll : *items[index]; }
    std::string title() const;
    void step(int delta);
    bool running() const { return enabled && !paused; }
    void toggle() { enabled = !enabled; paused = false; }
    void pause() { if (enabled) paused = !paused; }
    void advance(double seconds);
};
