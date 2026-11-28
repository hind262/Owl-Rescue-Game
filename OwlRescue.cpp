// Shared integration: game states, audio, update loop and main.
#include "StudentB.h"

enum GameState { TITLE, AIMING, FLYING, PAUSED, WIN, LOSE };

class Game {
private:
    GameConfig config;
    Bird bird;
    Slingshot slingshot;
    Level level;
    Score score;
    Sound launchSound, hitSound, rescueSound, winSound, loseSound, boostSound;
    Music forestMusic;
    int attempts;
    float shotTime;
    GameState state, previousState;
    void EndShot() {
        if (level.TargetsLeft()==0) { level.HideCrow(); state=WIN; PlaySound(winSound); }
        else if (attempts==0) { level.HideCrow(); state=LOSE; PlaySound(loseSound); }
        else { bird.Reset(); slingshot.Reset(); state=AIMING; }
    }
public:
    Game() : config{450,8,110,16,3,5}, bird(Vector2{180,390},config.birdRadius), slingshot(Vector2{180,390}) {
        launchSound=LoadSound("assets/launch.wav");
        hitSound=LoadSound("assets/hit.wav");
        rescueSound=LoadSound("assets/rescue.wav");
        winSound=LoadSound("assets/win.wav");
        loseSound=LoadSound("assets/lose.wav");
        boostSound=LoadSound("assets/boost.wav");
        forestMusic=LoadMusicStream("assets/forest.wav");
        SetMusicVolume(forestMusic,0.25f);
        PlayMusicStream(forestMusic);
        Reset();
    }
    ~Game() {
        UnloadSound(launchSound); UnloadSound(hitSound);
        UnloadSound(rescueSound); UnloadSound(winSound);
        UnloadSound(loseSound); UnloadSound(boostSound);
        UnloadMusicStream(forestMusic);
    }
    void Reset() {
        ResumeMusicStream(forestMusic);
        level.Reset(); bird.Reset(); slingshot.Reset(); score=Score();
        attempts=config.attempts; shotTime=0; state=TITLE; previousState=AIMING;
    }
    void Update() {
        UpdateMusicStream(forestMusic);
        if (IsKeyPressed(KEY_R)) { Reset(); return; }
        if (state==TITLE) {
            if (IsKeyPressed(KEY_ENTER)) state=AIMING;
            return;
        }
        if (IsKeyPressed(KEY_P)) {
            if (state==PAUSED) { state=previousState; ResumeMusicStream(forestMusic); }
            else if (state==AIMING || state==FLYING) { previousState=state; state=PAUSED; PauseMusicStream(forestMusic); }
            return;
        }
        if (state!=PAUSED) level.Animate(GetFrameTime());
        // The crow appears once, at the start of the second attempt.
        if (EXTENSION && (state==AIMING || state==FLYING)) {
            if (attempts==2 && state==AIMING) level.ShowCrow();
            level.MoveCrow(GetFrameTime());
        }
        if (state==AIMING) {
            if (slingshot.HandleInput(bird,config)) {
                attempts--; shotTime=0; state=FLYING; PlaySound(launchSound);
            }
            return;
        }
        if (state!=FLYING) return;
        if (EXTENSION && IsKeyPressed(KEY_SPACE) && bird.CanBoost()) { bird.Boost(); PlaySound(boostSound); }
        // Small time steps reduce the chance of skipping collisions.
        float remaining=GetFrameTime();
        if (remaining>0.1f) remaining=0.1f;
        while (remaining>0 && state==FLYING) {
            float dt=remaining;
            if (dt>0.004f) dt=0.004f;
            remaining-=dt; shotTime+=dt;
            bird.Update(dt,config.gravity);
            Vector2 p=bird.GetPosition(); float r=bird.GetRadius();
            if (EXTENSION && level.HitCrow(p,r)) {
                score = score + level.RescueAll();
                PlaySound(rescueSound);
                EndShot();
                continue;
            }
            int hit=level.CheckHit(p,r);
            if (hit>0) {
                score=score+hit;
                if (hit==100) PlaySound(rescueSound);
                else PlaySound(hitSound);
                EndShot();
            }
            else if (p.y+r>=GROUND || p.x-r>WIDTH || p.x+r<0 || p.y+r<0 || shotTime>=config.shotTimeout) EndShot();
        }
    }
    void Draw() {
        DrawForest();
        level.Draw();
        slingshot.Draw(bird,state==AIMING || (state==PAUSED && previousState==AIMING));
        if (state!=WIN && state!=LOSE) bird.Draw();
        DrawRectangle(0,0,WIDTH,82,RAYWHITE);
        DrawText("OWL RESCUE",20,8,24,DARKBLUE);
        DrawText(TextFormat("Score: %i    Attempts: %i    Owlets left: %i",score.GetPoints(),attempts,level.TargetsLeft()),20,40,22,BLACK);
        DrawText("Mouse: Aim / Release   P: Pause   R: Restart   Esc: Quit",20,565,19,RAYWHITE);
        if (EXTENSION) DrawText(bird.CanBoost()?"SPACE: Speed boost ready":"Speed boost used",700,18,19,DARKBLUE);
        if (state==TITLE || state==PAUSED || state==WIN || state==LOSE) {
            DrawRectangle(240,190,520,150,RAYWHITE);
            const char* message="Press ENTER to start";
            if (state==PAUSED) message="Paused - Press P";
            if (state==WIN) message="ALL OWLETS RESCUED!";
            if (state==LOSE) message="OUT OF ATTEMPTS - Press R";
            DrawText(message,500-MeasureText(message,28)/2,235,28,DARKBLUE);
            DrawText("Hit the crow to rescue all remaining owlets!",270,285,19,DARKGRAY);
        }
    }
};

int main() {
    InitWindow(WIDTH, HEIGHT, "Owl Rescue");
    InitAudioDevice();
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
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
