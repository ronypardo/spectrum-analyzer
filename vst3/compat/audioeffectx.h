// Minimal replacement for the discontinued VST2 SDK classes used by this
// plugin. Written from scratch; calls are forwarded to the VST3 host.
#pragma once
#include <string.h>

typedef int   VstInt32;
typedef short VstInt16;

enum {kVstMaxEffectNameLen = 32, kVstMaxVendorStrLen = 64,
      kVstMaxProductStrLen = 64, kVstMaxProgNameLen = 24};
enum VstPlugCategory {kPlugCategEffect = 1};
enum {MODIFIER_SHIFT = 1, MODIFIER_ALTERNATE = 2,
      MODIFIER_COMMAND = 4, MODIFIER_CONTROL = 8};

struct ERect       {VstInt16 top, left, bottom, right;};
struct VstKeyCode  {VstInt32 character; unsigned char virt, modifier;};

struct VstHost
{
    virtual void setDirty() = 0;
    virtual bool resize(int w, int h) = 0;
};
typedef VstHost* audioMasterCallback;

class AudioEffectX;

class AEffEditor
{
public:
    AEffEditor(AudioEffectX* e = 0) : effect(e), systemWindow(0) {}
    virtual ~AEffEditor() {}
    virtual bool open(void* ptr)            {systemWindow = ptr; return false;}
    virtual void close()                    {systemWindow = 0;}
    virtual bool getRect(ERect**)           {return false;}
    virtual bool onKeyDown(VstKeyCode&)     {return false;}
protected:
    AudioEffectX* effect;
    void* systemWindow;
};

class AudioEffectX
{
public:
    AudioEffectX(audioMasterCallback host, VstInt32, VstInt32)
        : editor(0), sampleRate(44100.f), host(host) {}
    virtual ~AudioEffectX() {delete editor;}

    virtual void setSampleRate(float rate)  {sampleRate = rate;}

    void setUniqueID(VstInt32)              {}
    void setNumInputs(VstInt32)             {}
    void setNumOutputs(VstInt32)            {}
    void canDoubleReplacing(bool = true)    {}
    void programsAreChunks(bool = true)     {}
    void setEditor(AEffEditor* e)           {editor = e;}
    AEffEditor* getEditor() const           {return editor;}

    void setParameterAutomated(VstInt32, float) {if (host) host->setDirty();}
    VstInt32 canHostDo(const char* s)       {return !strcmp(s, "sizeWindow") ? 1 : 0;}
    bool sizeWindow(VstInt32 w, VstInt32 h) {return host && host->resize(w, h);}

protected:
    AEffEditor*         editor;
    float               sampleRate;
    audioMasterCallback host;
};
