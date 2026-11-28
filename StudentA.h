#pragma once
// Student A module: shared interface, bird and slingshot.
#include "raylib.h"
#include <cmath>

// Set to false to run the original Stage 1 game.
const bool EXTENSION = true;
const int WIDTH = 1000, HEIGHT = 600, GROUND = 540;

// Draw an owl using simple Raylib shapes.
inline void DrawOwl(Vector2 p, float r, Color body) {
    DrawCircleV(p, r, body);
    DrawTriangle(Vector2{p.x-r, p.y-r*0.5f}, Vector2{p.x-r*0.75f,p.y-r*1.4f}, Vector2{p.x-r*0.15f,p.y-r*0.6f}, body);
    DrawTriangle(Vector2{p.x+r*0.15f,p.y-r*0.6f}, Vector2{p.x+r*0.75f,p.y-r*1.4f}, Vector2{p.x+r,p.y-r*0.5f}, body);
    DrawCircleV(Vector2{p.x,p.y+r*0.35f},r*0.55f,BEIGE);
    DrawCircleV(Vector2{p.x-r*0.4f,p.y-r*0.2f},r*0.43f,RAYWHITE);
    DrawCircleV(Vector2{p.x+r*0.4f,p.y-r*0.2f},r*0.43f,RAYWHITE);
    DrawCircleV(Vector2{p.x-r*0.4f,p.y-r*0.2f},r*0.19f,BLACK);
    DrawCircleV(Vector2{p.x+r*0.4f,p.y-r*0.2f},r*0.19f,BLACK);
    DrawTriangle(Vector2{p.x-r*0.2f,p.y+r*0.12f},Vector2{p.x,p.y+r*0.45f},Vector2{p.x+r*0.2f,p.y+r*0.12f},ORANGE);
}

struct GameConfig {
    float gravity, launchStrength, maxPull, birdRadius;
    int attempts;
    float shotTimeout;
};

class GameObject {
private:
    bool active;
public:
    GameObject() { active = true; }
    virtual ~GameObject() {}
    bool IsActive() const { return active; }
    void SetActive(bool value) { active = value; }
    virtual void Draw() = 0;
    virtual void Reset() { active = true; }
    virtual bool Collides(Vector2 p, float r) { return false; }
    virtual int Hit() { return 0; }
    virtual bool IsTarget() { return false; }
    virtual void Animate(float dt) {}
};

class Bird : public GameObject {
private:
    Vector2 position, velocity, anchor;
    float radius;
    bool boosted;
public:
    Bird(Vector2 a, float r) {
        anchor = a; radius = r; Reset();
    }
    void Reset() {
        GameObject::Reset(); position = anchor;
        velocity = Vector2{0, 0}; boosted = false;
    }
    void SetPosition(Vector2 p) { position = p; }
    Vector2 GetPosition() const { return position; }
    float GetRadius() const { return radius; }
    void Launch(Vector2 v) { velocity = v; boosted = false; }
    void Update(float dt, float gravity) {
        velocity.y += gravity * dt;
        position.x += velocity.x * dt;
        position.y += velocity.y * dt;
    }
    bool CanBoost() const { return !boosted; }
    void Boost() {
        if (!boosted) {
            velocity.x *= 1.5f; velocity.y *= 1.5f;
            boosted = true;
        }
    }
    void Draw() {
        if (!IsActive()) return;
        DrawOwl(position, radius, BROWN);
    }
};

class Slingshot {
private:
    Vector2 anchor;
    bool dragging;
public:
    Slingshot(Vector2 a) { anchor = a; dragging = false; }
    void Reset() { dragging = false; }
    bool HandleInput(Bird& bird, const GameConfig& config) {
        Vector2 mouse = GetMousePosition();
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
            CheckCollisionPointCircle(mouse,bird.GetPosition(),bird.GetRadius())) dragging = true;
        if (dragging) {
            float x = mouse.x-anchor.x, y = mouse.y-anchor.y;
            if (x > 0) x = 0;
            float length = std::sqrt(x*x+y*y);
            if (length > config.maxPull) {
                x *= config.maxPull/length; y *= config.maxPull/length;
            }
            bird.SetPosition(Vector2{anchor.x+x,anchor.y+y});
            if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) || !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                dragging = false;
                if (x*x+y*y > 0.01f) {
                    bird.Launch(Vector2{-x*config.launchStrength,-y*config.launchStrength});
                    return true;
                }
                bird.Reset();
            }
        }
        return false;
    }
    void Draw(Bird& bird, bool aiming) {
        DrawRectangle(173,430,14,110,DARKBROWN);
        DrawLineEx(Vector2{180,450},Vector2{155,390},13,BROWN);
        DrawLineEx(Vector2{180,450},Vector2{205,390},13,BROWN);
        if (aiming) {
            DrawLineEx(Vector2{155,390},bird.GetPosition(),4,BEIGE);
            DrawLineEx(Vector2{205,390},bird.GetPosition(),4,BEIGE);
        }
    }
};

