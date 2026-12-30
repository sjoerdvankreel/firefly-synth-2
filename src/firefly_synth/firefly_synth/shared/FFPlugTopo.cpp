#include <firefly_synth/gui/FFPlugGUI.hpp>
#include <firefly_synth/shared/FFPlugTopo.hpp>
#include <firefly_synth/shared/FFPlugState.hpp>
#include <firefly_synth/shared/FFDeserializationConverter.hpp>
#include <firefly_synth/modules/env/FFEnvTopo.hpp>
#include <firefly_synth/modules/lfo/FFLFOTopo.hpp>
#include <firefly_synth/modules/mix/FFVMixTopo.hpp>
#include <firefly_synth/modules/mix/FFGMixTopo.hpp>
#include <firefly_synth/modules/osci/FFOsciTopo.hpp>
#include <firefly_synth/modules/midi/FFMIDITopo.hpp>
#include <firefly_synth/modules/echo/FFEchoTopo.hpp>
#include <firefly_synth/modules/note/FFGNoteTopo.hpp>
#include <firefly_synth/modules/note/FFVNoteTopo.hpp>
#include <firefly_synth/modules/other/FFOtherTopo.hpp>
#include <firefly_synth/modules/effect/FFEffectTopo.hpp>
#include <firefly_synth/modules/master/FFMasterTopo.hpp>
#include <firefly_synth/modules/output/FFOutputTopo.hpp>
#include <firefly_synth/modules/osci_mod/FFOsciModTopo.hpp>
#include <firefly_synth/modules/settings/FFSettingsTopo.hpp>
#include <firefly_synth/modules/gui_settings/FFGUISettingsTopo.hpp>
#include <firefly_synth/modules/global_uni/FFGlobalUniTopo.hpp>
#include <firefly_synth/modules/mod_matrix/FFModMatrixTopo.hpp>
#include <firefly_synth/modules/voice_module/FFVoiceModuleTopo.hpp>

#include <firefly_base/base/topo/static/FBStaticTopo.hpp>
#include <firefly_base/base/topo/static/FBStaticModule.hpp>

std::string
FFFormatBlockSlot(FBStaticTopo const&, int /* moduleSlot */, int itemSlot)
{
  return std::string(1, static_cast<char>('A' + itemSlot));
}

FBStaticTopoMeta
FFPlugMeta(FBPlugFormat format, bool isFx)
{
  FBStaticTopoMeta result;
  result.isFx = isFx;
  result.format = format;
  result.vendor = FFVendorName;
  result.version.major = FF_PLUG_VERSION_MAJOR;
  result.version.minor = FF_PLUG_VERSION_MINOR;
  result.version.patch = FF_PLUG_VERSION_PATCH;
  result.name = isFx? FFPlugNameFX: FFPlugNameInst;
  result.id = isFx? FFPlugUniqueIdFX: FFPlugUniqueIdInst;
  result.shortName = isFx ? FFPlugShortNameFX : FFPlugShortNameInst;
  result.allowLoadFromIds.push_back(FFPlugUniqueIdFX);
  result.allowLoadFromIds.push_back(FFPlugUniqueIdInst);
  return result;
}

std::unique_ptr<FFStaticTopo>
FFMakeTopo(FBPlugFormat format, bool isFX)
{
  auto result = std::make_unique<FFStaticTopo>();
  result->meta = FFPlugMeta(format, isFX);
  result->maxUndoSize = 15;
  result->guiWidth = 1300;
  result->guiAspectRatioWidth = 1300;
  result->guiAspectRatioHeight = 743;
  result->patchExtension = "ff2preset";    
  result->patchFilterName = "FF2 Presets";                            
  result->defaultThemeName = "Blue Orange";                         
  result->guiUserScaleModule = (int)FFModuleType::GUISettings;
  result->guiUserScaleParam = (int)FFGUISettingsGUIParam::UserScale;
  result->guiFactory = [](FBHostContext* hostContext) {
    return std::make_unique<FFPlugGUI>(hostContext); };
  result->deserializationConverterFactory = [](FBPlugVersion const& oldVersion, FBRuntimeTopo const* topo) { 
    return std::make_unique<FFDeserializationConverter>(oldVersion, topo); };
  
  result->themedComponents[(int)FFThemedComponentId::Patch].name = "Patch";
  result->themedComponents[(int)FFThemedComponentId::Patch].id = "{878D9B5E-D11E-485D-8B57-5CAC8C8B612A}";
  result->themedComponents[(int)FFThemedComponentId::MainGraphs].name = "Main Graphs";
  result->themedComponents[(int)FFThemedComponentId::MainGraphs].id = "{8DFD2F0E-A796-4570-B319-DCE1F0931DC9}";
  result->themedComponents[(int)FFThemedComponentId::DetailGraphs].name = "Detail Graphs";
  result->themedComponents[(int)FFThemedComponentId::DetailGraphs].id = "{40286909-D60C-4BB8-B48B-12DAE59883CC}";
  result->themedComponents[(int)FFThemedComponentId::LastTweaked].name = "Last Tweaked";
  result->themedComponents[(int)FFThemedComponentId::LastTweaked].id = "{12937840-F39D-4041-986F-911005EC6C58}";
  result->themedComponents[(int)FFThemedComponentId::GlobalUniTop].name = "Unison Top";
  result->themedComponents[(int)FFThemedComponentId::GlobalUniTop].id = "{6C2FD02F-F89C-491F-A7F8-4AD6EBB44A0E}";
  result->themedComponents[(int)FFThemedComponentId::MainSelector].name = "Main Selector";
  result->themedComponents[(int)FFThemedComponentId::MainSelector].id = "{F81585F3-C753-4ED3-A0FC-5E517580EEF4}";
  result->themedComponents[(int)FFThemedComponentId::MatrixGraphs].name = "Matrix Graphs";
  result->themedComponents[(int)FFThemedComponentId::MatrixGraphs].id = "{0A528CAB-69AC-40DC-914C-3919D10D1EA3}";
  result->themedComponents[(int)FFThemedComponentId::MatrixTopVoice].name = "Matrix Top Voice";
  result->themedComponents[(int)FFThemedComponentId::MatrixTopVoice].id = "{4982334C-FFE3-4335-9584-5E1EA167A0DC}";
  result->themedComponents[(int)FFThemedComponentId::MatrixTopGlobal].name = "Matrix Top Global";
  result->themedComponents[(int)FFThemedComponentId::MatrixTopGlobal].id = "{BE80B21E-B18E-4D47-8C81-BF58A5497DF6}";
  result->themedComponents[(int)FFThemedComponentId::EffectSelector].name = "Effect Selector";
  result->themedComponents[(int)FFThemedComponentId::EffectSelector].id = "{DADE7470-E372-4A0D-9094-F769648103E8}"; 
  result->themedComponents[(int)FFThemedComponentId::EchoSelector].name = "Echo Selector";
  result->themedComponents[(int)FFThemedComponentId::EchoSelector].id = "{2B123786-805A-42E9-A584-A37F80EC1D98}";
  result->themedComponents[(int)FFThemedComponentId::LFOSelector].name = "LFO Selector";
  result->themedComponents[(int)FFThemedComponentId::LFOSelector].id = "{B22DD050-62C0-4FB5-A42D-3496FA9CF510}";
  result->themedComponents[(int)FFThemedComponentId::EnvSelector].name = "Env Selector";
  result->themedComponents[(int)FFThemedComponentId::EnvSelector].id = "{37E2990B-F76C-4B12-A10A-E8E3155F5F10}";
  result->themedComponents[(int)FFThemedComponentId::OscSelector].name = "Osc Selector";
  result->themedComponents[(int)FFThemedComponentId::OscSelector].id = "{3D143E5D-F8A8-48E7-9E11-68A42A225CEA}";
  result->themedComponents[(int)FFThemedComponentId::MixSelector].name = "Mix Selector";
  result->themedComponents[(int)FFThemedComponentId::MixSelector].id = "{B1B4E0FB-5A5F-4359-AE9A-D9EF5F83500A}";
   
  result->allocRawGUIState = []() { return static_cast<void*>(new FFGUIState); };
  result->allocRawProcState = []() { return static_cast<void*>(new FFProcState); };
  result->allocRawScalarState = []() { return static_cast<void*>(new FFScalarState); };
  result->allocRawExchangeState = []() { return static_cast<void*>(new FFExchangeState); };
  result->freeRawGUIState = [](void* state) { delete static_cast<FFGUIState*>(state); };
  result->freeRawProcState = [](void* state) { delete static_cast<FFProcState*>(state); };
  result->freeRawScalarState = [](void* state) { delete static_cast<FFScalarState*>(state); };
  result->freeRawExchangeState = [](void* state) { delete static_cast<FFExchangeState*>(state); };
  result->hostExchangeAddr = [](void* state) { return &static_cast<FFExchangeState*>(state)->host; };
  result->voicesExchangeAddr = [](void* state) { return &static_cast<FFExchangeState*>(state)->voices; };

  result->modules.resize((int)FFModuleType::Count);
  result->modules[(int)FFModuleType::MIDI] = std::move(*FFMakeMIDITopo());
  result->modules[(int)FFModuleType::GNote] = std::move(*FFMakeGNoteTopo());
  result->modules[(int)FFModuleType::Master] = std::move(*FFMakeMasterTopo());
  result->modules[(int)FFModuleType::GlobalUni] = std::move(*FFMakeGlobalUniTopo());
  result->modules[(int)FFModuleType::VoiceModule] = std::move(*FFMakeVoiceModuleTopo());
  result->modules[(int)FFModuleType::Output] = std::move(*FFMakeOutputTopo());
  result->modules[(int)FFModuleType::Other] = std::move(*FFMakeOtherTopo());
  result->modules[(int)FFModuleType::GUISettings] = std::move(*FFMakeGUISettingsTopo());
  result->modules[(int)FFModuleType::Settings] = std::move(*FFMakeSettingsTopo(isFX));
  result->modules[(int)FFModuleType::Osci] = std::move(*FFMakeOsciTopo(isFX));
  result->modules[(int)FFModuleType::OsciMod] = std::move(*FFMakeOsciModTopo());
  result->modules[(int)FFModuleType::VNote] = std::move(*FFMakeVNoteTopo());
  result->modules[(int)FFModuleType::VEffect] = std::move(*FFMakeEffectTopo(false));
  result->modules[(int)FFModuleType::VEcho] = std::move(*FFMakeEchoTopo(false, isFX));
  result->modules[(int)FFModuleType::GEffect] = std::move(*FFMakeEffectTopo(true));
  result->modules[(int)FFModuleType::GEcho] = std::move(*FFMakeEchoTopo(true, isFX));
  result->modules[(int)FFModuleType::VLFO] = std::move(*FFMakeLFOTopo(false));
  result->modules[(int)FFModuleType::GLFO] = std::move(*FFMakeLFOTopo(true));
  result->modules[(int)FFModuleType::Env] = std::move(*FFMakeEnvTopo());
  result->modules[(int)FFModuleType::VMix] = std::move(*FFMakeVMixTopo());
  result->modules[(int)FFModuleType::GMix] = std::move(*FFMakeGMixTopo(isFX));

  // These need to go last.
  result->gMatrixSources = FFModMatrixMakeSources(true, result.get());
  result->vMatrixSources = FFModMatrixMakeSources(false, result.get());
  result->gMatrixTargets = FFModMatrixMakeTargets(true, result.get());
  result->vMatrixTargets = FFModMatrixMakeTargets(false, result.get());
  result->modules[(int)FFModuleType::GMatrix] = std::move(*FFMakeModMatrixTopo(true, result.get()));
  result->modules[(int)FFModuleType::VMatrix] = std::move(*FFMakeModMatrixTopo(false, result.get()));

  // This better lines up with the audio engine.
  // Process order is used to determine what-can-modulate-what when building the
  // mod matrix. So if we get it wrong you get stuff like "lfo2 can mod lfo1".
  result->moduleProcessOrder.push_back({ (int)FFModuleType::GUISettings, 0 });
  result->moduleProcessOrder.push_back({ (int)FFModuleType::Settings, 0 });
  result->moduleProcessOrder.push_back({ (int)FFModuleType::GMatrix, 0 });
  result->moduleProcessOrder.push_back({ (int)FFModuleType::MIDI, 0 });
  result->moduleProcessOrder.push_back({ (int)FFModuleType::GNote, 0 });
  result->moduleProcessOrder.push_back({ (int)FFModuleType::Master, 0 });
  for (int s = 0; s < result->modules[(int)FFModuleType::GLFO].slotCount; s++)
    result->moduleProcessOrder.push_back({ (int)FFModuleType::GLFO, s });
  result->moduleProcessOrder.push_back({ (int)FFModuleType::GlobalUni, 0 });
  result->moduleProcessOrder.push_back({ (int)FFModuleType::VMatrix, 0 });
  result->moduleProcessOrder.push_back({ (int)FFModuleType::VNote, 0 });
  result->moduleProcessOrder.push_back({ (int)FFModuleType::Env, FFAmpEnvSlot });
  for (int s = 0; s < FFLFOCount; s++)
  {
    result->moduleProcessOrder.push_back({ (int)FFModuleType::Env, s + FFEnvSlotOffset });
    result->moduleProcessOrder.push_back({ (int)FFModuleType::VLFO, s });
  }
  for (int s = FFLFOCount + FFEnvSlotOffset; s < FFEnvCount; s++)
    result->moduleProcessOrder.push_back({ (int)FFModuleType::Env, s });
  result->moduleProcessOrder.push_back({ (int)FFModuleType::VoiceModule, 0 });
  result->moduleProcessOrder.push_back({ (int)FFModuleType::OsciMod, 0 });
  for (int s = 0; s < result->modules[(int)FFModuleType::Osci].slotCount; s++)
    result->moduleProcessOrder.push_back({ (int)FFModuleType::Osci, s });
  for (int s = 0; s < result->modules[(int)FFModuleType::VEffect].slotCount; s++)
    result->moduleProcessOrder.push_back({ (int)FFModuleType::VEffect, s });
  result->moduleProcessOrder.push_back({ (int)FFModuleType::VMix, 0 });
  result->moduleProcessOrder.push_back({ (int)FFModuleType::VEcho, 0 });
  for (int s = 0; s < result->modules[(int)FFModuleType::GEffect].slotCount; s++)
    result->moduleProcessOrder.push_back({ (int)FFModuleType::GEffect, s });
  result->moduleProcessOrder.push_back({ (int)FFModuleType::GMix, 0 });
  result->moduleProcessOrder.push_back({ (int)FFModuleType::GEcho, 0 });
  result->moduleProcessOrder.push_back({ (int)FFModuleType::Output, 0 });
  result->moduleProcessOrder.push_back({ (int)FFModuleType::Other, 0 });

  return result;
}