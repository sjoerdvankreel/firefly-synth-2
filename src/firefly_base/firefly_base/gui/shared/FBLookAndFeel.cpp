#include <firefly_base/gui/shared/FBPlugGUI.hpp>
#include <firefly_base/gui/controls/FBLabel.hpp>
#include <firefly_base/gui/controls/FBSlider.hpp>
#include <firefly_base/gui/controls/FBComboBox.hpp>
#include <firefly_base/gui/controls/FBInstanceNameEditor.hpp>
#include <firefly_base/gui/controls/FBToggleButton.hpp>
#include <firefly_base/gui/controls/FBLastTweaked.hpp>
#include <firefly_base/base/shared/FBHostContext.hpp>
#include <firefly_base/gui/shared/FBLookAndFeel.hpp>
#include <firefly_base/gui/components/FBTabComponent.hpp>
#include <firefly_base/gui/components/FBThemingComponent.hpp>
#include <firefly_base/gui/components/FBFileBrowserComponent.hpp>
#include <firefly_base/base/topo/runtime/FBRuntimeParam.hpp>
#include <firefly_base/base/topo/static/FBStaticTopo.hpp>

using namespace juce;

static const int TabSizeSmall = 40;
static const int TabSizeLarge = 60;
static const float HighlightAlpha = 0.4;
static const float FlashDisableAlpha = 0.75f;
static const float ToggleCheckedAlpha = 0.9f;
static const float ToggleUncheckedAlpha = 0.75f;

// Juce delegates combo tooltip to label tooltip, but we never set that one.
// We just generate tooltips on the fly. So instead, have the label ask the combo for the tip.
class FBComboBoxLabel :
public juce::Label
{
  ComboBox* _box;

public:
  String getTooltip() override;
  FBComboBoxLabel(ComboBox* box) : _box(box) {}
};

String
FBComboBoxLabel::getTooltip()
{
  FBParamComboBox* paramBox = nullptr;
  if ((paramBox = dynamic_cast<FBParamComboBox*>(_box)) != nullptr)
    return paramBox->FBParamComboBox::getTooltip();
  FBGUIParamComboBox* guiParamBox = nullptr;
  if ((guiParamBox = dynamic_cast<FBGUIParamComboBox*>(_box)) != nullptr)
    return guiParamBox->FBGUIParamComboBox::getTooltip();
  return Label::getTooltip();
}

static Path
MakeSelectCellPath(Rectangle<int> const& cell, bool isBottom, bool isLeft, bool isRight)
{
  Path p;
  auto bounds = cell.toFloat();
  p.addRoundedRectangle(
    bounds.getX(), bounds.getY(),
    bounds.getWidth(), bounds.getHeight(),
    3.0f, 3.0f, false, false, isBottom && isLeft, isBottom && isRight);
  return p;
}

static double
ConvertValueFromSkewed(FBStaticParamBase const& param, double normalized)
{
  if (param.type != FBParamType::Linear)
    return normalized;
  NormalisableRange<double> range(0.0, 1.0, 0.0, param.Linear().editSkewFactor);
  return range.convertTo0to1(normalized);
}

static bool
GetSliderModulationBounds(Slider const& s, double& minNorm, double& maxNorm)
{
  FBParamSlider const* ps = dynamic_cast<FBParamSlider const*>(&s);
  if (ps == nullptr)
    return false;
  if (!ps->PlugGUI()->HighlightModulationBounds())
    return false;
  if (ps->PlugGUI()->GetParamModulationBounds(ps->Param()->runtimeParamIndex, minNorm, maxNorm) == FBParamModulationBoundsSource::None)
    return false;
  auto const& staticParam = ps->Param()->static_;
  minNorm = ConvertValueFromSkewed(staticParam, minNorm);
  maxNorm = ConvertValueFromSkewed(staticParam, maxNorm);
  return true;
}

static void CreateTabTextLayout(
  const TabBarButton& button, 
  float length, Colour colour, 
  Font const& font, bool centerText, 
  std::string text, TextLayout& textLayout)
{
  AttributedString s;
  if (dynamic_cast<FBTabBarButton const*>(&button))
  {
    if (!centerText)
      text = " " + text;
    s.setJustification(centerText ? Justification::centred : Justification::centredLeft);
  }
  s.append(text, font, colour);
  textLayout.createLayout(s, length);
}

static void
DrawCross(Graphics& g, Rectangle<float> const& bounds)
{
  Path p;
  p.startNewSubPath(bounds.getTopLeft());
  p.lineTo(bounds.getBottomRight());
  g.strokePath(p, PathStrokeType(3.0f, PathStrokeType::JointStyle::beveled, PathStrokeType::EndCapStyle::rounded));
  p = {};
  p.startNewSubPath(bounds.getBottomLeft());
  p.lineTo(bounds.getTopRight());
  g.strokePath(p, PathStrokeType(3.0f, PathStrokeType::JointStyle::beveled, PathStrokeType::EndCapStyle::rounded));
}

FBColorScheme const& 
FBLookAndFeel::FindColorSchemeFor(
  Component const& target) const
{
  Component const* current = &target;
  while (current != nullptr)
  {
    if (auto pc = dynamic_cast<FBParamControl const*>(current))
      if (auto s = pc->GetScheme())
        return *s;
    if (auto gpc = dynamic_cast<FBGUIParamControl const*>(current))
      if (auto s = gpc->GetScheme())
        return *s;
    if (auto tc = dynamic_cast<IFBThemingComponent const*>(current))
      if (auto s = tc->GetScheme())
        return *s;
    current = current->getParentComponent();
  }
  return Theme().global.defaultColorScheme;
}

FBColorScheme const*
FBLookAndFeel::FindSchemeForComponent(int componentId) const
{
  auto schemeIter = _theme.componentColors.find(componentId);
  if (schemeIter != _theme.componentColors.end())
    return &_theme.global.colorSchemes.at(schemeIter->second);
  return nullptr;
}

FBColorScheme const*
FBLookAndFeel::FindSchemeForModule(int runtimeModuleIndex) const
{
  auto moduleIter = _theme.moduleColors.find(runtimeModuleIndex);
  if (moduleIter != _theme.moduleColors.end())
    return &_theme.global.colorSchemes.at(moduleIter->second.colorScheme);
  return nullptr;
}

FBColorScheme const*
FBLookAndFeel::FindSchemeForGUI(int runtimeModuleIndex, int runtimeParamIndex) const
{
  auto moduleIter = _theme.moduleColors.find(runtimeModuleIndex);
  if (moduleIter != _theme.moduleColors.end())
  {
    auto paramIter = moduleIter->second.guiParamColorSchemes.find(runtimeParamIndex);
    if (paramIter == moduleIter->second.guiParamColorSchemes.end())
      return &_theme.global.colorSchemes.at(moduleIter->second.colorScheme);
    return &_theme.global.colorSchemes.at(paramIter->second);
  }
  return nullptr;
}

FBColorScheme const*
FBLookAndFeel::FindSchemeForAudio(int runtimeModuleIndex, int runtimeParamIndex) const
{
  auto moduleIter = _theme.moduleColors.find(runtimeModuleIndex);
  if (moduleIter != _theme.moduleColors.end())
  {
    auto paramIter = moduleIter->second.audioParamColorSchemes.find(runtimeParamIndex);
    if (paramIter == moduleIter->second.audioParamColorSchemes.end())
      return &_theme.global.colorSchemes.at(moduleIter->second.colorScheme);
    return &_theme.global.colorSchemes.at(paramIter->second);
  }
  return nullptr;
}

void 
FBLookAndFeel::DrawLinearSliderExchangeThumb(
  Graphics& g, FBParamSlider& slider, FBColorScheme const& scheme,
  float thumbW, float thumbH, float thumbY, float exchangeValue) 
{
  auto layout = getSliderLayout(slider);
  int sliderRegionStart = layout.sliderBounds.getX();
  int sliderRegionSize = layout.sliderBounds.getWidth();
  float skewed = (float)ConvertValueFromSkewed(slider.Param()->static_, exchangeValue);
  float kx = static_cast<float>(sliderRegionStart + skewed * sliderRegionSize);
  g.setColour(scheme.sliderEngineThumb);
  g.fillRoundedRectangle(kx - thumbW, thumbY, thumbW, thumbH, 2.0f);
  g.fillRoundedRectangle(kx, thumbY, thumbW, thumbH, 2.0f);
}

void 
FBLookAndFeel::DrawRotarySliderExchangeThumb(
  Graphics& g, FBParamSlider& slider, FBColorScheme const& scheme,
  int x, int y, int width, int height,
  float rotaryStartAngle, float rotaryEndAngle, 
  float exchangeValue)
{
  auto bounds = Rectangle<int>(x, y, width, height).toFloat().reduced(8);
  auto radius = jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f;
  float skewed = (float)ConvertValueFromSkewed(slider.Param()->static_, exchangeValue);
  auto toAngle = rotaryStartAngle + skewed * (rotaryEndAngle - rotaryStartAngle);
  auto lineW = 2.0f;
  auto arcRadius = radius - lineW * 0.5f;
  Point<float> thumbPoint(
    bounds.getCentreX() + arcRadius * std::cos(toAngle - MathConstants<float>::halfPi),
    bounds.getCentreY() + arcRadius * std::sin(toAngle - MathConstants<float>::halfPi));
  g.setColour(scheme.sliderEngineThumb);
  g.fillEllipse(thumbPoint.getX() - 3.0f, thumbPoint.getY() - 3.0f, 6.0f, 6.0f);
}

void
FBLookAndFeel::DrawTabButtonPart(
  TabBarButton& button, Graphics& g,
  bool isMouseOver, bool /*isMouseDown*/,
  bool toggleState, bool centerText,
  bool isSeparator, std::string const& text,
  Rectangle<int> const& activeArea_)
{
  auto const& scheme = FindColorSchemeFor(button);
  bool isHeader = button.getTabbedButtonBar().getNumTabs() == 1;
  auto activeArea = activeArea_;
  activeArea.removeFromTop(1);
  activeArea.removeFromBottom(1);

  if (isSeparator)      
    g.setColour(scheme.paramSecondary);
  else if (toggleState || isHeader)
    g.setColour(scheme.activeTabBackground);
  else
    g.setColour(scheme.paramBackground);
  g.fillRoundedRectangle(activeArea.toFloat(), 3.0f);

  if(isHeader || toggleState || isMouseOver)
    g.setColour(scheme.primary);
  else
    g.setColour(scheme.sectionBorder);  
  g.drawRoundedRectangle(activeArea.toFloat(), 3.0f, 1.0f);
           
  TextLayout textLayout;
  const Rectangle<float> area(activeArea.toFloat());
  float length = area.getWidth();
  float depth = area.getHeight();   

  auto textColor = scheme.text2;
  ::CreateTabTextLayout(button, length, textColor, GetFont(), centerText, text, textLayout);
  g.addTransform(AffineTransform::translation(area.getX(), area.getY()));
  textLayout.draw(g, Rectangle<float>(length, depth));
}

void 
FBLookAndFeel::SetTheme(FBTheme const& theme) 
{ 
  _stringSizeCache = {};
  _headerStringWidthCache = {};
  _theme = FBTheme(theme);
  auto fontPath = FBGetThemesFolderPath() / theme.global.resources.folderName / theme.global.resources.fontFileName;
  auto fontBytes = FBReadFile(fontPath);
  _typeface = Typeface::createSystemTypefaceFor(fontBytes.data(), fontBytes.size());
  _font = Font(FontOptions(_typeface)).withHeight((float)_theme.global.fontSize);
  setColour(ScrollBar::ColourIds::thumbColourId, theme.global.defaultColorScheme.fileBrowserHighlight);
  setColour(AlertWindow::ColourIds::textColourId, theme.global.defaultColorScheme.alertWindowPrimary);
  setColour(AlertWindow::ColourIds::backgroundColourId, theme.global.defaultColorScheme.sectionBackground);
  setColour(DirectoryContentsDisplayComponent::ColourIds::textColourId, theme.global.defaultColorScheme.text);
  setColour(DirectoryContentsDisplayComponent::ColourIds::highlightedTextColourId, theme.global.defaultColorScheme.text2);
  setColour(DirectoryContentsDisplayComponent::ColourIds::highlightColourId, theme.global.defaultColorScheme.fileBrowserHighlight);
}   

Point<int> 
FBLookAndFeel::GetStringSizeCached(std::string const& text) const
{
  auto iter = _stringSizeCache.find(text);
  if (iter != _stringSizeCache.end())
    return iter->second;
  auto bounds = TextLayout::getStringBounds(_font, text);
  auto result = juce::Point<int>(
    static_cast<int>(std::ceil(bounds.getWidth())),
    static_cast<int>(std::ceil(bounds.getHeight())));
  _stringSizeCache[text] = result;
  return result;
}

int
FBLookAndFeel::GetHeaderStringWidthCached(std::string const& text) const
{
  auto iter = _headerStringWidthCache.find(text);
  if (iter != _headerStringWidthCache.end())
    return iter->second;
  auto bounds = TextLayout::getStringBounds(_headerFont, text);
  auto result = static_cast<int>(std::ceil(bounds.getWidth()));
  _headerStringWidthCache[text] = result;
  return result;
}
    
BorderSize<int> 
FBLookAndFeel::getLabelBorderSize(
  Label&)
{
  return { 1, 2, 1, 2 };
}

int
FBLookAndFeel::getTabButtonBestWidth(
  juce::TabBarButton& button, int /*tabDepth*/)
{
  int barWidth = button.getTabbedButtonBar().getWidth();
  int numTabs = button.getTabbedButtonBar().getNumTabs();
  if (numTabs == 1)
    return barWidth;

  int tabWidth = barWidth / numTabs;
  int remain = barWidth - tabWidth * numTabs;    
  if (button.getTabbedButtonBar().indexOfTabButton(&button) == numTabs - 1)
    tabWidth += remain;
  return tabWidth;
}

Label* 
FBLookAndFeel::createComboBoxTextBox(
  ComboBox& box)
{
  return new FBComboBoxLabel(&box);
}

void 
FBLookAndFeel::positionComboBoxText(
  ComboBox& b, Label& l)
{
  l.setFont(getComboBoxFont(b));
  l.setBorderSize(getLabelBorderSize(l));  
  auto autoSizeBox = dynamic_cast<FBAutoSizeComboBox*>(&b);
  if (autoSizeBox && autoSizeBox->CenterText())
  {
    l.setJustificationType(Justification::centred);
    l.setBounds(0, 1, b.getWidth(), b.getHeight() - 2);
  }
  else
    l.setBounds(3, 1, b.getWidth() - 6, b.getHeight() - 2);
}

void
FBLookAndFeel::fillTextEditorBackground(
  Graphics& g, int width, int /*height*/, TextEditor& te)
{ 
  bool isInstance = dynamic_cast<FBInstanceNameEditor*>(&te) != nullptr;
  FBColorScheme const& scheme = FindColorSchemeFor(te);
  Colour primary = scheme.primary;
  if (te.findParentComponentOfClass<FBFileBrowserComponent>())
    primary = scheme.fileBrowserPrimary;
  g.setColour(scheme.paramBackground);
  float y = isInstance ? 4.0f : 2.0f;
  auto bounds = te.getBounds().toFloat().withX(2.0).withY(y).withHeight(24.0f).withWidth(width - 6.0f);
  g.fillRoundedRectangle(bounds, 5.0f);
  g.setColour(primary);
  g.drawRoundedRectangle(bounds, 5.0f, 1.0f);
}

void 
FBLookAndFeel::drawTextEditorOutline(
  Graphics&, int, int, TextEditor&)
{
}

void 
FBLookAndFeel::layoutFileBrowserComponent(
  FileBrowserComponent& browserComp,
  DirectoryContentsDisplayComponent* fileListComponent,
  FilePreviewComponent* /*previewComp*/,
  ComboBox* currentPathBox,
  TextEditor* filenameBox,
  Button* goUpButton)
{
  auto buttonWidth = 40;
  auto b = browserComp.getLocalBounds();
  auto topSlice = b.removeFromTop(32);
  auto bottomSlice = b.removeFromBottom(28);
  currentPathBox->setEditableText(false);
  currentPathBox->setBounds(topSlice.removeFromLeft(topSlice.getWidth() - buttonWidth));
  topSlice.removeFromLeft(6);
  goUpButton->setBounds(topSlice);
  filenameBox->setBounds(bottomSlice.reduced(3, 0));
  filenameBox->setIndents(4, 6);
  if (auto* listAsComp = dynamic_cast<Component*> (fileListComponent))
    listAsComp->setBounds(b.reduced(3, 10));
}

void 
FBLookAndFeel::drawPopupMenuBackgroundWithOptions(
  Graphics& g,
  int width, int height,
  const PopupMenu::Options& options)
{
  FBColorScheme const* scheme = &Theme().global.defaultColorScheme;
  if (options.getTargetComponent() != nullptr)
    scheme = &FindColorSchemeFor(*options.getTargetComponent());

  g.setColour(scheme->paramBackground);
  g.fillRect(0, 0, width, height);
  g.setGradientFill(ColourGradient(scheme->primary.withAlpha(0.15f), 0.0f, 0.0f, scheme->primary.withAlpha(0.0f), 0.0f, (float)height, false));
  g.fillRect(0, 0, width, height);
  g.setColour(scheme->sectionBorder);
  g.drawRect(0, 0, width, height);
}

void 
FBLookAndFeel::drawPopupMenuItemWithOptions(
  Graphics& g, const Rectangle<int>& area,
  bool isHighlighted,
  const PopupMenu::Item& item,
  const PopupMenu::Options& options)
{
  FBColorScheme const* scheme = &Theme().global.defaultColorScheme;
  if (options.getTopLevelTargetComponent() != nullptr)
    scheme = &FindColorSchemeFor(*options.getTopLevelTargetComponent());

  const auto colour = scheme->primary;
  const auto hasSubMenu = item.subMenu != nullptr
    && (item.itemID == 0 || item.subMenu->getNumItems() > 0);

  drawPopupMenuItem(g,
    area,
    item.isSeparator,
    item.isEnabled,
    isHighlighted,
    item.isTicked,
    hasSubMenu,
    item.text,
    item.shortcutKeyDescription,
    item.image.get(),
    &colour);
}

void 
FBLookAndFeel::drawPopupMenuItem(
  Graphics& g, const Rectangle<int>& area,
  const bool isSeparator, const bool isActive,
  const bool isHighlighted, const bool isTicked,
  const bool hasSubMenu, const juce::String& text,
  const String& /*shortcutKeyText*/,
  const Drawable* /*icon*/, const Colour* const textColourToUse)
{
  auto const& scheme = Theme().global.defaultColorScheme;
  Colour textColor = scheme.text2;
  Colour selectedColor = textColourToUse != nullptr ? *textColourToUse : scheme.text2;

  if (isSeparator)
  { 
    auto r = area.reduced(5, 0);
    r.removeFromTop(roundToInt(((float)r.getHeight() * 0.5f) - 0.5f));
    g.setColour(selectedColor.darker(1.0f));
    g.fillRect(r.removeFromTop(1));
    return;
  }

  auto r = area.reduced(1);
  if (isHighlighted && isActive)
  {
    g.setColour(selectedColor.withAlpha(0.5f));
    g.fillRect(r);
    g.setColour(textColor);
  }
  else
  {
    g.setColour(textColor.withMultipliedAlpha(isActive ? 1.0f : 0.5f));
  }

  r.reduce(jmin(5, area.getWidth() / 20), 0);
  auto font = getPopupMenuFont();
  auto maxFontHeight = (float)r.getHeight() / 1.3f;
  if (font.getHeight() > maxFontHeight)
    font.setHeight(maxFontHeight);

  g.setFont(font.withHeight((float)GetFontHeight()));
  auto iconArea = r.removeFromLeft(roundToInt(maxFontHeight)).toFloat();
  if (isTicked)
  {
    float h = 6.0f;
    float y = (area.getHeight() - h) / 2.0f;
    DrawCross(g, Rectangle<float>(iconArea.getX() + 3.0f, y, h, h));
  }

  if (hasSubMenu)
  {
    auto arrowH = 0.6f * getPopupMenuFont().getAscent();

    auto x = static_cast<float> (r.removeFromRight((int)arrowH).getX());
    auto halfH = static_cast<float> (r.getCentreY());

    Path path;
    path.startNewSubPath(x, halfH - arrowH * 0.5f);
    path.lineTo(x + arrowH * 0.6f, halfH);
    path.lineTo(x, halfH + arrowH * 0.5f);

    g.strokePath(path, PathStrokeType(2.0f));
  }

  r.removeFromRight(3);
  g.drawFittedText(text, r, Justification::centredLeft, 1);
}

void 
FBLookAndFeel::drawLabel(
  Graphics& g, Label& label)
{
  // skip the accessible message label
  if (label.findParentComponentOfClass<AlertWindow>())
    return;

  bool isCombo = false;
  ComboBox* cb = nullptr;
  bool hasBackground = false;
  bool hasBackground2 = false;
  bool hasAlternateBackground = false;
  auto const* scheme = &FindColorSchemeFor(label);
  if ((cb = label.findParentComponentOfClass<ComboBox>()) != nullptr)
  {
    isCombo = true;
    scheme = &FindColorSchemeFor(*cb);
  }

  bool isSelect = false;
  auto colorText = scheme->text;
  auto selectLabel = dynamic_cast<FBSelectLabel*>(&label);
  auto tweakLabel = dynamic_cast<FBLastTweakedLabel*>(&label);
  auto autoSizeLabel2 = dynamic_cast<FBAutoSizeLabel2*>(&label);
  if (selectLabel)
  {
    isSelect = true;
    auto cell = label.getLocalBounds();
    g.setColour(scheme->sectionBackground.brighter(0.1f));
    g.fillPath(MakeSelectCellPath(cell, selectLabel->IsBottom(), selectLabel->IsLeft(), selectLabel->IsRight()));

    int w = cell.getWidth();
    int h = cell.getHeight();
    g.setColour(scheme->paramBackground);
    g.fillRect(0, 0, w, 1);
    if (!selectLabel->IsLeft())
      g.fillRect(0, 0, 1, h);
  }
  else if (tweakLabel || autoSizeLabel2)
  {
    if (tweakLabel || autoSizeLabel2 && autoSizeLabel2->HasBackground())
    {
      hasBackground = true;
      g.setColour(scheme->paramBackground);
      auto bounds = label.getLocalBounds().reduced(5, 0);
      bounds = bounds.withSizeKeepingCentre(bounds.getWidth(), jmin(bounds.getHeight(), FBPrimaryHeight));
      g.fillRoundedRectangle(bounds.toFloat(), 5.0f);
    }
    colorText = scheme->text2;
  }
  else
  {
    auto autoSizeLabel = dynamic_cast<FBAutoSizeLabel*>(&label);
    if (autoSizeLabel && autoSizeLabel->Colors() == FBLabelColors::PrimaryForeground)
    {
      colorText = scheme->primary;
    }
    else if (autoSizeLabel && autoSizeLabel->Colors() == FBLabelColors::PrimaryForegroundAlternateBackground)
    {
      hasAlternateBackground = true;
      colorText = scheme->primary;
      auto bounds = label.getLocalBounds();
      bounds = bounds.withSizeKeepingCentre(bounds.getWidth(), jmin(bounds.getHeight(), FBPrimaryHeight));
      g.setColour(Colours::white.withAlpha(0.1f));
      g.fillRoundedRectangle(bounds.toFloat(), 3.0f);
    }
  }
   
  if (isSelect || isCombo)
    colorText = scheme->primary;
  else if (label.findParentComponentOfClass<FBFileBrowserComponent>())
    colorText = scheme->text;
  else if (autoSizeLabel2 && autoSizeLabel2->IsPrimary())
    colorText = scheme->primary;

  g.setFont(isSelect? GetHeaderFont(): getLabelFont(label));
  g.setColour(colorText);
  auto textArea = getLabelBorderSize(label).subtractedFrom(label.getLocalBounds());
  if (isSelect)
    textArea.removeFromLeft(3);
  else if (hasBackground)
    textArea = textArea.reduced(5, 0);
  else if (hasAlternateBackground)
    textArea = textArea.reduced(FBAutoSizeLabel::AlternateBackgroundPadding, 0);
  else if (hasBackground2)
  {
    textArea = Rectangle<int>(
      textArea.getX(),
      textArea.getY() + 2,
      textArea.getWidth(),
      textArea.getHeight() - 4);
  }
  g.drawText(label.getText(), textArea, label.getJustificationType(), false);
  if (isCombo)
  {
    g.setColour(Colours::white.withAlpha(HighlightAlpha));
    g.drawText(label.getText(), textArea, label.getJustificationType(), false);
  }
}

void
FBLookAndFeel::drawToggleButton(
  Graphics& g, ToggleButton& button,
  bool /*shouldDrawButtonAsHighlighted*/,
  bool /*shouldDrawButtonAsDown*/)
{
  auto const& scheme = FindColorSchemeFor(button);
  float boxSize = FBPrimaryHeight - 4.0f;
  float radius = (FBPrimaryHeight - 10.0f) * 0.5f;
  float x = (button.getWidth() - boxSize) * 0.5f;
  float y = (button.getHeight() - boxSize) * 0.5f;
  auto bounds = Rectangle<float>(x, y, boxSize, boxSize);
  g.setColour(scheme.background);
  g.fillRoundedRectangle(bounds.expanded(1.0f), 3.0f);
  g.setColour(scheme.primary.withAlpha(button.getToggleState()? ToggleCheckedAlpha : ToggleUncheckedAlpha));
  g.fillRoundedRectangle(bounds, 3.0f);

  auto* paramToggle = dynamic_cast<FBParamToggleButton*>(&button);
  if (paramToggle != nullptr && paramToggle->IsFlashDisabling())
  {
    g.setColour(Colours::white.withAlpha(FlashDisableAlpha));
    g.fillRoundedRectangle(bounds, 3.0f);
  }

  Path arc; 
  arc.addCentredArc(
    bounds.getCentreX(), bounds.getCentreY(), radius, radius,
    0.0f, 0.15f * FBPi, 1.85f * FBPi, true);
  if (button.getToggleState())
    g.setColour(Colours::white);
  else
    g.setColour(scheme.background);
  g.strokePath(arc, PathStrokeType(1.0f, PathStrokeType::curved, PathStrokeType::butt));
  g.drawLine(bounds.getCentreX(), bounds.getCentreY(), bounds.getCentreX(), y + 2.0f, 1.0f);
}

void
FBLookAndFeel::drawComboBox(Graphics& g,
  int	w, int h, bool	/*isButtonDown*/,
  int	/*buttonX*/, int /*buttonY*/, int	/*buttonW*/, int /*buttonH*/, ComboBox& box)
{
  auto cornerSize = 3.0f;
  float y = 2.0f;
  float width = (float)w;
  float height = (float)h - 4.0f;
  auto const& scheme = FindColorSchemeFor(box);

  if (height > FBPrimaryHeight)
  {
    y += (height - FBPrimaryHeight) * 0.5f;
    height = FBPrimaryHeight;
  } 

  Rectangle<float> boxBounds(2.0f, y, width - 4.0f, height);
  auto* paramCombo = dynamic_cast<FBParamComboBox*>(&box);
  g.setColour(scheme.background);
  g.fillRoundedRectangle(boxBounds.expanded(1.0f, 1.0f), cornerSize);
  g.setColour(scheme.paramBackground);
  g.fillRoundedRectangle(boxBounds, cornerSize);
  if (paramCombo && paramCombo->IsFlashDisabling())
  {
    g.setColour(scheme.primary.withAlpha(FlashDisableAlpha));
    g.fillRoundedRectangle(boxBounds, cornerSize);
  }
}

void 
FBLookAndFeel::drawTickBox(
  Graphics& g, Component& component,
  float x, float y, float w, float h,
  const bool ticked,
  const bool /*isEnabled*/,
  const bool /*shouldDrawButtonAsHighlighted*/,
  const bool /*shouldDrawButtonAsDown*/)
{
  Rectangle<float> tickBounds(x, y, w, h);
  auto const& scheme = FindColorSchemeFor(component);

  g.setColour(scheme.paramBackground);
  g.fillRoundedRectangle(tickBounds, 2.0f);
  g.setColour(scheme.paramSecondary);
  g.drawRoundedRectangle(tickBounds, 2.0f, 1.0f);
  auto* paramToggle = dynamic_cast<FBParamToggleButton*>(&component);
  if (paramToggle != nullptr && paramToggle->IsFlashDisabling())
  {
    g.setColour(Colours::white.withAlpha(0.5f));
    g.fillRoundedRectangle(tickBounds, 2.0f);
  }

  if (ticked)
  {
    g.setColour(scheme.primary);
    DrawCross(g, tickBounds.reduced(6.0f, 6.0f));
  }
}

void
FBLookAndFeel::drawLinearSlider(
  Graphics& g,
  int x, int y, int width, int height,
  float sliderPos, float /*minSliderPos*/, float /*maxSliderPos*/,
  Slider::SliderStyle /*style*/, Slider& slider)
{
  auto const& scheme = FindColorSchemeFor(slider);
  auto trackWidth = 6.0f;

  FB_ASSERT(slider.isHorizontal());
  Path backgroundTrackFull;
  Point<float> startPointFull((float)x, (float)y + (float)height * 0.5f);
  Point<float> endPointFull((float)(width + x), startPointFull.y);
  backgroundTrackFull.startNewSubPath(startPointFull);
  backgroundTrackFull.lineTo(endPointFull);
  g.setColour(scheme.background);
  g.strokePath(backgroundTrackFull, { trackWidth, PathStrokeType::curved, PathStrokeType::rounded });

  Path valueTrack;
  Point<float> minPoint, maxPoint;
  auto kx = slider.isHorizontal() ? sliderPos : ((float)x + (float)width * 0.5f);
  auto ky = slider.isHorizontal() ? ((float)y + (float)height * 0.5f) : sliderPos;
  minPoint = startPointFull;
  maxPoint = { kx, ky };

  float sliderPosNorm = (sliderPos - (float)x) / width;
  auto paramSlider = dynamic_cast<FBParamSlider*>(&slider);
  if (paramSlider != nullptr)
    if (paramSlider->Param()->static_.NonRealTime().DisplayAsBipolar())
    {
      auto centerPoint = Point<float>((float)x + width * 0.5f, (float)y + (float)height * 0.5f);
      if (sliderPosNorm > 0.5f)
        minPoint = centerPoint;
      else
      {
        minPoint = maxPoint;
        maxPoint = centerPoint;
      }
    }

  valueTrack.startNewSubPath(minPoint);
  valueTrack.lineTo(maxPoint);
  g.setColour(scheme.paramSecondary);
  g.strokePath(valueTrack, { trackWidth, PathStrokeType::curved, PathStrokeType::rounded });

  double modMin, modMax;
  if (GetSliderModulationBounds(slider, modMin, modMax))
  {
    Path backgroundTrackMod;
    Point<float> startPointMod((float)(x + width * modMin), (float)y + (float)height * 0.5f);
    Point<float> endPointMod((float)(width * modMax + x), startPointMod.y);
    backgroundTrackMod.startNewSubPath(startPointMod);
    backgroundTrackMod.lineTo(endPointMod);
    g.setColour(scheme.primary.brighter());
    g.strokePath(backgroundTrackMod, { trackWidth, PathStrokeType::curved, PathStrokeType::rounded });
  }

  float thumbW = 3.0f;
  float thumbH = (float)height * 0.6f;
  float thumbY = (float)y + (float)height * 0.2f;
  if (paramSlider != nullptr)
  {
    auto paramActive = paramSlider->ParamActiveExchangeState();
    if (paramActive.active)
    {
      if(std::abs(paramActive.minValue - sliderPosNorm) >= 0.01)
        DrawLinearSliderExchangeThumb(g, *paramSlider, scheme, thumbW, thumbH, thumbY, paramActive.minValue);
      if (paramSlider->Param()->static_.IsVoice())
        if (std::abs(paramActive.maxValue - sliderPosNorm) >= 0.01)
          DrawLinearSliderExchangeThumb(g, *paramSlider, scheme, thumbW, thumbH, thumbY, paramActive.maxValue);
    }
  }

  g.setColour(scheme.primary);
  g.fillRoundedRectangle(kx - thumbW, thumbY, thumbW, thumbH, 2.0f);
  g.fillRoundedRectangle(kx, thumbY, thumbW, thumbH, 2.0f);
  if (paramSlider != nullptr && paramSlider->IsFlashDisabling())
  {
    g.setColour(Colours::white.withAlpha(FlashDisableAlpha));
    g.fillRoundedRectangle((float)x, thumbY, (float)width, thumbH, 2.0f);
  }
}

void 
FBLookAndFeel::drawButtonBackground(
  juce::Graphics& g, juce::Button& button, 
  const juce::Colour& /*backgroundColour*/,
  bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
  auto const& scheme = FindColorSchemeFor(button);
  if (auto selectButton = dynamic_cast<FBSelectButton*>(&button))
  {
    shouldDrawButtonAsDown |= button.getToggleState();
    auto background = scheme.primary.darker(0.25f);
    if (shouldDrawButtonAsDown)
      g.setColour(background.darker());
    else if (!button.isEnabled())
      g.setColour(background.darker());
    else
      g.setColour(background);
    auto cell = button.getLocalBounds();
    auto cellPath = MakeSelectCellPath(cell, selectButton->IsBottom(), selectButton->IsLeft(), selectButton->IsRight());
    g.fillPath(cellPath);
    if (shouldDrawButtonAsHighlighted)
    {
      g.setColour(scheme.paramHighlight);
      g.fillPath(cellPath);
    }

    int w = cell.getWidth();
    int h = cell.getHeight();
    g.setColour(scheme.paramBackground);
    g.fillRect(0, 0, w, 1);
    if (!selectButton->IsLeft())
      g.fillRect(0, 0, 1, h);
    return;
  }

  Path p;
  auto cornerSize = 3.0f;
  auto bounds = button.getLocalBounds().toFloat().reduced(1.0f, 3.0f);
  if (bounds.getHeight() > FBPrimaryHeight)
    bounds = Rectangle<float>(bounds.getX(), bounds.getY() + (bounds.getHeight() - FBPrimaryHeight) * 0.5f, bounds.getWidth(), FBPrimaryHeight);

  bounds = Rectangle<float>(
    std::round(bounds.getX()), std::round(bounds.getY()),
    std::round(bounds.getWidth()), std::round(bounds.getHeight())).reduced(0.5f);
  p.addRoundedRectangle(bounds, cornerSize);

  auto background = scheme.buttonBackground;
  if(!button.isEnabled())
    g.setColour(background.darker());
  else
    g.setColour(background.brighter(shouldDrawButtonAsDown ? 0.4f : 0.0f));
  g.fillPath(p);
  g.setColour(scheme.primary);
  g.strokePath(p, PathStrokeType(1.0f));

  if (shouldDrawButtonAsDown || shouldDrawButtonAsHighlighted)
  {
    g.setColour(scheme.paramHighlight);
    g.strokePath(p, PathStrokeType(1.0f));
  }
}

void 
FBLookAndFeel::drawButtonText(
  Graphics& g, TextButton& button,
  bool /*shouldDrawButtonAsHighlighted*/, bool /*shouldDrawButtonAsDown*/)
{
  auto const& scheme = FindColorSchemeFor(button);
  auto selectButton = dynamic_cast<FBSelectButton*>(&button);
  Font font(selectButton != nullptr? GetHeaderFont(): getTextButtonFont(button, button.getHeight()));
  g.setFont(font);
  g.setColour(scheme.text2);

  const int yIndent = jmin(4, button.proportionOfHeight(0.3f));
  const int cornerSize = jmin(jmin(button.getHeight(), FBPrimaryHeight), button.getWidth()) / 2;

  const int fontHeight = roundToInt(font.getHeight() * 0.6f);
  const int leftIndent = jmin(fontHeight, -1 + cornerSize / (button.isConnectedOnLeft() ? 4 : 2));
  const int rightIndent = jmin(fontHeight, 1 + cornerSize / (button.isConnectedOnRight() ? 4 : 2));
  const bool selectCentered = selectButton != nullptr && selectButton->CenterText();
  const bool selectLeft = selectButton != nullptr && !selectButton->CenterText();
  const int textX = selectCentered ? 0 : selectLeft ? 6 : leftIndent;
  const int textWidth = selectCentered ? button.getWidth()
    : selectLeft ? button.getWidth() - 6
    : button.getWidth() - leftIndent - rightIndent;

  if (textWidth > 0)
    g.drawText(button.getButtonText(),
      textX, yIndent, textWidth, button.getHeight() - yIndent * 2,
      selectLeft ? Justification::left : Justification::centred, false);
}

void
FBLookAndFeel::drawRotarySlider(
  Graphics& g,
  int x, int y, int width, int height, float sliderPos,
  float rotaryStartAngle, float rotaryEndAngle, Slider& slider)
{
  // juce default reduces by 10
  x -= 6;
  y -= 6;
  width += 12;
  height += 12;

  FBParamSlider* paramSlider = dynamic_cast<FBParamSlider*>(&slider);
  if (paramSlider && !paramSlider->DrawAtCenter() && width > height)
    width = height;

  auto const& scheme = FindColorSchemeFor(slider);
  auto bounds = Rectangle<int>(x, y, width, height).toFloat().reduced(8);
  auto radius1 = jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f;
  auto radius2 = radius1 - 1.0f;
  auto radius3 = radius1 - 3.0f;
  auto toAngle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
  auto lineW = 1.0f;
  auto arcRadius1 = radius1 - lineW * 0.5f;
    
  Path backgroundArc;
  backgroundArc.addCentredArc(
    bounds.getCentreX(), bounds.getCentreY(), arcRadius1, arcRadius1,
    0.0f, rotaryStartAngle, rotaryEndAngle, true);
  g.setColour(scheme.paramBackground);
  g.fillEllipse(bounds.getCentreX() - radius2, bounds.getCentreY() - radius2, 2.0f * radius2, 2.0f * radius2);
  g.setColour(scheme.paramSecondary.darker()); 
  g.strokePath(backgroundArc, PathStrokeType(lineW, PathStrokeType::curved, PathStrokeType::butt));
  g.setColour(scheme.paramSecondary.brighter());
  g.fillEllipse(bounds.getCentreX() - radius3, bounds.getCentreY() - radius3, 2.0f * radius3, 2.0f * radius3);

  Path valueArc;
  float trackEndAngle = toAngle;
  float trackStartAngle = rotaryStartAngle;
  if (paramSlider != nullptr)
  {
    bool bipolar = paramSlider->Param()->static_.NonRealTime().DisplayAsBipolar();
    if (bipolar)
    {
      float centerAngle = rotaryStartAngle + 0.5f * (rotaryEndAngle - rotaryStartAngle);
      if (sliderPos > 0.5f)
        trackStartAngle = centerAngle;
      else
      {
        trackStartAngle = toAngle;
        trackEndAngle = centerAngle;
      }
    }
  }

  valueArc.addCentredArc(
    bounds.getCentreX(), bounds.getCentreY(), arcRadius1, arcRadius1,
    0.0f, trackStartAngle, trackEndAngle, true);
  g.setColour(scheme.primary);
  g.strokePath(valueArc, PathStrokeType(lineW, PathStrokeType::curved, PathStrokeType::butt));

  double minNorm;
  double maxNorm;
  if (GetSliderModulationBounds(slider, minNorm, maxNorm))
  {
    Path modArc;
    auto minAngle = rotaryStartAngle + minNorm * (rotaryEndAngle - rotaryStartAngle);
    auto maxAngle = rotaryStartAngle + maxNorm * (rotaryEndAngle - rotaryStartAngle);
    modArc.addCentredArc(
      bounds.getCentreX(), bounds.getCentreY(), arcRadius1, arcRadius1,
      0.0f, (float)minAngle, (float)maxAngle, true);
    g.setColour(scheme.primary.brighter()); 
    g.strokePath(modArc, PathStrokeType(lineW, PathStrokeType::curved, PathStrokeType::butt));
  }
  
  if (paramSlider != nullptr)
  {
    auto paramActive = paramSlider->ParamActiveExchangeState();
    if (paramActive.active)
    {
      if(std::abs(sliderPos - paramActive.minValue) >= 0.01)
        DrawRotarySliderExchangeThumb(g, *paramSlider, scheme, x, y, width, height, rotaryStartAngle, rotaryEndAngle, paramActive.minValue);
      if (paramSlider->Param()->static_.IsVoice())
        if (std::abs(sliderPos - paramActive.maxValue) >= 0.01)
          DrawRotarySliderExchangeThumb(g, *paramSlider, scheme, x, y, width, height, rotaryStartAngle, rotaryEndAngle, paramActive.maxValue);
    }
  }

  Point<float> thumbPoint1(bounds.getCentreX() + radius3 * std::cos(toAngle - MathConstants<float>::halfPi),
    bounds.getCentreY() + radius3 * std::sin(toAngle - MathConstants<float>::halfPi));
  Point<float> thumbPoint2(bounds.getCentreX() + radius3 * 0.5f * std::cos(toAngle - MathConstants<float>::halfPi),
    bounds.getCentreY() + radius3 * 0.5f * std::sin(toAngle - MathConstants<float>::halfPi));

  g.setColour(Colours::white);
  g.drawLine(thumbPoint1.getX(), thumbPoint1.getY(), thumbPoint2.getX(), thumbPoint2.getY(), 1.0f);

  if (paramSlider != nullptr && paramSlider->IsFlashDisabling())
  {
    g.setColour(Colours::white.withAlpha(0.5f));
    g.fillEllipse(bounds.toFloat().reduced(0.5f, 0.5f));
  }

  if (paramSlider)
  {
    char marker;
    if (paramSlider->PlugGUI()->ControlMarkerForAudioParam(paramSlider->Param()->runtimeParamIndex, marker))
    {
      g.setColour(scheme.text);
      g.drawText(std::string(1, marker), bounds, Justification::centred, false);
    }
  }
}

juce::Rectangle<int> 
FBLookAndFeel::getTooltipBounds(
  const juce::String& tipText,
  juce::Point<int> screenPos,
  juce::Rectangle<int> parentArea)
{
  auto trimmed = tipText.trim();

  float th = 0.0f;
  float tw = 0.0f;
  float fontSize = 13.0f;
  float textHeight = GetFontHeight() + 2.0f;
  auto lines = FBStringSplit(trimmed.toStdString(), "\r\n");
  auto font = Font(FontOptions(fontSize, Font::bold).withMetricsKind(getDefaultMetricsKind()));
  for (int i = 0; i < lines.size(); i++)
  {
    th += textHeight;
    tw = std::max(tw, juce::GlyphArrangement::getStringWidth(font, lines[i]));
  }

  int pad = 3;
  int itw = (int)std::ceil(tw) + 2 * pad + 2;
  int ith = (int)std::ceil(th) + 2 * pad + 2;
  return Rectangle<int>(screenPos.x > parentArea.getCentreX() ? screenPos.x - (itw + 12) : screenPos.x + 24,
    screenPos.y > parentArea.getCentreY() ? screenPos.y - (ith + 6) : screenPos.y + 6,
    itw, ith)
    .constrainedWithin(parentArea);
}

void 
FBLookAndFeel::drawTooltip(
  Graphics& g, const String& text,
  int width, int height)
{
  // Tooltip window doesnt provide the target component, so wing it.
  // Won't be 100% accurate, but worst that can happen is we pick up the wrong color scheme.
  bool newCompIsParam = false;
  auto const* scheme = &Theme().global.defaultColorScheme;
  const auto mouseSource = Desktop::getInstance().getMainMouseSource();
  auto* newComp = mouseSource.isTouch() ? nullptr : mouseSource.getComponentUnderMouse();
  if (newComp != nullptr)
  {
    scheme = &FindColorSchemeFor(*newComp);
    newCompIsParam |= dynamic_cast<FBParamControl*>(newComp) != nullptr;
    newCompIsParam |= dynamic_cast<FBGUIParamControl*>(newComp) != nullptr;
    newCompIsParam |= dynamic_cast<FBParamControl*>(newComp->findParentComponentOfClass<ComboBox>()) != nullptr;
    newCompIsParam |= dynamic_cast<FBGUIParamControl*>(newComp->findParentComponentOfClass<ComboBox>()) != nullptr;
  }

  Rectangle<int> bounds(width, height);
  g.setColour(scheme->paramBackground);
  g.fillRect(bounds.toFloat());
  g.setGradientFill(ColourGradient(scheme->primary.withAlpha(0.15f), 0.0f, 0.0f, scheme->primary.withAlpha(0.0f), 0.0f, (float)height, false));
  g.fillRect(bounds.toFloat());
  g.setColour(scheme->sectionBorder);
  g.drawRect(0, 0, width, height);

  int i = 0;
  float pad = 3.0f;
  float fontSize = 13.0f;
  auto trimmed = text.trim();
  float textHeight = GetFontHeight() + 2.0f;
  auto lines = FBStringSplit(trimmed.toStdString(), "\r\n");
  auto textBounds = Rectangle<float>(pad, pad, width - 2.0f * pad, textHeight);
  g.setFont(Font(FontOptions(fontSize, Font::bold).withMetricsKind(getDefaultMetricsKind())));
  while (lines.size() > 0)
  {
    if (lines[0].size() > 0)
    {
      if(i == 0 && newCompIsParam)
        g.setColour(scheme->primary);
      else
        g.setColour(scheme->text2);
      g.drawText(lines[0], textBounds, Justification::left, false);
    }
    lines.erase(lines.begin());
    textBounds.translate(0.0f, textHeight);
    i++;
  }
}

void 
FBLookAndFeel::drawTabbedButtonBarBackground(
  TabbedButtonBar& b, Graphics& g)
{
  auto const& scheme = FindColorSchemeFor(b);
  g.setColour(scheme.paramBackground);
  g.fillRoundedRectangle(b.getBounds().toFloat(), 3.0f);
}

void
FBLookAndFeel::drawTabButton(
  TabBarButton& button, Graphics& g,
  bool isMouseOver, bool isMouseDown)
{
  bool big = {};
  bool large = {};
  bool centerText = {};
  std::string separatorText = {};
  FBTabBarButton* fbButton = dynamic_cast<FBTabBarButton*>(&button);
  if (fbButton != nullptr)
  {
    large = fbButton->large;
    centerText = fbButton->centerText;
  }

  if (auto fbt = button.findParentComponentOfClass<FBAutoSizeTabComponent>())
  {
    big = fbt->Big();
    centerText |= big;
  }

  bool toggleState = button.getToggleState();
  isMouseOver &= button.getTabbedButtonBar().getNumTabs() > 1;
  isMouseDown &= button.getTabbedButtonBar().getNumTabs() > 1;
  toggleState &= button.getTabbedButtonBar().getNumTabs() > 1;

  Rectangle<int> activeArea(
    button.getActiveArea().getX(), button.getActiveArea().getY(),
    button.getActiveArea().getWidth(), button.getActiveArea().getHeight());
  std::string buttonText = button.getButtonText().toStdString();

  if (separatorText.empty())
  {
    DrawTabButtonPart(button, g, isMouseOver, isMouseDown, toggleState, centerText, false, buttonText, activeArea.reduced(1, 0));
    return;
  }

  int size = large ? TabSizeLarge : TabSizeSmall;
  auto separatorArea = Rectangle<int>(activeArea.getX() + 1, activeArea.getY(), TabSizeLarge - 2, activeArea.getHeight());
  DrawTabButtonPart(button, g, false, false, false, false, true, separatorText, separatorArea);
  auto buttonArea = Rectangle<int>(activeArea.getX() + TabSizeLarge + 1, activeArea.getY(), size - 2, activeArea.getHeight());
  DrawTabButtonPart(button, g, isMouseOver, isMouseDown, toggleState, centerText, false, buttonText, buttonArea);
}