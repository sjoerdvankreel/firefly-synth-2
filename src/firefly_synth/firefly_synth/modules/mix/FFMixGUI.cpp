#include <firefly_synth/shared/FFPlugTopo.hpp>
#include <firefly_synth/modules/mix/FFMixTopo.hpp>
#include <firefly_synth/modules/mix/FFVMixGUI.hpp>
#include <firefly_synth/modules/mix/FFGMixGUI.hpp>
#include <firefly_synth/modules/gui_settings/FFGUISettingsTopo.hpp>

#include <firefly_base/base/shared/FBLogging.hpp>
#include <firefly_base/gui/shared/FBPlugGUI.hpp>
#include <firefly_base/base/shared/FBHostContext.hpp>
#include <firefly_base/gui/controls/FBLabel.hpp>
#include <firefly_base/gui/controls/FBSlider.hpp>
#include <firefly_base/gui/components/FBTabComponent.hpp>
#include <firefly_base/gui/components/FBGridComponent.hpp>
#include <firefly_base/base/topo/runtime/FBRuntimeTopo.hpp>

using namespace juce;

Component*
FFMakeMixGUI(FBPlugGUI* plugGUI)
{
  FB_LOG_ENTRY_EXIT();
  auto select = plugGUI->StoreComponent<FBSelectComponent>(plugGUI, "MIX", 1, 12, std::vector<int> { 1, 1 }, std::vector<int> { 1 }, [plugGUI]() {
    return plugGUI->HostContext()->Topo()->static_->meta.isFx ? 1 : 0;
  });
  select->AddSelector(0, 0, { (int)FFModuleType::VMix, 0 }, "VOICE", false, "", FFMakeVMixGUITab(plugGUI));
  select->AddSelector(1, 0, { (int)FFModuleType::GMix, 0 }, "GLOBAL", false, "", FFMakeGMixGUITab(plugGUI));
  return plugGUI->StoreComponent<FBThemedComponent>(plugGUI, (int)FFThemedComponentId::MixSelector, select);
}