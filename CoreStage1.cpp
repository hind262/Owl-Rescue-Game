#include "raylib.h"
#include <cmath>

// Set to false to run the original Stage 1 game.
const bool EXTENSION = false;
const int WIDTH = 1000, HEIGHT = 600, GROUND = 540;

struct GameConfig {
    float gravity, launchStrength, maxPull, birdRadius;
    int attempts;
    float shotTimeout;
};

class Score {
private:
    int points;
public:
    Score(int p = 0) { points = p; }
    Score operator+(int p) const { return Score(points + p); }
    int GetPoints() const { return points; }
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
        DrawCircleV(position, radius, RED);
        DrawCircle((int)position.x + 5, (int)position.y - 4, 6, RAYWHITE);
        DrawCircle((int)position.x + 7, (int)position.y - 4, 2, BLACK);
        DrawTriangle(Vector2{position.x+12,position.y+6}, Vector2{position.x+25,position.y+2}, Vector2{position.x+12,position.y-3}, ORANGE);
    }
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
public:
    Target(Vector2 p, float r) { center = p; radius = r; }
    bool IsTarget() { return true; }
    bool Collides(Vector2 p, float r) {
        return IsActive() && CheckCollisionCircles(p, r, center, radius);
    }
    int Hit() {
        if (!IsActive()) return 0;
        SetActive(false); return 100;
    }
    void Draw() {
        if (!IsActive()) return;
        DrawCircleV(center, radius, GREEN);
        DrawCircleLines((int)center.x, (int)center.y, radius, DARKGREEN);
        DrawCircle((int)center.x-7, (int)center.y-4, 3, BLACK);
        DrawCircle((int)center.x+7, (int)center.y-4, 3, BLACK);
    }
};

class Level {
private:
    GameObject* objects[8];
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
    }
    ~Level() {
        for (int i=0; i<8; i++) delete objects[i];
    }
    void Reset() { for (int i=0; i<8; i++) objects[i]->Reset(); }
    void Draw() { for (int i=0; i<8; i++) objects[i]->Draw(); }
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
            DrawLineEx(Vector2{155,390},bird.GetPosition(),4,DARKGRAY);
            DrawLineEx(Vector2{205,390},bird.GetPosition(),4,DARKGRAY);
        }
    }
};

enum GameState { TITLE, AIMING, FLYING, PAUSED, WIN, LOSE };

class Game {
private:
    GameConfig config;
    Bird bird;
    Slingshot slingshot;
    Level level;
    Score score;
    int attempts;
    float shotTime;
    GameState state, previousState;
    void EndShot() {
        if (level.TargetsLeft()==0) state=WIN;
        else if (attempts==0) state=LOSE;
        else { bird.Reset(); slingshot.Reset(); state=AIMING; }
    }
public:
    Game() : config{450,8,110,16,3,5}, bird(Vector2{180,390},config.birdRadius), slingshot(Vector2{180,390}) {
        Reset();
    }
    void Reset() {
        level.Reset(); bird.Reset(); slingshot.Reset(); score=Score();
        attempts=config.attempts; shotTime=0; state=TITLE; previousState=AIMING;
    }
    void Update() {
        if (IsKeyPressed(KEY_R)) { Reset(); return; }
        if (state==TITLE) {
            if (IsKeyPressed(KEY_ENTER)) state=AIMING;
            return;
        }
        if (IsKeyPressed(KEY_P)) {
            if (state==PAUSED) state=previousState;
            else if (state==AIMING || state==FLYING) { previousState=state; state=PAUSED; }
            return;
        }
        if (state==AIMING) {
            if (slingshot.HandleInput(bird,config)) {
                attempts--; shotTime=0; state=FLYING;
            }
            return;
        }
        if (state!=FLYING) return;
        if (EXTENSION && IsKeyPressed(KEY_SPACE)) bird.Boost();
        // Small time steps reduce the chance of skipping collisions.
        float remaining=GetFrameTime();
        if (remaining>0.1f) remaining=0.1f;
        while (remaining>0 && state==FLYING) {
            float dt=remaining;
            if (dt>0.004f) dt=0.004f;
            remaining-=dt; shotTime+=dt;
            bird.Update(dt,config.gravity);
            Vector2 p=bird.GetPosition(); float r=bird.GetRadius();
            int hit=level.CheckHit(p,r);
            if (hit>0) { score=score+hit; EndShot(); }
            else if (p.y+r>=GROUND || p.x-r>WIDTH || p.x+r<0 || p.y+r<0 || shotTime>=config.shotTimeout) EndShot();
        }
    }
    void Draw() {
        ClearBackground(SKYBLUE);
        DrawCircle(920,110,45,GOLD);
        DrawRectangle(0,GROUND,WIDTH,HEIGHT-GROUND,BROWN);
        DrawRectangle(0,GROUND,WIDTH,10,DARKGREEN);
        level.Draw();
        slingshot.Draw(bird,state==AIMING || (state==PAUSED && previousState==AIMING));
        if (state!=WIN && state!=LOSE) bird.Draw();
        DrawRectangle(0,0,WIDTH,82,RAYWHITE);
        DrawText("CRAZY BIRD CHALLENGE",20,8,24,DARKBLUE);
        DrawText(TextFormat("Score: %i    Attempts: %i    Targets: %i",score.GetPoints(),attempts,level.TargetsLeft()),20,40,22,BLACK);
        DrawText("Mouse: Aim / Release   P: Pause   R: Restart   Esc: Quit",20,565,19,RAYWHITE);
        if (EXTENSION) DrawText(bird.CanBoost()?"SPACE: Speed boost ready":"Speed boost used",700,18,19,DARKBLUE);
        if (state==TITLE || state==PAUSED || state==WIN || state==LOSE) {
            DrawRectangle(240,190,520,150,RAYWHITE);
            const char* message="Press ENTER to start";
            if (state==PAUSED) message="Paused - Press P";
            if (state==WIN) message="YOU WIN! Press R";
            if (state==LOSE) message="GAME OVER - Press R";
            DrawText(message,500-MeasureText(message,28)/2,235,28,DARKBLUE);
            DrawText("Destroy all three green targets",320,285,20,DARKGRAY);
        }
    }
};

int main() {
    InitWindow(WIDTH,HEIGHT,"Crazy Bird Challenge");
    SetTargetFPS(60);
    {
        Game game;
        while (!WindowShouldClose()) {
            game.Update();
            BeginDrawing();
            game.Draw();
            EndDrawing();
        }
    }
    CloseWindow();
    return 0;
}
