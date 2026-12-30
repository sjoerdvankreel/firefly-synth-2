#include <firefly_synth/gui/FFPlugGUI.hpp>
#include <firefly_synth/gui/FFPatchGUI.hpp>
#include <firefly_synth/shared/FFPlugTopo.hpp>

#include <firefly_base/base/shared/FBLogging.hpp>
#include <firefly_base/base/topo/static/FBStaticTopo.hpp>
#include <firefly_base/gui/shared/FBPlugGUI.hpp>
#include <firefly_base/gui/controls/FBLabel.hpp>
#include <firefly_base/gui/controls/FBButton.hpp>
#include <firefly_base/base/shared/FBHostContext.hpp>
#include <firefly_base/gui/components/FBCardComponent.hpp>
#include <firefly_base/gui/components/FBGridComponent.hpp>
#include <firefly_base/gui/components/FBThemingComponent.hpp>

using namespace juce;

Component*
FFMakePatchGUI(FFPlugGUI* plugGUI)
{
  FB_LOG_ENTRY_EXIT();
  auto context = plugGUI->HostContext();
  auto grid = plugGUI->StoreComponent<FBGridComponent>(plugGUI, false, std::vector<int> { 1 }, std::vector<int> { 0, 0, 0, 0, 0, 0 });
  grid->Add(0, 0, plugGUI->StoreComponent<FBAutoSizeLabel>(plugGUI, "Patch"));
  
  auto name = plugGUI->StoreComponent<FBAutoSizeLabel2>(true, false, false, 100);
  auto displayName = [](std::string const& patchName) { return patchName.empty() ? std::string("Init Patch") : patchName; };
  name->setText(displayName(context->PatchName()), dontSendNotification);
  grid->Add(0, 1, name);

  plugGUI->onPatchNameChanged = [name, displayName](auto const& newName) {
    name->setText(displayName(newName), dontSendNotification); 
  };

  auto load = plugGUI->StoreComponent<FBAutoSizeButton>(plugGUI, "Load");
  load->setTooltip("Load From File");
  load->onClick = [plugGUI]() { plugGUI->LoadPatchFromFile(false); };
  grid->Add(0, 2, load);

  auto preset = plugGUI->StoreComponent<FBAutoSizeButton>(plugGUI, "Preset");
  preset->setTooltip("Load Preset");
  preset->onClick = [plugGUI]() { plugGUI->LoadPatchFromFile(true); };
  grid->Add(0, 3, preset);

  auto init = plugGUI->StoreComponent<FBAutoSizeButton>(plugGUI, "Init");
  init->setTooltip("Init Defaults");
  init->onClick = [plugGUI]() { plugGUI->InitPatch(); };
  grid->Add(0, 4, init);

  auto save = plugGUI->StoreComponent<FBAutoSizeButton>(plugGUI, "Save");
  save->setTooltip("Save To File");
  save->onClick = [plugGUI]() { plugGUI->SavePatchToFile(); };
  grid->Add(0, 5, save);

  auto card = plugGUI->StoreComponent<FBCardComponent>(plugGUI, grid);
  auto margin = plugGUI->StoreComponent<FBMarginComponent>(plugGUI, false, true, false, false, card);
  return plugGUI->StoreComponent<FBThemedComponent>(plugGUI, (int)FFThemedComponentId::Patch, margin);
}