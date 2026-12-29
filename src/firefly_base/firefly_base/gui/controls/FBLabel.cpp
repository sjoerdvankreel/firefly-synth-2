#include <firefly_base/gui/shared/FBGUI.hpp>
#include <firefly_base/gui/shared/FBLookAndFeel.hpp>
#include <firefly_base/gui/controls/FBLabel.hpp>
#include <firefly_base/base/topo/runtime/FBRuntimeParam.hpp>

using namespace juce;

FBAutoSizeLabel::
FBAutoSizeLabel(FBPlugGUI* plugGUI, std::string const& text, FBLabelAlign align, FBLabelColors colors):
Label(),
IFBHorizontalAutoSize(),
_plugGUI(plugGUI),
_text(text),
_colors(colors)
{
  setText(text, dontSendNotification);
  setBorderSize({ 1, 2, 1, 2 });
  if (align == FBLabelAlign::Center)
    setJustificationType(Justification::centred);
  if (align == FBLabelAlign::Right)
    setJustificationType(Justification::centredRight);
}

int 
FBAutoSizeLabel::FixedHeight() const
{
  return FBPrimaryHeight;
}

int 
FBAutoSizeLabel::FixedWidth(int /*height*/) const
{
  int padding = _colors == FBLabelColors::PrimaryForegroundAlternateBackground ? 2 * AlternateBackgroundPadding : 0;
  return getBorderSize().getLeftAndRight() + padding + FBGetLookAndFeelFor(_plugGUI)->GetStringWidthCached(_text);
}

FBAutoSizeLabel2::
FBAutoSizeLabel2(bool hasBackground, bool rightAlign, bool primary, int fixedWidth) :
Label(),
IFBHorizontalAutoSize(),
_hasBackground(hasBackground),
_primary(primary),
_fixedWidth(fixedWidth)
{ 
  if (rightAlign)
    setJustificationType(Justification::right);
}

int
FBAutoSizeLabel2::FixedHeight() const
{
  return FBPrimaryHeight;
}

int
FBAutoSizeLabel2::FixedWidth(int /*height*/) const
{
  return getBorderSize().getLeftAndRight() + _fixedWidth;
}

FBGUIParamLabel::
FBGUIParamLabel(FBPlugGUI* plugGUI, FBRuntimeGUIParam const* param, bool isThemed, FBLabelColors colors) :
FBAutoSizeLabel(plugGUI, param->displayName, FBLabelAlign::Left, colors),
FBGUIParamComponent(plugGUI, param, isThemed) {}

void
FBGUIParamLabel::parentHierarchyChanged()
{
  ParentHierarchyChanged();
}

FBParamLabel::
FBParamLabel(FBPlugGUI* plugGUI, FBRuntimeParam const* param, bool isThemed, FBLabelColors colors):
FBAutoSizeLabel(plugGUI, param->displayName, FBLabelAlign::Left, colors),
FBParamComponent(plugGUI, param, isThemed) {}

void 
FBParamLabel::parentHierarchyChanged()
{
  ParentHierarchyChanged();
}

FBParamLinkedLabel::
FBParamLinkedLabel(FBPlugGUI* plugGUI, FBRuntimeParam const* param, std::string text, FBLabelColors colors):
FBAutoSizeLabel(plugGUI, text, FBLabelAlign::Left, colors),
FBParamsDependent(plugGUI, param->topoIndices.param.slot, param->topoIndices.module, param->static_.dependencies) {}

void 
FBParamLinkedLabel::parentHierarchyChanged()
{
  ParentHierarchyChanged();
}