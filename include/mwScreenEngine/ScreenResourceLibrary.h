#ifndef MWSCREENENGINE_SCREENRESOURCELIBRARY_H
#define MWSCREENENGINE_SCREENRESOURCELIBRARY_H
class ScreenResourceLibrary {
public:
    ScreenResourceLibrary(ScreenResourceLibrary*);
    virtual ~ScreenResourceLibrary();
    virtual char* GetString(int) { return 0; }
    virtual char* GetString(char*) { return 0; }
    ScreenResourceLibrary* m_parent;
};
#endif
