#ifndef MWSCREENENGINE_SCREENANIMSCENE_H
#define MWSCREENENGINE_SCREENANIMSCENE_H

struct SERefTable;
struct SEAnimSceneData_t;
struct SEElements_t;

enum AnimDirectionE {
    kAnimDirectionForward = 0,
    kAnimDirectionReverse = 1
};

class ScreenAnimScene {
public:
    float m_speed;
    int m_time;
    float m_untilTime;
    int m_flags;
    SEElements_t* m_elements;
    SEAnimSceneData_t* m_data;

    int CalculateMaxTime();
    void PlayUntilTime(int time);
    void SnapToTime(int time);
    void Process(int dt);
    int GetTime();
    void Reset();
    void Play(AnimDirectionE direction, unsigned int resetTime);
    void Stop();
    unsigned int GetState();
    void ResetTime();
    AnimDirectionE GetDirection();
    void SetDirection(AnimDirectionE direction);
    void SetSpeed(float speed);
};

#endif
