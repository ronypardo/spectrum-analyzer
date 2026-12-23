// VST3 entry point for Seven Phases Spectrum Analyzer (Windows x64).
// The original code uses the ANSI Win32 API, so windows.h has to be
// included before the SDK and without UNICODE.
#undef UNICODE
#undef _UNICODE
#define NOMINMAX
#include "includes.h"
#include <string.h>
#include <stdio.h>

#include "public.sdk/source/vst/vstsinglecomponenteffect.h"
#include "public.sdk/source/common/pluginview.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/base/keycodes.h"

#include "main.h"
#include "kali/app.dll.h"

namespace {

using namespace Steinberg;
using namespace Steinberg::Vst;

class View;

class Effect : public SingleComponentEffect, public VstHost
{
public:
    Effect() : plugin(0), view(0) {}

    static FUnknown* create(void*)
    {
        return static_cast<IAudioProcessor*>(new Effect);
    }

    tresult PLUGIN_API initialize(FUnknown* context) SMTG_OVERRIDE
    {
        tresult r = SingleComponentEffect::initialize(context);
        if (r != kResultOk)
            return r;
        addAudioInput(STR16("Stereo In"), SpeakerArr::kStereo);
        addAudioOutput(STR16("Stereo Out"), SpeakerArr::kStereo);
        plugin = new Plugin(this);
        return kResultOk;
    }

    tresult PLUGIN_API terminate() SMTG_OVERRIDE
    {
        delete plugin;
        plugin = 0;
        return SingleComponentEffect::terminate();
    }

    tresult PLUGIN_API setBusArrangements(SpeakerArrangement* in, int32 nIn,
        SpeakerArrangement* out, int32 nOut) SMTG_OVERRIDE
    {
        if (nIn == 1 && nOut == 1
            && in[0] == SpeakerArr::kStereo && out[0] == SpeakerArr::kStereo)
                return SingleComponentEffect::setBusArrangements(in, nIn, out, nOut);
        return kResultFalse;
    }

    tresult PLUGIN_API canProcessSampleSize(int32 size) SMTG_OVERRIDE
    {
        return (size == kSample32 || size == kSample64) ? kResultTrue : kResultFalse;
    }

    tresult PLUGIN_API setupProcessing(ProcessSetup& setup) SMTG_OVERRIDE
    {
        if (plugin)
            plugin->setSampleRate(float(setup.sampleRate));
        return SingleComponentEffect::setupProcessing(setup);
    }

    tresult PLUGIN_API setActive(TBool state) SMTG_OVERRIDE
    {
        if (plugin && !state)
            plugin->suspend();
        return SingleComponentEffect::setActive(state);
    }

    tresult PLUGIN_API process(ProcessData& data) SMTG_OVERRIDE
    {
        if (!plugin || data.numSamples <= 0 || data.numInputs < 1 || data.numOutputs < 1
            || data.inputs[0].numChannels < 2 || data.outputs[0].numChannels < 2)
                return kResultOk;

        if (data.symbolicSampleSize == kSample64)
            plugin->processDoubleReplacing(data.inputs[0].channelBuffers64,
                data.outputs[0].channelBuffers64, data.numSamples);
        else
            plugin->processReplacing(data.inputs[0].channelBuffers32,
                data.outputs[0].channelBuffers32, data.numSamples);

        data.outputs[0].silenceFlags = data.inputs[0].silenceFlags;
        return kResultOk;
    }

    tresult PLUGIN_API getState(IBStream* state) SMTG_OVERRIDE
    {
        if (!plugin)
            return kResultFalse;
        int values[sa::config::ParameterCount];
        memcpy(values, plugin->getPreset(), sizeof(values));
        int32 written = 0;
        return state->write(values, sizeof(values), &written);
    }

    tresult PLUGIN_API setState(IBStream* state) SMTG_OVERRIDE
    {
        if (!plugin)
            return kResultFalse;
        int values[sa::config::ParameterCount];
        memcpy(values, plugin->getPreset(), sizeof(values));
        int32 read = 0;
        state->read(values, sizeof(values), &read);
        if (read < int32(sizeof(int)))
            return kResultFalse;
        plugin->setPreset(values);
        return kResultOk;
    }

    IPlugView* PLUGIN_API createView(FIDString name) SMTG_OVERRIDE;

    void setDirty()
    {
        FUnknownPtr<IComponentHandler2> handler(componentHandler);
        if (handler)
            handler->setDirty(true);
    }

    bool resize(int w, int h);

    Plugin* plugin;
    View*   view;
};

class View : public CPluginView
{
public:
    View(Effect* e) : effect(e), parent(0) {effect->addRef(); effect->view = this;}

    ~View()
    {
        if (effect->view == this)
            effect->view = 0;
        effect->release();
    }

    tresult PLUGIN_API isPlatformTypeSupported(FIDString type) SMTG_OVERRIDE
    {
        return strcmp(type, kPlatformTypeHWND) ? kResultFalse : kResultTrue;
    }

    tresult PLUGIN_API attached(void* handle, FIDString type) SMTG_OVERRIDE
    {
        if (!effect->plugin || isPlatformTypeSupported(type) != kResultTrue)
            return kResultFalse;
        parent = (HWND) handle;
        if (!effect->plugin->getEditor()->open(handle))
            return kResultFalse;
        CPluginView::attached(handle, type);
        if (HWND child = ::GetWindow(parent, GW_CHILD))
        {
            RECT r;
            ::GetWindowRect(child, &r);
            effect->resize(r.right - r.left, r.bottom - r.top);
        }
        return kResultOk;
    }

    tresult PLUGIN_API removed() SMTG_OVERRIDE
    {
        if (effect->plugin)
            effect->plugin->getEditor()->close();
        parent = 0;
        return CPluginView::removed();
    }

    tresult PLUGIN_API getSize(ViewRect* size) SMTG_OVERRIDE
    {
        if (!size || !effect->plugin)
            return kResultFalse;
        namespace n = sa::config::parameters;
        const int* v = effect->plugin->shared.parameter;
        *size = ViewRect(0, 0, v[n::w], v[n::h]);
        return kResultTrue;
    }

    tresult PLUGIN_API canResize() SMTG_OVERRIDE {return kResultTrue;}

    tresult PLUGIN_API onSize(ViewRect* size) SMTG_OVERRIDE
    {
        HWND child = parent ? ::GetWindow(parent, GW_CHILD) : 0;
        if (size && child)
        {
            RECT r;
            ::GetWindowRect(child, &r);
            if (r.right - r.left != size->getWidth()
                || r.bottom - r.top != size->getHeight())
                    ::SetWindowPos(child, 0, 0, 0, size->getWidth(), size->getHeight(),
                        SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        }
        return CPluginView::onSize(size);
    }

    tresult PLUGIN_API onKeyDown(char16 key, int16, int16 modifiers) SMTG_OVERRIDE
    {
        if (!parent || !effect->plugin || !key)
            return kResultFalse;
        VstKeyCode code = {key, 0, 0};
        if (modifiers & kShiftKey)     code.modifier |= MODIFIER_SHIFT;
        if (modifiers & kAlternateKey) code.modifier |= MODIFIER_ALTERNATE;
        if (modifiers & kCommandKey)   code.modifier |= MODIFIER_CONTROL;
        return effect->plugin->getEditor()->onKeyDown(code) ? kResultTrue : kResultFalse;
    }

    bool resize(int w, int h)
    {
        ViewRect r(0, 0, w, h);
        return plugFrame && plugFrame->resizeView(this, &r) == kResultTrue;
    }

private:
    Effect* effect;
    HWND    parent;
};

IPlugView* PLUGIN_API Effect::createView(FIDString name)
{
    return (name && !strcmp(name, ViewType::kEditor)) ? new View(this) : 0;
}

bool Effect::resize(int w, int h)
{
    return view && view->resize(w, h);
}

const FUID cid(0x8F3A61C2, 0x4B7E4D19, 0xA5C07E2B, 0x53706842);

} // namespace

extern "C" SMTG_EXPORT_SYMBOL bool InitDll() {return true;}
extern "C" SMTG_EXPORT_SYMBOL bool ExitDll() {return true;}

BEGIN_FACTORY_DEF("Seven Phases", "https://github.com/seven-phases/spectrum-analyzer", "")

    DEF_CLASS2(INLINE_UID_FROM_FUID(cid),
        Steinberg::PClassInfo::kManyInstances,
        kVstAudioEffectClass,
        NAME " Blue",
        0,
        "Fx|Analyzer",
        VERSION_STR,
        kVstVersionString,
        Effect::create)

END_FACTORY
