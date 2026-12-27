#include <firefly_base/gui/shared/FBGUI.hpp>
#include <firefly_base/gui/shared/FBTheme.hpp>
#include <firefly_base/gui/shared/FBLookAndFeel.hpp>
#include <firefly_base/gui/components/FBCardComponent.hpp>

using namespace juce;

static int const Margin = 1;

FBCardComponent::
FBCardComponent(FBPlugGUI* plugGUI, juce::Component* content, bool margin):
_plugGUI(plugGUI), _content(content), _margin(margin)
{
  addAndMakeVisible(content);
}

void 
FBCardComponent::resized()
{
  _content->setBounds(getLocalBounds().reduced(_margin? Margin: 0));
  _content->resized();
}

void 
FBCardComponent::paint(Graphics& g)
{
  auto lnf = FBGetLookAndFeelFor(_plugGUI);
  auto const& scheme = lnf->FindColorSchemeFor(*this);
  g.setColour(scheme.sectionBackground);
  g.fillRect(getLocalBounds().toFloat());
}

int 
FBCardComponent::FixedHeight() const
{
  auto sizingChild = dynamic_cast<IFBVerticalAutoSize const*>(_content);
  return sizingChild ? sizingChild->FixedHeight() : 0;
}

int 
FBCardComponent::FixedWidth(int height) const
{
  auto sizingChild = dynamic_cast<IFBHorizontalAutoSize const*>(_content);
  return sizingChild ? sizingChild->FixedWidth(height) : 0;
}