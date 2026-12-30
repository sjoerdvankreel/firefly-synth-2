#include <firefly_base/gui/shared/FBGUI.hpp>
#include <firefly_base/gui/shared/FBTheme.hpp>
#include <firefly_base/gui/shared/FBPlugGUI.hpp>
#include <firefly_base/gui/shared/FBLookAndFeel.hpp>
#include <firefly_base/gui/components/FBCardComponent.hpp>
#include <firefly_base/base/shared/FBUtility.hpp>
#include <firefly_base/base/shared/FBHostContext.hpp>
#include <firefly_base/base/topo/runtime/FBRuntimeParam.hpp>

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
  auto bounds = getLocalBounds().toFloat();
  auto color = scheme.sectionBackground;
  ColourGradient gradient(
    color, 0.0f, bounds.getY(),
    color.withAlpha(0.33f), 0.0f, bounds.getBottom(), false);
  gradient.addColour(0.85f, color);
  g.setGradientFill(gradient);
  g.fillRect(bounds);
}

int 
FBCardComponent::FixedHeight() const
{
  auto sizingChild = dynamic_cast<IFBVerticalAutoSize const*>(_content);
  int margin = _margin ? Margin : 0;
  return sizingChild ? sizingChild->FixedHeight() + 2 * margin : 0;
}

int 
FBCardComponent::FixedWidth(int height) const
{
  auto sizingChild = dynamic_cast<IFBHorizontalAutoSize const*>(_content);
  int margin = _margin ? Margin : 0;
  return sizingChild ? sizingChild->FixedWidth(height - 2 * margin) + 2 * margin : 0;
}

FBHeaderCardComponent::
FBHeaderCardComponent(FBPlugGUI* plugGUI, std::string const& header, bool gradient, FBCardComponent* content) :
_plugGUI(plugGUI), _header(header), _gradient(gradient), _content(content)
{
  addAndMakeVisible(content);
}

void
FBHeaderCardComponent::resized()
{
  _content->setBounds(getLocalBounds().withY(HeaderHeight).withHeight(getLocalBounds().getHeight() - HeaderHeight));
  _content->resized();
}

void
FBHeaderCardComponent::PaintHeader(
  Graphics& g, FBPlugGUI* plugGUI, Colour const& primary,
  Rectangle<float> const& bounds, std::string const& text, bool gradient)
{
  auto lnf = FBGetLookAndFeelFor(plugGUI);
  Path headerPath;
  headerPath.addRoundedRectangle(
    bounds.getX(), bounds.getY(),
    bounds.getWidth(), bounds.getHeight(),
    3.0f, 3.0f, true, true, false, false);
  auto headerColor = primary.darker(0.25f);
  if (gradient)
    g.setGradientFill(ColourGradient(
      headerColor, bounds.getX(), 0.0f,
      headerColor.withMultipliedAlpha(0.5f), bounds.getRight(), 0.0f, false));
  else
    g.setColour(headerColor);
  g.fillPath(headerPath);
  g.setColour(Colours::white);
  g.setFont(lnf->GetHeaderFont());
  g.drawText(text, bounds.withTrimmedLeft(2.0f), Justification::centredLeft, false);
}

void
FBHeaderCardComponent::paint(Graphics& g)
{
  auto lnf = FBGetLookAndFeelFor(_plugGUI);
  auto const& scheme = lnf->FindColorSchemeFor(*this);
  auto headerBounds = Rectangle<float>(
    (float)getLocalBounds().getX(),
    (float)getLocalBounds().getY(),
    (float)getLocalBounds().getWidth(),
    (float)HeaderHeight);
  PaintHeader(g, _plugGUI, scheme.primary, headerBounds, _header, _gradient);
}

int
FBHeaderCardComponent::FixedHeight() const
{
  return _content->FixedHeight() + HeaderHeight;
}

int
FBHeaderCardComponent::FixedWidth(int height) const
{
  return _content->FixedWidth(height - HeaderHeight);
}

void
FBHeaderCardComponent::SetHeader(std::string const& header)
{
  if (_header == header)
    return;
  _header = header;
  repaint(getLocalBounds().withHeight(HeaderHeight));
}

FBParamHeaderCardComponent::
~FBParamHeaderCardComponent()
{
  _plugGUI->RemoveParamListener(this);
}

FBParamHeaderCardComponent::
FBParamHeaderCardComponent(
  FBPlugGUI* plugGUI, std::string const& name, bool gradient,
  FBRuntimeParam const* param, FBCardComponent* content):
FBParamHeaderCardComponent(plugGUI, name, gradient, { param }, 
  [param](std::vector<double> const& normalized) { return param->NormalizedToTextWithUnit(false, normalized[0]); }, 
  content) {}

FBParamHeaderCardComponent::
FBParamHeaderCardComponent(
  FBPlugGUI* plugGUI, std::string const& name, bool gradient,
  std::vector<FBRuntimeParam const*> const& params,
  std::function<std::string(std::vector<double> const&)> normalizedToText,
  FBCardComponent* content):
FBHeaderCardComponent(plugGUI, name, gradient, content),
_plugGUI(plugGUI),
_name(name),
_params(params),
_normalizedToText(normalizedToText)
{
  UpdateHeader();
  plugGUI->AddParamListener(this);
}

void
FBParamHeaderCardComponent::AudioParamChanged(int index, double /*normalized*/, bool /*changedFromUI*/)
{
  for (int i = 0; i < _params.size(); i++)
    if (_params[i]->runtimeParamIndex == index)
    {
      UpdateHeader();
      break;
    }
}

void
FBParamHeaderCardComponent::UpdateHeader()
{
  std::vector<double> normalized = {};
  for (int i = 0; i < _params.size(); i++)
    normalized.push_back(_plugGUI->HostContext()->GetAudioParamNormalized(_params[i]->runtimeParamIndex));
  SetHeader(FBAsciiToUpper(_name + ": " + _normalizedToText(normalized)));
}