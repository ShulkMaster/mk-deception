#ifndef MWSCREENENGINE_GAMEVARIABLES_H
#define MWSCREENENGINE_GAMEVARIABLES_H

#include "dolphin/types.h"

typedef struct GMTextureInfo_t GMTextureInfo_t;

class ScreenMgr;
class ScreenAction;
class ScreenObject;

class GameVariables {
public:
    GameVariables();

    virtual void Init() = 0;
    virtual void Dispose() = 0;
    virtual int HandleAction(ScreenMgr* mgr, const ScreenAction* action);
    virtual void HandleEvent(ScreenObject* object, int event, int arg);
    virtual int GetInt(int id) = 0;
    virtual unsigned int IsValidInt(int a, int b, int c);
    virtual void SetInt(int id, int value) = 0;
    virtual float GetFloat(int id) = 0;
    virtual void SetFloat(int id, float value) = 0;
    virtual char* GetString(int id) = 0;
    virtual void SetString(int id, char* str) = 0;
    virtual void GetIntArray(int id, int* out, int count) = 0;
    virtual void SetIntArray(int id, int* values, int count) = 0;
    virtual int IsValidOption(int id);
    virtual int GetRowState(int id, int row);
    virtual void SetRowState(int id, int row, int value);
    virtual int GetColState(int id, int col);
    virtual void SetColState(int id, int col, int value);
    virtual int GetStringCollection(int id, char*** out) = 0;
    virtual int GetStringMatrixCollection(int id, char*** out, int& rows) = 0;
    virtual void FreeStringCollection(int id, char** strings,
                                      unsigned int count) = 0;
    virtual int GetNumStrings(int id) = 0;
    virtual int GetTextureCollection(int id, GMTextureInfo_t* out,
                                     unsigned int& count) = 0;
    virtual void FreeTextureCollection(int id, GMTextureInfo_t* info) = 0;

    unsigned int IsValidOptionRange(unsigned int id);
    unsigned int IsValidCollectionRange(unsigned int id);
    void SetOptionRange(unsigned int minId, unsigned int maxId);
    void SetCollectionRange(unsigned int minId, unsigned int maxId);

    int m_optMin;
    int m_optMax;
    int m_colMin;
    int m_colMax;
    int m_pad14;
    GameVariables* m_next;
};

RETAIL_LAYOUT_CHECK(GameVariablesSizeCheck, sizeof(GameVariables) == 0x1C);

class GameVariableDispatcher {
public:
    GameVariableDispatcher();

    void Register(GameVariables* vars);

    unsigned int IsValidInt(unsigned int a, unsigned int b, unsigned int c,
                            unsigned int id, int value);
    int GetInt(unsigned int unused, unsigned int id);
    void SetInt(unsigned int unused, unsigned int id, int value);
    char* GetString(unsigned int unused, unsigned int id);
    void GetIntArray(unsigned int unused, unsigned int id, int* out, int count);
    void SetIntArray(unsigned int unused, unsigned int id, int* values, int count);
    void SetString(unsigned int unused, unsigned int id, char* str);
    int GetRowState(unsigned int unused, unsigned int id, int row);
    int GetColState(unsigned int unused, unsigned int id, int col);
    void SetRowState(unsigned int unused, unsigned int id, int row, int value);
    void SetColState(unsigned int unused, unsigned int id, int col, int value);
    unsigned int IsValidOption(unsigned int unused, unsigned int id);
    int GetStringCollection(unsigned int unused, unsigned int id, char*** out);
    int GetStringMatrixCollection(unsigned int unused, unsigned int id, char*** out,
                                  int& rows);
    void FreeStringCollection(unsigned int unused, unsigned int id, char** strings,
                              unsigned int count);
    int GetTextureCollection(unsigned int unused, int id, GMTextureInfo_t* out,
                             unsigned int& count);
    void FreeTextureCollection(unsigned int unused, int id, GMTextureInfo_t* info);

    int HandleAction(ScreenMgr* mgr, const ScreenAction* action);
    void HandleEvent(ScreenObject* object, int event, int arg);

    int GetInt(int id);
    void SetString(int id, char* str);
    int GetTextureCollection(int id, GMTextureInfo_t* out, unsigned int& count);
    void FreeTextureCollection(int id, GMTextureInfo_t* info);

    GameVariables* m_head;
};

#endif
