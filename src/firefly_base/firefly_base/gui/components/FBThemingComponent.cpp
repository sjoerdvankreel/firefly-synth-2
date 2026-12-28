#include <firefly_base/gui/shared/FBGUI.hpp>
#include <firefly_base/gui/shared/FBPlugGUI.hpp>
#include <firefly_base/gui/shared/FBLookAndFeel.hpp>
#include <firefly_base/gui/components/FBThemingComponent.hpp>
#include <firefly_base/base/topo/static/FBStaticTopo.hpp>
#include <firefly_base/base/topo/runtime/FBRuntimeTopo.hpp>

using namespace juce;

FBThemedComponent::
FBThemedComponent(FBPlugGUI* plugGUI, int componentId, Component* content):
Component(),
_plugGUI(plugGUI),
_componentId(componentId)
{
  addAndMakeVisible(content);
}

void 
FBThemedComponent::paint(Graphics& g)
{
  g.fillAll(FBGetLookAndFeelFor(_plugGUI)->FindColorSchemeFor(*this).background);
}

FBColorScheme const*
FBThemedComponent::GetScheme() const
{
  auto topo = _plugGUI->HostContext()->Topo();
  auto componentIter = topo->static_->themedComponents.find(ComponentId());
  if (componentIter == topo->static_->themedComponents.end())
    return nullptr;
  return FBGetLookAndFeelFor(_plugGUI)->FindSchemeForComponent(componentIter->second.id);
}

void
FBThemedComponent::resized()
{
  getChildComponent(0)->setBounds(getLocalBounds());
  getChildComponent(0)->resized();
}

int
FBThemedComponent::FixedHeight() const
{
  auto sizingChild = dynamic_cast<IFBVerticalAutoSize*>(getChildComponent(0));
  return sizingChild != nullptr ? sizingChild->FixedHeight() : 0;
}
 
int
FBThemedComponent::FixedWidth(int height) const
{
  auto sizingChild = dynamic_cast<IFBHorizontalAutoSize*>(getChildComponent(0));
  return sizingChild != nullptr ? sizingChild->FixedWidth(height): 0;
}

FBModuleComponent::
FBModuleComponent(
  FBPlugGUI* plugGUI) :
Component(),
_plugGUI(plugGUI) {}

FBModuleComponent::
FBModuleComponent(
  FBPlugGUI* plugGUI, 
  int moduleIndex, int moduleSlot, 
  Component* content):
Component(),
_moduleSlot(moduleSlot),
_moduleIndex(moduleIndex),
_content(content),
_plugGUI(plugGUI)
{
  addAndMakeVisible(content);
}

void
FBModuleComponent::resized()
{
  if (_content != nullptr)
  {
    getChildComponent(0)->setBounds(getLocalBounds());
    getChildComponent(0)->resized();
  }
}

void 
FBModuleComponent::SetModuleContent(int moduleIndex, int moduleSlot, Component* content)
{
  if (_content != nullptr)
    removeChildComponent(0);
  _moduleSlot = moduleSlot;
  _moduleIndex = moduleIndex;
  _content = content;

  if(_content != nullptr)
    addAndMakeVisible(content);

  // need explicit repaint because module index/slot changes how the L&F reacts
  repaint();
}

FBColorScheme const*
FBModuleComponent::GetScheme() const
{
  auto topo = _plugGUI->HostContext()->Topo();
  int rtModuleIndex = topo->moduleTopoToRuntime.at({ ModuleIndex(), ModuleSlot() });
  return FBGetLookAndFeelFor(_plugGUI)->FindSchemeForModule(rtModuleIndex);
}

int
FBModuleComponent::FixedHeight() const
{
  if (_content == nullptr)
    return 0;
  auto sizingChild = dynamic_cast<IFBVerticalAutoSize*>(getChildComponent(0));
  return sizingChild != nullptr ? sizingChild->FixedHeight() : 0;
}

int
FBModuleComponent::FixedWidth(int height) const
{
  if (_content == nullptr)
    return 0;
  auto sizingChild = dynamic_cast<IFBHorizontalAutoSize*>(getChildComponent(0));
  return sizingChild != nullptr ? sizingChild->FixedWidth(height) : 0;
}