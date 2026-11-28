#pragma once
// Student B module: forest, scoring, obstacles, targets and level.
#include "StudentA.h"

inline void DrawForest() {
    ClearBackground(Color{12,20,43,255});
    for (int i=0; i<65; i++) {
        int x = (i*137+31)%1000;
        int y = 85+(i*73)%230;
        DrawCircle(x,y,1+i%2,RAYWHITE);
    }
    DrawCircle(855,150,49,Color{55,64,88,255});
    DrawCircle(855,150,43,Color{255,241,190,255});
    for (int i=0; i<12; i++) {
        int x=i*95;
        int top=235+(i*37)%100;
        DrawRectangle(x-8,top+80,16,540-top-80,Color{42,39,48,255});
        for (int j=0;j<3;j++) {
            int y=top+j*55;
            DrawTriangle(Vector2{(float)x,(float)y},Vector2{(float)(x-65),(float)(y+125)},Vector2{(float)(x+65),(float)(y+125)},Color{19,49,55,255});
        }
    }
    DrawRectangle(0,GROUND,WIDTH,HEIGHT-GROUND,Color{40,33,37,255});
    DrawRectangle(0,GROUND,WIDTH,10,Color{42,91,65,255});
}

class Score {
private:
    int points;
public:
    Score(int p = 0) { points = p; }
    Score operator+(int p) const { return Score(points + p); }
    int GetPoints() const { return points; }
};

class Block : public GameObject {
private:
    Rectangle box;
public:
    Block(Rectangle b) { box = b; }
    void Draw() {
        if (IsActive()) {
            DrawRectangleRec(box, BROWN);
            DrawRectangleLinesEx(box, 2, DARKBROWN);
        }
    }
    bool Collides(Vector2 p, float r) {
        return IsActive() && CheckCollisionCircleRec(p, r, box);
    }
    int Hit() {
        if (!IsActive()) return 0;
        SetActive(false); return 10;
    }
};

class Target : public GameObject {
private:
    Vector2 center;
    float radius;
    Vector2 freePosition;
    float flightTime;
    float direction;
public:
    Target(Vector2 p, float r) {
        center = p; radius = r; Reset();
    }
    void Reset() {
        GameObject::Reset();
        freePosition = center;
        flightTime = 0;
        direction = (center.x > 750) ? -1.0f : 1.0f;
    }
    void Animate(float dt) {
        if (IsActive()) return;
        flightTime += dt;
        // Fly upward, then travel freely across the night sky.
        float skyHeight = 125 + (center.x - 500) * 0.08f;
        if (freePosition.y > skyHeight) {
            freePosition.y -= 95 * dt;
            if (freePosition.y < skyHeight) freePosition.y = skyHeight;
        }
        freePosition.x += direction * 85 * dt;
        if (freePosition.x > WIDTH - 35) {
            freePosition.x = WIDTH - 35; direction = -1;
        }
        if (freePosition.x < 35) {
            freePosition.x = 35; direction = 1;
        }
    }
    bool IsTarget() { return true; }
    bool Collides(Vector2 p, float r) {
        return IsActive() && CheckCollisionCircleRec(p, r, Rectangle{center.x-20, center.y-20, 40, 40});
    }
    int Hit() {
        if (!IsActive()) return 0;
        SetActive(false); return 100;
    }
    void Draw() {
        if (!IsActive()) {
            Vector2 p = freePosition;
            p.y += 5 * std::sin(flightTime * 4);
            float flap = 12 * std::sin(flightTime * 14);
            DrawTriangle(Vector2{p.x-5,p.y}, Vector2{p.x-25,p.y+flap}, Vector2{p.x-9,p.y+10}, BROWN);
            DrawTriangle(Vector2{p.x+9,p.y+10}, Vector2{p.x+25,p.y+flap}, Vector2{p.x+5,p.y}, BROWN);
            DrawOwl(p, 13, BEIGE);
            return;
        }
        DrawOwl(center, 13, BEIGE);
        Rectangle cage = {center.x-20, center.y-20, 40, 40};
        DrawRectangleLinesEx(cage, 3, LIGHTGRAY);
        for (int i = -10; i <= 10; i += 10)
            DrawLine((int)center.x+i, (int)center.y-20,
                     (int)center.x+i, (int)center.y+20, LIGHTGRAY);
    }
};

class Level {
private:
    GameObject* objects[8];
    bool crowAppeared, crowActive;
    float crowTime;
    Vector2 crowPosition;
    // Level is the only owner. Prevent accidental copying.
    Level(const Level&);
    Level& operator=(const Level&);
public:
    Level() {
        objects[0] = new Block(Rectangle{650,490,50,50});
        objects[1] = new Block(Rectangle{710,490,50,50});
        objects[2] = new Block(Rectangle{770,490,50,50});
        objects[3] = new Block(Rectangle{830,490,50,50});
        objects[4] = new Block(Rectangle{890,490,50,50});
        objects[5] = new Target(Vector2{500,380}, 23);
        objects[6] = new Target(Vector2{710,310}, 23);
        objects[7] = new Target(Vector2{900,400}, 23);
        Reset();
    }
    ~Level() {
        for (int i=0; i<8; i++) delete objects[i];
    }
    void Reset() {
        for (int i=0; i<8; i++) objects[i]->Reset();
        crowAppeared = false; crowActive = false; crowTime = 0;
        crowPosition = Vector2{570,230};
    }
    void Draw() {
        for (int i=0; i<8; i++) objects[i]->Draw();
        if (crowActive) {
            Vector2 p = crowPosition;
            float flap = 14 * std::sin(crowTime * 12);
            Color feathers = {38,38,52,255};
            DrawTriangle(Vector2{p.x-8,p.y-4},Vector2{p.x-36,p.y+flap},Vector2{p.x-10,p.y+12},BLACK);
            DrawTriangle(Vector2{p.x+10,p.y+12},Vector2{p.x+36,p.y+flap},Vector2{p.x+8,p.y-4},BLACK);
            DrawCircleV(p,19,feathers);
            DrawCircleV(Vector2{p.x-10,p.y-10},12,BLACK);
            DrawCircleV(Vector2{p.x-14,p.y-12},4,YELLOW);
            DrawCircleV(Vector2{p.x-15,p.y-12},2,BLACK);
            DrawTriangle(Vector2{p.x-20,p.y-14},Vector2{p.x-37,p.y-8},Vector2{p.x-20,p.y-5},GRAY);
            DrawText("RESCUE ALL!",(int)p.x-55,(int)p.y-48,16,GOLD);
        }
    }
    void ShowCrow() {
        if (!crowAppeared && TargetsLeft()>0) {
            crowAppeared = true; crowActive = true; crowTime = 0;
        }
    }
    void HideCrow() { crowActive = false; }
    void MoveCrow(float dt) {
        if (crowActive) {
            crowTime += dt;
            crowPosition.x = 570 + 65 * std::sin(crowTime * 0.8f);
            crowPosition.y = 230 + 18 * std::sin(crowTime * 1.6f);
            if (crowTime >= 12) crowActive = false;
        }
    }
    int RescueAll() {
        int points = 0;
        for (int i=0; i<8; i++)
            if (objects[i]->IsTarget() && objects[i]->IsActive())
                points += objects[i]->Hit();
        return points;
    }
    bool HitCrow(Vector2 p, float r) {
        if (crowActive && CheckCollisionCircles(p,r,crowPosition,19)) {
            crowActive = false;
            return true;
        }
        return false;
    }
    void Animate(float dt) {
        for (int i=0; i<8; i++) objects[i]->Animate(dt);
    }
    int TargetsLeft() {
        int count = 0;
        for (int i=0; i<8; i++)
            if (objects[i]->IsTarget() && objects[i]->IsActive()) count++;
        return count;
    }
    int CheckHit(Vector2 p, float r) {
        // Stable rule: first active collision in array order.
        for (int i=0; i<8; i++)
            if (objects[i]->IsActive() && objects[i]->Collides(p,r))
                return objects[i]->Hit();
        return 0;
    }
};

