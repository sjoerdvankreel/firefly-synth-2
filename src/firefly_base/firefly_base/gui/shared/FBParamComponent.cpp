#include <firefly_base/gui/shared/FBPlugGUI.hpp>
#include <firefly_base/gui/shared/FBParamComponent.hpp>
#include <firefly_base/base/shared/FBHostContext.hpp>
#include <firefly_base/base/topo/runtime/FBRuntimeParam.hpp>

FBParamComponent::
FBParamComponent(FBPlugGUI* plugGUI, FBRuntimeParam const* param, bool isThemed):
FBParamsDependent(plugGUI, param->topoIndices.param.slot, param->topoIndices.module, param->static_.dependencies),
_isThemed(isThemed),
_param(param) {}

FBColorScheme const* 
FBParamComponent::GetScheme(FBTheme const& theme) const
{  
  if (!_isThemed)
    return nullptr;
  int rtParamIndex = Param()->runtimeParamIndex;
  int rtModuleIndex = Param()->runtimeModuleIndex;
  return _plugGUI->HostContext()->Topo()->FindSchemeForAudio(theme, rtModuleIndex, rtParamIndex);
}

FBGUIParamComponent::
FBGUIParamComponent(FBPlugGUI* plugGUI, FBRuntimeGUIParam const* param, bool isThemed):
FBParamsDependent(plugGUI, param->topoIndices.param.slot, param->topoIndices.module, param->static_.dependencies),
_isThemed(isThemed),
_param(param) {}

FBColorScheme const*
FBGUIParamComponent::GetScheme(FBTheme const& theme) const
{
  if (!_isThemed)
    return nullptr;
  int rtParamIndex = Param()->runtimeParamIndex;
  int rtModuleIndex = Param()->runtimeModuleIndex;
  return _plugGUI->HostContext()->Topo()->FindSchemeForGUI(theme, rtModuleIndex, rtParamIndex);
}

FBGUIParamControl::
FBGUIParamControl(FBPlugGUI* plugGUI, FBRuntimeGUIParam const* param, bool isThemed):
FBGUIParamComponent(plugGUI, param, isThemed) {}

FBParamControl::
FBParamControl(FBPlugGUI* plugGUI, FBRuntimeParam const* param, bool isThemed):
FBParamComponent(plugGUI, param, isThemed) {}

void
FBParamControl::StartFlashDisabling()
{
  if (_isFlashDisabling)
    return;
  _isFlashDisabling = true;
  auto component = dynamic_cast<juce::Component*>(this);
  component->repaint();
  // Control may be destroyed before this runs.
  juce::Component::SafePointer<juce::Component> safeComponent(component);
  juce::Timer::callAfterDelay(1000, [this, safeComponent]() {
    if (safeComponent == nullptr)
      return;
    _isFlashDisabling = false;
    safeComponent->repaint(); });
}