#include <firefly_base/gui/shared/FBGUI.hpp>
#include <firefly_base/gui/shared/FBPlugGUI.hpp>
#include <firefly_base/base/shared/FBHostContext.hpp>
#include <firefly_base/gui/controls/FBInstanceNameEditor.hpp>
#include <firefly_base/gui/shared/FBLookAndFeel.hpp>
#include <firefly_base/base/topo/static/FBStaticTopo.hpp>
#include <firefly_base/base/topo/runtime/FBRuntimeTopo.hpp>

using namespace juce;

FBInstanceNameEditor::
FBInstanceNameEditor(FBPlugGUI* plugGUI, int fixedWidth):
_fixedWidth(fixedWidth), _plugGUI(plugGUI)
{
  auto lnf = FBGetLookAndFeelFor(plugGUI);
  setText(_plugGUI->HostContext()->InstanceName(), dontSendNotification);
  addListener(this);
  setFont(lnf->GetFont());
  setIndents(3, 0);
  setJustification(Justification::centredLeft);
  setPopupMenuEnabled(false);
}

int
FBInstanceNameEditor::FixedHeight() const
{
  return FBPrimaryHeight;
}

int
FBInstanceNameEditor::FixedWidth(int /*height*/) const
{
  return _fixedWidth;
}

void 
FBInstanceNameEditor::paint(Graphics& g)
{
  auto lnf = FBGetLookAndFeelFor(_plugGUI);
  auto const& scheme = lnf->FindColorSchemeFor(*this);
  if (getFont() != lnf->GetFont())
    applyFontToAllText(lnf->GetFont());
  if (findColour(TextEditor::textColourId) != scheme.primary)
    applyColourToAllText(scheme.primary, true);
  setTextToShowWhenEmpty("New Session", scheme.primary);
  TextEditor::paint(g);
}

void 
FBInstanceNameEditor::textEditorTextChanged(TextEditor&)
{
  _plugGUI->HostContext()->SetInstanceName(getText().toStdString());
}