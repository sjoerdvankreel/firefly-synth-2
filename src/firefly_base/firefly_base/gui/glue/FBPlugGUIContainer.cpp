#include <firefly_base/gui/shared/FBPlugGUI.hpp>
#include <firefly_base/gui/shared/FBLookAndFeel.hpp>
#include <firefly_base/base/shared/FBHostContext.hpp>
#include <firefly_base/gui/glue/FBPlugGUIContainer.hpp>

#include <firefly_base/base/shared/FBLogging.hpp>
#include <firefly_base/base/topo/static/FBStaticTopo.hpp>
#include <firefly_base/base/topo/runtime/FBRuntimeTopo.hpp>

using namespace juce;

FBPlugGUIContainer::
~FBPlugGUIContainer() {}

FBPlugGUIContainer::
FBPlugGUIContainer(FBHostContext* hostContext):
FBPlugGUIContext(hostContext),
_gui(hostContext->Topo()->static_->guiFactory(hostContext))
{
  FB_LOG_ENTRY_EXIT();
  setOpaque(true);
  setVisible(true);

  FB_LOG_INFO("Calculating GUI size.");
  int plugWidth = hostContext->Topo()->static_->guiWidth;
  int plugHeight = GetHeightForAspectRatio(plugWidth);
  FB_LOG_INFO("Calculated GUI size.");

  FB_LOG_INFO("Adjusting JUCE GUI size.");
  setSize(plugWidth, plugHeight);
  FB_LOG_INFO("Adjusted JUCE GUI size.");

  FB_LOG_INFO("Adjusting plug GUI size.");
  _gui->setSize(plugWidth, plugHeight);
  FB_LOG_INFO("Adjusted plug GUI size.");

  FB_LOG_INFO("Showing plug GUI.");
  addAndMakeVisible(_gui.get());
  FB_LOG_INFO("Showed plug GUI.");
}

void 
FBPlugGUIContainer::paint(Graphics& g)
{
  g.fillAll(Colours::black);
}

void 
FBPlugGUIContainer::RequestRepaint()
{
  repaint();
}

void
FBPlugGUIContainer::RemoveFromDesktop()
{
  removeFromDesktop();
}

void
FBPlugGUIContainer::UpdateExchangeState()
{
  _gui->UpdateExchangeState();
}

void
FBPlugGUIContainer::SetVisible(bool visible)
{
  setVisible(visible);
}

bool
FBPlugGUIContainer::AddToDesktop(void* parent)
{
  addToDesktop(0, parent);
#if JUCE_WINDOWS
  // JUCE would otherwise apply the parent window's DPI scale on top of
  // our own (host-provided) scale, leading to double scaling. We do all
  // scaling ourselves, so JUCE coordinates must equal physical pixels.
  // If the host never tells us the scale, fall back to the parent DPI.
  auto* peer = getPeer();
  if (peer == nullptr)
    return false;
  double parentScale = peer->getPlatformScaleFactor();
  peer->setCustomPlatformScaleFactor(1.0);
  bool sizeChanged = SetFallbackSystemScale(parentScale);
  peer->updateBounds();
  return sizeChanged;
#else
  return false;
#endif
}

void
FBPlugGUIContainer::SetGUIParamNormalizedFromHost(int index, double normalized)
{
  _gui->GUIParamNormalizedChanged(index, normalized);
}

void
FBPlugGUIContainer::SetAudioParamNormalizedFromHost(int index, double normalized)
{
  _gui->AudioParamNormalizedChangedFromHost(index, normalized);
}

void
FBPlugGUIContainer::RequestRescale(double combinedScale)
{
  auto hostSize = GetHostSize();
  setSize(hostSize.first, hostSize.second);
  _gui->SetScale(combinedScale);
}