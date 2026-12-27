#include <firefly_base/gui/shared/FBGUI.hpp>
#include <firefly_base/gui/shared/FBPlugGUI.hpp>
#include <firefly_base/gui/shared/FBLookAndFeel.hpp>
#include <firefly_base/gui/controls/FBComboBox.hpp>
#include <firefly_base/base/shared/FBHostContext.hpp>
#include <firefly_base/base/topo/static/FBStaticTopo.hpp>
#include <firefly_base/base/topo/runtime/FBRuntimeTopo.hpp>
#include <firefly_base/base/topo/runtime/FBRuntimeParam.hpp>

using namespace juce;

class FBComboMenuCloseListener:
public PopupMenu::CustomCallback
{
  int const _itemResultId;
  FBAutoSizeComboBox* const _box;
public:
  bool menuItemTriggered() override;
  FBComboMenuCloseListener(FBAutoSizeComboBox* box, int itemResultId) : 
  _itemResultId(itemResultId), _box(box) {}
};

bool 
FBComboMenuCloseListener::menuItemTriggered()
{
  _box->OnPopupMenuClosing(_itemResultId);
  return true;
}

FBAutoSizeComboBox::
~FBAutoSizeComboBox()
{
  _plugGUIPrivate->RemoveThemeListener(this);
}

FBAutoSizeComboBox::
FBAutoSizeComboBox(FBPlugGUI* plugGUI, PopupMenu const& rootMenu, std::string minWidthText, bool centerText):
ComboBox(),
_plugGUIPrivate(plugGUI),
_minWidthText(minWidthText),
_centerText(centerText)
{
  *getRootMenu() = rootMenu;
  _plugGUIPrivate->AddThemeListener(this);
  CalculateMaxWidth();

  PopupMenu::MenuItemIterator iter(*getRootMenu(), true);
  while (iter.next())
    if (!iter.getItem().subMenu)
      iter.getItem().customCallback = new FBComboMenuCloseListener(this, iter.getItem().itemID);
}

void
FBAutoSizeComboBox::ThemeChanged()
{
  CalculateMaxWidth();
}

int 
FBAutoSizeComboBox::FixedHeight() const
{
  return FBPrimaryHeight;
}

int
FBAutoSizeComboBox::FixedWidth(int /*height*/) const
{
  return _maxTextWidth + (_centerText? 18: 14);
}

void
FBAutoSizeComboBox::CalculateMaxWidth()
{
  auto lnf = FBGetLookAndFeelFor(_plugGUIPrivate);
  PopupMenu::MenuItemIterator iter(*getRootMenu(), true);
  _maxTextWidth = lnf->GetStringWidthCached(_minWidthText);
  for (int i = 0; i < getNumItems(); i++)
    _maxTextWidth = std::max(_maxTextWidth,
      lnf->GetStringWidthCached(getItemText(i).toStdString()));
}

FBGUIParamComboBox::
FBGUIParamComboBox(FBPlugGUI* plugGUI, FBRuntimeGUIParam const* param, std::string minimumWidthText, bool isThemed, bool centerText):
FBAutoSizeComboBox(plugGUI, param->static_.ItemsNonRealTime().MakePopupMenu(param->topoIndices.module.index), minimumWidthText, centerText),
FBGUIParamControl(plugGUI, param, isThemed)
{
  SetValueNormalized(plugGUI->HostContext()->GetGUIParamNormalized(param->runtimeParamIndex));
}

void
FBGUIParamComboBox::parentHierarchyChanged()
{
  ParentHierarchyChanged();
}

String
FBGUIParamComboBox::getTooltip()
{
  return _plugGUI->GetTooltipForGUIParam(_param->runtimeParamIndex);
}

void
FBGUIParamComboBox::mouseUp(MouseEvent const& event)
{
  if (isEnabled() && event.mods.isRightButtonDown())
    _plugGUI->ShowMenuForGUIParam(_param->runtimeParamIndex);
}

void
FBGUIParamComboBox::SetValueNormalized(double normalized)
{
  double plain = _param->static_.NonRealTime().NormalizedToPlain(normalized);
  plain -= _param->static_.NonRealTime().ValueOffset();
  setSelectedId(static_cast<int>(plain) + 1, dontSendNotification);
}

void
FBGUIParamComboBox::valueChanged(Value& /*value*/)
{
  int plain = getSelectedId() - 1 + _param->static_.NonRealTime().ValueOffset();
  double normalized = _param->static_.NonRealTime().PlainToNormalized(plain);
  _plugGUI->HostContext()->SetGUIParamNormalized(_param->runtimeParamIndex, normalized);
  _plugGUI->GUIParamNormalizedChanged(_param->runtimeParamIndex, normalized);
}

FBParamComboBox::
FBParamComboBox(FBPlugGUI* plugGUI, FBRuntimeParam const* param, std::string minimumWidthText, bool isThemed, bool centerText) :
FBAutoSizeComboBox(plugGUI, param->static_.ItemsNonRealTime().MakePopupMenu(param->topoIndices.module.index), minimumWidthText, centerText),
FBParamControl(plugGUI, param, isThemed)
{
  SetValueNormalizedFromHost(plugGUI->HostContext()->GetAudioParamNormalized(param->runtimeParamIndex));
}

void
FBParamComboBox::parentHierarchyChanged()
{
  ParentHierarchyChanged();
}

String
FBParamComboBox::getTooltip()
{
  return _plugGUI->GetTooltipForAudioParam(this);
}

void
FBParamComboBox::mouseUp(MouseEvent const& event)
{
  if (!isEnabled())
    _plugGUI->FlashAudioParamsDisablingParam(_param->runtimeParamIndex);
  if (isEnabled() && event.mods.isRightButtonDown())
    _plugGUI->ShowMenuForAudioParam(_param->runtimeParamIndex, false);
}

void
FBParamComboBox::SetValueNormalizedFromHost(double normalized)
{
  double plain = _param->static_.NonRealTime().NormalizedToPlain(normalized);
  plain -= _param->static_.NonRealTime().ValueOffset();
  setSelectedId(static_cast<int>(plain) + 1, dontSendNotification);
}

void
FBParamComboBox::valueChanged(Value& /*value*/)
{
  int plain = getSelectedId() - 1 + _param->static_.NonRealTime().ValueOffset();
  double normalized = _param->static_.NonRealTime().PlainToNormalized(plain);
  _plugGUI->HostContext()->PerformImmediateAudioParamEdit(_param->runtimeParamIndex, normalized);
  _plugGUI->AudioParamNormalizedChangedFromUI(_param->runtimeParamIndex, normalized);
}

void
FBParamComboBox::showPopup()
{
  // need to catch real user input for the undo state, not all kinds of async callbacks
  // this will cause some spurious undo items if user opens popup but not changes it
  _plugGUI->HostContext()->UndoState().Snapshot("Change " + _param->longName);

  // enable/disable items based on the generic selector, if any
  PopupMenu::MenuItemIterator iter(*getRootMenu(), true);
  while (iter.next())
    if (!iter.getItem().subMenu)
    {
      iter.getItem().isEnabled = true;
      if (_param->static_.type == FBParamType::List &&
        _param->static_.List().enabledSelector != nullptr)
      {
        iter.getItem().isEnabled &= _param->static_.List().enabledSelector(
          _plugGUI->HostContext(), iter.getItem().itemID - 1);
      }
    }

  // enable/disable items based on the source combo
  if (_param->static_.type == FBParamType::List && 
    _param->static_.List().linkedTargetEnabledSelector != nullptr)
    UpdateDependentComboboxTarget();

  ComboBox::showPopup();
}

void 
FBParamComboBox::EnableDependentItems(PopupMenu* menu, int runtimeSourceValue)
{
  PopupMenu::MenuItemIterator iter(*menu);
  while (iter.next())
  {
    if (iter.getItem().subMenu != nullptr)
      EnableDependentItems(iter.getItem().subMenu.get(), runtimeSourceValue);
    else
      iter.getItem().isEnabled &= _param->static_.List().linkedTargetEnabledSelector(
        runtimeSourceValue, iter.getItem().itemID - 1);
  }
}

void 
FBParamComboBox::UpdateDependentComboboxTarget()
{
  auto const& list = _param->static_.List();
  auto const* topo = _plugGUI->HostContext()->Topo();
  FB_ASSERT(list.linkedSource != -1);
  FBParamTopoIndices sourceIndices = { _param->topoIndices.module, { list.linkedSource, _param->topoIndices.param.slot } };
  int runtimeSourceIndex = topo->audio.ParamAtTopo(sourceIndices)->runtimeParamIndex;
  FB_ASSERT(topo->audio.params[runtimeSourceIndex].static_.List().linkedTargets.size());
  double runtimeSourceNormalized = _plugGUI->HostContext()->GetAudioParamNormalized(runtimeSourceIndex);
  auto const& sourceModule = topo->static_->modules[sourceIndices.module.index];
  auto const& sourceParam = sourceModule.params[sourceIndices.param.index];
  int runtimeSourcePlain = sourceParam.List().NormalizedToPlainFast((float)runtimeSourceNormalized);
  EnableDependentItems(getRootMenu(), runtimeSourcePlain);
}

void
FBParamComboBox::OnPopupMenuClosing(int itemResultId)
{
  if (valueChangedByUserAction != nullptr)
  {
    juce::Component::SafePointer<FBParamComboBox> safeThis(this);
    MessageManager::callAsync([safeThis, itemResultId]() 
    { 
      if(safeThis)
        safeThis->valueChangedByUserAction(itemResultId);
    });
  }

  if (_param->static_.type != FBParamType::List)
    return;

  // If we're about to close the source of a dependent combo, 
  // set targets to 0 (assumed to be default) if it's not allowed.
  auto const& list = _param->static_.List();
  auto const* topo = _plugGUI->HostContext()->Topo();
  for (int targetIndex : list.linkedTargets)
  {
    FBParamTopoIndices targetIndices = { _param->topoIndices.module, { targetIndex, _param->topoIndices.param.slot } };
    int runtimeTargetIndex = topo->audio.ParamAtTopo(targetIndices)->runtimeParamIndex;
    double runtimeTargetNormalized = _plugGUI->HostContext()->GetAudioParamNormalized(runtimeTargetIndex);
    auto const& targetModule = topo->static_->modules[targetIndices.module.index];
    auto const& targetParam = targetModule.params[targetIndices.param.index];
    int runtimeTargetPlain = targetParam.List().NormalizedToPlainFast((float)runtimeTargetNormalized);
    bool targetIsAllowed = targetParam.List().linkedTargetEnabledSelector(itemResultId - 1, runtimeTargetPlain);
    if (!targetIsAllowed)
    {
      juce::Component::SafePointer<FBParamComboBox> safeThis(this);
      MessageManager::callAsync([safeThis, runtimeTargetIndex] 
      { 
        if(safeThis)
          safeThis->_plugGUI->HostContext()->PerformImmediateAudioParamEdit(runtimeTargetIndex, 0.0); 
      });
    }
  }
}